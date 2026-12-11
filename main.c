/*
 * Автор: Трофимовский Артём Анатольевич, бОТИ-261
 * Контроль облачной инфраструктуры. Вариант 27, КТ3.
 */

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "functions.h"

#define INPUT_SIZE 256

static bool read_line(char line[]);
static double read_number(double min, double max, bool is_integer);
static void print_results(const Telemetry *data, const Result results[], int k, const char *names[]);
static void print_statistics(const Result results[], int n, const char *names[]);
static void print_value(const char *label, double value);

int main(void)
{
	const char *names[COMPONENTS] = { "PWR", "LAT", "QRY" };
	Telemetry data = { 0 }, loaded;
	Result results[MAX_T];
	char filename[INPUT_SIZE];
	int k = DEFAULT_K;
	double limit = DEFAULT_LIMIT;
	int choice, status, error_at, incidents;

	printf("Контроль облачной инфраструктуры. Вариант 27, КТ3.\n");

	for (;;) {
		printf("\n1 - загрузить файл (сейчас отсчётов: %d)\n", data.n);
		printf("2 - задать k (сейчас %d)\n", k);
		printf("3 - задать L (сейчас %g)\n", limit);
		printf("4 - посчитать Q, инциденты и статистику\n");
		printf("0 - выход\nВаш выбор: ");
		choice = (int)read_number(0, 4, true);
		if (choice <= 0)
			break;

		switch (choice) {
		case 1:
			printf("Имя файла (Enter - data.txt): ");
			if (!read_line(filename))
				return 0;

			status = read_data(filename[0] == '\0' ? "data.txt" : filename, &loaded, &error_at);
			if (status == READ_OPEN_ERROR) {
				printf("Не получилось открыть файл.\n");
			} else if (status == READ_IO_ERROR) {
				printf("Ошибка чтения файла.\n");
			} else if (status == READ_BAD_RECORD) {
				printf("Ошибка в записи %d. Файл не загружен.\n", error_at);
			} else {
				printf("Пропущено: неизвестный код %d, номер вне диапазона %d.\n",
					loaded.unknown, loaded.out_of_range);
				if (loaded.n > 0) {
					data = loaded;
					printf("Загружено записей: %d. Последний отсчёт: %d.\n", data.records, data.n);
				} else if (loaded.unknown == 0 && loaded.out_of_range == 0) {
					printf("Файл пуст.\n");
				} else {
					printf("Нет подходящих записей PWR, LAT или QRY.\n");
				}
			}
			break;

		case 2:
			printf("Введите целое k от 1 до %d: ", MAX_T - 1);
			k = (int)read_number(1, MAX_T - 1, true);
			if (k < 0)
				return 0;
			break;

		case 3:
			printf("Введите L >= 0 (дробная часть через точку): ");
			limit = read_number(0, DBL_MAX, false);
			if (limit < 0)
				return 0;
			break;

		case 4:
			if (data.n == 0) {
				printf("Сначала загрузите файл.\n");
			} else if (k >= data.n) {
				printf("При k = %d и %d отсчётах нет пар для расчёта.\n", k, data.n);
			} else {
				incidents = process_series(&data, k, limit, results);
				printf("\nk = %d, L = %g. Первые %d отсчётов без пары.\n", k, limit, k);
				print_results(&data, results, k, names);
				printf("Всего инцидентов: %d\n", incidents);
				print_statistics(results, data.n, names);
			}
			break;
		}
	}

	return 0;
}

static bool read_line(char line[])
{
	int ch;

	for (;;) {
		fflush(stdout);
		if (fgets(line, INPUT_SIZE, stdin) == NULL)
			return false;

		if (strchr(line, '\n') != NULL || feof(stdin)) {
			line[strcspn(line, "\r\n")] = '\0';
			return true;
		}

		do {
			ch = getchar();
		} while (ch != '\n' && ch != EOF);
		printf("Слишком длинная строка. Введите заново: ");
	}
}

static double read_number(double min, double max, bool is_integer)
{
	char line[INPUT_SIZE];
	char *end;
	double number;

	while (read_line(line)) {
		errno = 0;
		if (is_integer)
			number = (double)strtol(line, &end, 10);
		else
			number = strtod(line, &end);

		if (end != line) {
			while (isspace((unsigned char)*end))
				end++;
			if (*end == '\0' && errno == 0 && number >= min && number <= max)
				return number;
		}
		printf("Некорректный ввод. Попробуйте ещё раз: ");
	}
	return -1;
}

static void print_results(const Telemetry *data, const Result results[], int k, const char *names[])
{
	int i, component, state;
	const Incident *inc;

	for (i = k; i < data->n; i++) {
		printf("\nОтсчёт %d (пара с %d)\n", i + 1, i + 1 - k);
		for (component = 0; component < COMPONENTS; component++) {
			state = results[i].state[component];
			if (state == NO_PAIR) {
				printf("  %s: нет пары\n", names[component]);
			} else if (state == OSHIBKA) {
				if (data->x[component][i - k] == 0.0)
					printf("  %s: ОШИБКА (деление на ноль)\n", names[component]);
				else
					printf("  %s: ОШИБКА (неконечное Q)\n", names[component]);
			} else {
				printf("  %s: Q = %.4f, %s\n", names[component],
					results[i].q[component], state == TREVOGA ? "ТРЕВОГА" : "НОРМА");
			}
		}

		inc = &results[i].incident;
		if (inc->count > 0)
			printf("  ИНЦИДЕНТ: time = %d, type = %d, count = %d\n", inc->time, inc->type, inc->count);
	}
}

static void print_statistics(const Result results[], int n, const char *names[])
{
	Stats stats;
	int component;

	printf("\nСтатистика по Q. Части интервала: 1..%d и %d..%d.\n", n / 2, n / 2 + 1, n);
	for (component = 0; component < COMPONENTS; component++) {
		stats = calculate_stats(results, n, component);
		printf("%s, значений Q: %d\n", names[component], stats.count);
		if (stats.count == 0)
			continue;

		print_value("среднее", stats.mean);
		print_value("min", stats.min);
		print_value("max", stats.max);
		print_value("размах", stats.range);
		print_value("CV, %", stats.cv);
		printf("\n");
		print_value("среднее в первой части", stats.first_mean);
		print_value("во второй части", stats.second_mean);
		print_value("разница (вторая - первая)", stats.difference);
		printf("\n");
	}
}

static void print_value(const char *label, double value)
{
	if (isfinite(value))
		printf("  %s = %.6g", label, value);
	else
		printf("  %s = н/д", label);
}
