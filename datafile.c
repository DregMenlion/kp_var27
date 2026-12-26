/* Автор: Трофимовский Артём Анатольевич, бОТИ-261 */
#define _CRT_SECURE_NO_WARNINGS
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "functions.h"

static int component_index(char code[]);

/* Из каждой записи беру код, номер отсчёта и значение. Номер плохой записи передаю в меню. */
int read_data(const char *filename, Telemetry *data, int *error_at)
{
	FILE *file;
	char code[32], separator;
	int fields, byte, number = 0, component, status = READ_OK;
	int time;
	double value;
	Telemetry empty = { 0 };

	*data = empty;
	*error_at = 0;
	file = fopen(filename, "r");
	if (file == NULL)
		return READ_OPEN_ERROR;

	/* Блокнот иногда добавляет в начало файла метку UTF-8. Пропускаю её. */
	byte = fgetc(file);
	if (byte == 0xef) {
		if (fgetc(file) != 0xbb || fgetc(file) != 0xbf) {
			fclose(file);
			*error_at = 1;
			return READ_BAD_RECORD;
		}
	} else if (byte != EOF) {
		ungetc(byte, file);
	}

	/* Сразу читаю код, целый номер и дробное значение. */
	while ((fields = fscanf(file, " %31[^,\r\n], %9d , %lf", code, &time, &value)) != EOF) {
		number++;
		if (fields != 3 || !isfinite(value)) {
			status = READ_BAD_RECORD;
			break;
		}

		/* Между записями может быть запятая или новая строка. */
		do {
			fields = fscanf(file, "%c", &separator);
		} while (fields == 1 && (separator == ' ' || separator == '\t'));

		if (fields != EOF && separator != ',' && separator != '\n' && separator != '\r') {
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
				data->n = time;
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
