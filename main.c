/*
 * Автор: Трофимовский Артём Анатольевич, группа бОТИ-261
 * Курсовой проект "Реализация программы контроля облачной инфраструктуры"
 * Вариант 27. КТ2 - структура программы.
 */

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 5
#define COMPONENTS 3

enum {
	NORMA,
	TREVOGA,
	OSHIBKA
};

typedef struct {
	int time;
	int type;
	int count;
} Incident;

typedef struct {
	double q[COMPONENTS];
	int state[COMPONENTS];
	Incident incident;
} Result;

static int read_data(double pwr[], double lat[], double qry[], int n);
static double calc_q(double x_now, double x_old);
static int check_component(double q, double limit);
static bool is_incident(bool a, bool b, bool c);
static int process_series(double measurements[][N], int k, double limit, Result results[]);
static void print_results(double measurements[][N], int k, double limit, const Result results[]);
static double read_number(double min, double max, bool is_integer);

int main(void)
{
	double measurements[COMPONENTS][N];
	Result results[N];
	int k = 3;
	double limit = 2.0;
	int choice;
	int incidents;

	if (read_data(measurements[0], measurements[1], measurements[2], N) != 0)
		return 1;

	printf("Контроль облачной инфраструктуры. Вариант 27, КТ2.\n");

	for (;;) {
		printf("\n----- МЕНЮ -----\n");
		printf("1 - задать k (сейчас %d)\n", k);
		printf("2 - задать L (сейчас %g)\n", limit);
		printf("3 - посчитать и проверить\n");
		printf("0 - выход\n");
		printf("Ваш выбор: ");
		choice = (int)read_number(0, 3, true);
		if (choice <= 0)
			break;

		if (choice == 1) {
			printf("Введите целое k от 1 до %d: ", N - 1);
			k = (int)read_number(1, N - 1, true);
			if (k < 0)
				break;
		} else if (choice == 2) {
			printf("Введите L >= 0 (дробная часть через точку): ");
			limit = read_number(0, DBL_MAX, false);
			if (limit < 0)
				break;
		} else {
			incidents = process_series(measurements, k, limit, results);
			print_results(measurements, k, limit, results);
			printf("Всего инцидентов: %d\n", incidents);
		}
	}

	return 0;
}

static int read_data(double pwr[], double lat[], double qry[], int n)
{
	const double pwr_data[N] = { 45.5, 46.0, 46.5, 47.0, 52.9 };
	const double lat_data[N] = { 55.6, 53.6, 57.0, 55.0, 53.0 };
	const double qry_data[N] = { 33.9, 33.1, 32.4, 31.6, 30.9 };
	int i;

	if (n != N)
		return -1;

	for (i = 0; i < n; i++) {
		pwr[i] = pwr_data[i];
		lat[i] = lat_data[i];
		qry[i] = qry_data[i];
	}
	return 0;
}

static double calc_q(double x_now, double x_old)
{
	if (x_old == 0.0 || !isfinite(x_now) || !isfinite(x_old))
		return NAN;

	return (x_now - x_old) / x_old;
}

static int check_component(double q, double limit)
{
	if (!isfinite(q))
		return OSHIBKA;
	if (fabs(q) > limit)
		return TREVOGA;
	return NORMA;
}

static bool is_incident(bool a, bool b, bool c)
{
	return (a && b) || (a && c) || (b && c);
}

static int process_series(double measurements[][N], int k, double limit, Result results[])
{
	int incidents = 0;
	int i, component;
	bool pwr, lat, qry;
	Result *result;

	for (i = k; i < N; i++) {
		result = &results[i];
		for (component = 0; component < COMPONENTS; component++) {
			result->q[component] = calc_q(measurements[component][i], measurements[component][i - k]);
			result->state[component] = check_component(result->q[component], limit);
		}

		pwr = result->state[0] != NORMA;
		lat = result->state[1] != NORMA;
		qry = result->state[2] != NORMA;
		result->incident.count = 0;
		if (is_incident(pwr, lat, qry)) {
			result->incident.time = i + 1;
			result->incident.type = 1;
			result->incident.count = pwr + lat + qry;
			incidents++;
		}
	}

	return incidents;
}

static void print_results(double measurements[][N], int k, double limit, const Result results[])
{
	const char *names[COMPONENTS] = { "PWR", "LAT", "QRY" };
	const Result *result;
	double x_now, x_old;
	int i, j, component, state;

	printf("\nk = %d, L = %g\n", k, limit);
	printf("Первые %d отсч. пропущены: для них нет X[i-k].\n\n", k);

	for (i = k; i < N; i++) {
		result = &results[i];
		j = i - k;
		printf("--- Отсчет %d (пара с отсчетом %d) ---\n", i + 1, j + 1);

		for (component = 0; component < COMPONENTS; component++) {
			x_now = measurements[component][i];
			x_old = measurements[component][j];
			state = result->state[component];
			if (state == OSHIBKA) {
				if (x_old == 0.0)
					printf("  %s: ОШИБКА (деление на ноль)\n", names[component]);
				else
					printf("  %s: ОШИБКА (неконечное значение)\n", names[component]);
			} else {
				printf("  %s: (%g - %g) / %g = %.4f - %s\n", names[component],
					x_now, x_old, x_old, result->q[component],
					state == TREVOGA ? "ТРЕВОГА" : "НОРМА");
			}
		}

		if (result->incident.count > 0) {
			printf("  -> ИНЦИДЕНТ: time = %d, type = %d, count = %d\n",
				result->incident.time, result->incident.type, result->incident.count);
		} else {
			printf("  -> инцидента нет\n");
		}
		printf("\n");
	}
}

static double read_number(double min, double max, bool is_integer)
{
	char line[128];
	char *end;
	double number;
	int ch;

	for (;;) {
		fflush(stdout);
		if (fgets(line, sizeof line, stdin) == NULL)
			return -1;

		if (strchr(line, '\n') == NULL && !feof(stdin)) {
			do {
				ch = getchar();
			} while (ch != '\n' && ch != EOF);
		} else {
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
		}
		printf("Некорректный ввод. Попробуйте еще раз: ");
	}
}
