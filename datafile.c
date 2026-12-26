/* Автор: Трофимовский Артём Анатольевич, бОТИ-261 */
#define _CRT_SECURE_NO_WARNINGS
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "functions.h"

static int component_index(char code[]);
static bool end_of_field(const char text[]);

/* Из каждой записи беру код, номер отсчёта и значение. Номер плохой записи передаю в меню. */
int read_data(const char *filename, Telemetry *data, int *error_at)
{
	FILE *file;
	char code[32], time_text[32], value_text[64];
	int fields, separator, number = 0, component, status = READ_OK;
	char *end;
	long time;
	double value;
	Telemetry empty = { 0 };

	*data = empty;
	*error_at = 0;
	file = fopen(filename, "r");
	if (file == NULL)
		return READ_OPEN_ERROR;

	/* Блокнот иногда добавляет в начало файла метку UTF-8. Пропускаю её. */
	separator = fgetc(file);
	if (separator == 0xef) {
		if (fgetc(file) != 0xbb || fgetc(file) != 0xbf) {
			fclose(file);
			*error_at = 1;
			return READ_BAD_RECORD;
		}
	} else if (separator != EOF) {
		ungetc(separator, file);
	}

	while ((fields = fscanf(file, " %31[^,\r\n],%31[^,\r\n],%63[^,\r\n]",
		code, time_text, value_text)) != EOF) {
		number++;
		if (fields != 3) {
			status = READ_BAD_RECORD;
			break;
		}

		/* Проверяю поле целиком, иначе из "12x" получилось бы число 12. */
		time = strtol(time_text, &end, 10);
		if (end == time_text || !end_of_field(end)) {
			status = READ_BAD_RECORD;
			break;
		}

		errno = 0;
		value = strtod(value_text, &end);
		if (end == value_text || !end_of_field(end) || errno == ERANGE || !isfinite(value)) {
			status = READ_BAD_RECORD;
			break;
		}

		separator = fgetc(file);
		if (separator != ',' && separator != '\n' && separator != '\r' && separator != EOF) {
			status = READ_BAD_RECORD;
			break;
		}

		component = component_index(code);
		if (component < 0) {
			data->unknown++;
		} else if (time < 1 || time > MAX_T) {
			data->out_of_range++;
		} else {
			data->x[component][time - 1] = value;
			data->has[component][time - 1] = true;
			data->records++;
			if (time > data->n)
				data->n = (int)time;
		}
	}

	if (ferror(file))
		status = READ_IO_ERROR;
	else if (status == READ_BAD_RECORD)
		*error_at = number;

	fclose(file);
	return status;
}

static int component_index(char code[])
{
	size_t length = strlen(code);

	while (length > 0 && isspace((unsigned char)code[length - 1]))
		code[--length] = '\0';

	if (strcmp(code, "PWR") == 0)
		return 0;
	if (strcmp(code, "LAT") == 0)
		return 1;
	if (strcmp(code, "QRY") == 0)
		return 2;
	return -1;
}

static bool end_of_field(const char text[])
{
	int i = 0;
	while (isspace((unsigned char)text[i]))
		i++;
	return text[i] == '\0';
}
