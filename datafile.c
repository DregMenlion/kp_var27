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
static bool parse_fields(const char time_text[], const char value_text[], long *time, double *value);

/* Читает записи по три поля. При ошибке формата сообщает номер записи. */
int read_data(const char *filename, Telemetry *data, int *error_at)
{
	FILE *file;
	char code[32], time_text[32], value_text[64];
	int fields, separator, number = 0, component, status = READ_OK;
	long time;
	double value;

	*data = (Telemetry){ 0 };
	*error_at = 0;
	file = fopen(filename, "r");
	if (file == NULL)
		return READ_OPEN_ERROR;

	/* Пропускаем метку UTF-8, если редактор добавил её в начало файла. */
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
		if (fields != 3 || !parse_fields(time_text, value_text, &time, &value)) {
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

static bool parse_fields(const char time_text[], const char value_text[], long *time, double *value)
{
	char *end;

	/* Если номер слишком большой для long, strtol вернёт LONG_MAX.
	   Такой номер тоже пропустим при проверке 1..MAX_T. */
	*time = strtol(time_text, &end, 10);
	if (end == time_text)
		return false;
	while (isspace((unsigned char)*end))
		end++;
	if (*end != '\0')
		return false;

	errno = 0;
	*value = strtod(value_text, &end);
	if (end == value_text || errno == ERANGE || !isfinite(*value))
		return false;
	while (isspace((unsigned char)*end))
		end++;
	return *end == '\0';
}
