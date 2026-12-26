/*
 * Автор: Трофимовский Артём Анатольевич, бОТИ-261
 * Контроль облачной инфраструктуры. Вариант 27, КТ3.
 */

#define _CRT_SECURE_NO_WARNINGS
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <windows.h>
#include "functions.h"

#define INPUT_SIZE 256

static bool load_file(Telemetry *data);
static bool finish_line(void);
static int read_int(int min, int max);
static double read_double(void);
static void print_results(const Telemetry *data, const Result results[], int k, const char *names[]);
static void print_statistics(const Stats stats[], int n, const char *names[]);
static void print_value(const char *label, double value);

int main(void)
{
	const char *names[COMPONENTS] = { "PWR", "LAT", "QRY" };
	Telemetry data = { 0 };
	Result results[MAX_T];
	Stats stats[COMPONENTS];
	int k = DEFAULT_K;
	double limit = DEFAULT_LIMIT;
	int choice, component, incidents;
	SetConsoleOutputCP(CP_UTF8);

	printf("Контроль облачной инфраструктуры. Вариант 27, КТ3.\n");

	for (;;) {
		printf("\n1 - загрузить файл (сейчас отсчётов: %d)\n", data.n);
		printf("2 - задать k (сейчас %d)\n", k);
		printf("3 - задать L (сейчас %g)\n", limit);
		printf("4 - посчитать Q, инциденты и статистику\n");
		printf("0 - выход\nВаш выбор: ");
		choice = read_int(0, 4);
		if (choice <= 0)
			break;

		switch (choice) {
		case 1:
			if (!load_file(&data))
				return 0;
			break;

		case 2:
			printf("Введите целое k от 1 до %d: ", MAX_T - 1);
			k = read_int(1, MAX_T - 1);
			if (k < 0)
				return 0;
			break;

		case 3:
			printf("Введите L >= 0 (дробная часть через точку): ");
			limit = read_double();
			if (limit < 0)
				return 0;
			break;

		case 4:
			if (data.n == 0) {
				printf("Сначала загрузите файл.\n");
				break;
			}
			if (k >= data.n) {
				printf("При k = %d и %d отсчётах нет пар для расчёта.\n", k, data.n);
				break;
			}

			incidents = process_series(&data, k, limit, results);
			for (component = 0; component < COMPONENTS; component++)
				stats[component] = calculate_stats(results, data.n, component);

			printf("\nk = %d, L = %g. Первые %d отсчётов без пары.\n", k, limit, k);
			print_results(&data, results, k, names);
			printf("Всего инцидентов: %d\n", incidents);
			print_statistics(stats, data.n, names);
			break;
		}
	}

	return 0;
}

/* Новый файл сначала читаю отдельно. При ошибке остаются прежние данные. */
static bool load_file(Telemetry *data)
{
	char filename[INPUT_SIZE] = "";
	const char *name = filename;
	Telemetry loaded;
	int status, error_at, fields;

	printf("Имя файла (Enter - data.txt): ");
	fields = fscanf(stdin, "%255[^\r\n]", filename);
	if (fields == EOF)
		return false;
	if (!finish_line()) {
		printf("Слишком длинное имя файла.\n");
		return true;
	}
	if (filename[0] == '\0')
		name = "data.txt";

	status = read_data(name, &loaded, &error_at);
	if (status == READ_OPEN_ERROR) {
		printf("Не получилось открыть файл.\n");
		return true;
	}
	if (status == READ_IO_ERROR) {
		printf("Ошибка чтения файла.\n");
		return true;
	}
	if (status == READ_BAD_RECORD) {
		printf("Ошибка в записи %d. Файл не загружен.\n", error_at);
		return true;
	}

	printf("Пропущено: неизвестный код %d, номер вне диапазона %d.\n",
		loaded.unknown, loaded.out_of_range);
	if (loaded.n > 0) {
		*data = loaded;
		printf("Загружено записей: %d. Последний отсчёт: %d.\n", data->records, data->n);
	} else if (loaded.unknown == 0 && loaded.out_of_range == 0) {
		printf("Файл пуст.\n");
	} else {
		printf("Нет подходящих записей PWR, LAT или QRY.\n");
	}
	return true;
}

/* Убираю остаток строки, чтобы он не попал в следующий пункт меню. */
static bool finish_line(void)
{
	char ch;
	bool only_spaces = true;

	while (fscanf(stdin, "%c", &ch) == 1 && ch != '\n') {
		if (!isspace((unsigned char)ch))
			only_spaces = false;
	}
	return only_spaces;
}

static int read_int(int min, int max)
{
	int value, fields;
	bool end;

	for (;;) {
		fflush(stdout);
		fields = fscanf(stdin, "%9d", &value);
		if (fields == EOF)
			return -1;
		end = finish_line();
		if (fields == 1 && end && value >= min && value <= max)
			return value;
		printf("Некорректный ввод. Попробуйте ещё раз: ");
	}
}

static double read_double(void)
{
	double value;
	int fields;
	bool end;

	for (;;) {
		fflush(stdout);
		fields = fscanf(stdin, "%lf", &value);
		if (fields == EOF)
			return -1;
		end = finish_line();
		if (fields == 1 && end && isfinite(value) && value >= 0)
			return value;
		printf("Некорректный ввод. Попробуйте ещё раз: ");
	}
}

static void print_results(const Telemetry *data, const Result results[], int k, const char *names[])
{
	int i, component, state;
	Incident incident;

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

		if (results[i].incident.count > 0) {
			incident = results[i].incident;
			printf("  ИНЦИДЕНТ: time = %d, type = %d, count = %d\n", incident.time, incident.type, incident.count);
		}
	}
}

static void print_statistics(const Stats stats[], int n, const char *names[])
{
	Stats current;
	int component;

	printf("\nСтатистика по Q. Части интервала: 1..%d и %d..%d.\n", n / 2, n / 2 + 1, n);
	for (component = 0; component < COMPONENTS; component++) {
		current = stats[component];
		printf("%s, значений Q: %d\n", names[component], current.count);
		if (current.count == 0)
			continue;

		print_value("среднее", current.mean);
		print_value("min", current.min);
		print_value("max", current.max);
		print_value("размах", current.range);
		print_value("CV, %", current.cv);
		printf("\n");
		print_value("среднее в первой части", current.first_mean);
		print_value("во второй части", current.second_mean);
		print_value("разница (вторая - первая)", current.difference);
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
