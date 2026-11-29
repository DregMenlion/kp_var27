/*
 * Автор: Трофимовский Артём Анатольевич, группа бОТИ-261
 *
 * Курсовой проект "Реализация программы контроля облачной инфраструктуры"
 * Вариант 27. КТ2 - структура программы.
 */

#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define N 5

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

static int read_data(double pwr[], double lat[], double qry[], int n);
static double calc_q(double x_now, double x_old);
static int check_component(double q, double limit);
static int is_incident(int a, int b, int c);
static int print_component(const char *name, double x_now, double x_old, double limit);
static int check_all(const double pwr[], const double lat[], const double qry[], int k, double limit);
static double read_number(double min, double max, int whole);

int main(void)
{
	double pwr[N], lat[N], qry[N];
	int k = 3;
	double limit = 2.0;

	if (read_data(pwr, lat, qry, N) != 0)
		return 1;

#ifdef _WIN32
	UINT output_cp = GetConsoleOutputCP();
	SetConsoleOutputCP(CP_UTF8);
#endif

	printf("Контроль облачной инфраструктуры. Вариант 27, КТ2.\n");

	for (;;) {
		printf("\n----- МЕНЮ -----\n");
		printf("1 - задать k (сейчас %d)\n", k);
		printf("2 - задать L (сейчас %g)\n", limit);
		printf("3 - посчитать и проверить\n");
		printf("0 - выход\n");
		printf("Ваш выбор: ");
		int choice = (int)read_number(0, 3, 1);
		if (choice <= 0)
			break;

		if (choice == 1) {
			printf("Введите целое k от 1 до %d: ", N - 1);
			k = (int)read_number(1, N - 1, 1);
			if (k < 0)
				break;
		} else if (choice == 2) {
			printf("Введите L >= 0 (дробная часть через точку): ");
			limit = read_number(0, DBL_MAX, 0);
			if (limit < 0)
				break;
		} else {
			int incidents = check_all(pwr, lat, qry, k, limit);
			printf("Всего инцидентов: %d\n", incidents);
		}
	}

#ifdef _WIN32
	if (output_cp != 0)
		SetConsoleOutputCP(output_cp);
#endif
	return 0;
}

static int read_data(double pwr[], double lat[], double qry[], int n)
{
	const double pwr_data[N] = { 45.5, 46.0, 46.5, 47.0, 52.9 };
	const double lat_data[N] = { 55.6, 53.6, 57.0, 55.0, 53.0 };
	const double qry_data[N] = { 33.9, 33.1, 32.4, 31.6, 30.9 };

	if (n != N)
		return -1;

	for (int i = 0; i < n; i++) {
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

static int is_incident(int a, int b, int c)
{
	return (a && b) || (a && c) || (b && c);
}

static int print_component(const char *name, double x_now, double x_old, double limit)
{
	double q = calc_q(x_now, x_old);
	int state = check_component(q, limit);

	if (state == OSHIBKA) {
		if (x_old == 0.0)
			printf("  %s: ОШИБКА (деление на ноль)\n", name);
		else
			printf("  %s: ОШИБКА (неконечное значение)\n", name);
	} else {
		printf("  %s: (%g - %g) / %g = %.4f - %s\n",
			name, x_now, x_old, x_old, q, state == TREVOGA ? "ТРЕВОГА" : "НОРМА");
	}
	return state;
}

static int check_all(const double pwr[], const double lat[], const double qry[], int k, double limit)
{
	int incidents = 0;

	printf("\nk = %d, L = %g\n", k, limit);
	printf("Первые %d отсч. пропущены: для них нет X[i-k].\n\n", k);

	for (int i = k; i < N; i++) {
		int j = i - k;
		printf("--- Отсчет %d (пара с отсчетом %d) ---\n", i + 1, j + 1);
		int a = print_component("PWR", pwr[i], pwr[j], limit) != NORMA;
		int b = print_component("LAT", lat[i], lat[j], limit) != NORMA;
		int c = print_component("QRY", qry[i], qry[j], limit) != NORMA;

		if (is_incident(a, b, c)) {
			Incident inc = { i + 1, 1, a + b + c };
			printf("  -> ИНЦИДЕНТ: time = %d, type = %d, count = %d\n", inc.time, inc.type, inc.count);
			incidents++;
		} else {
			printf("  -> инцидента нет\n");
		}
		printf("\n");
	}
	return incidents;
}

static double read_number(double min, double max, int whole)
{
	char line[128];

	for (;;) {
		fflush(stdout);
		if (fgets(line, sizeof line, stdin) == NULL)
			return -1;

		if (strchr(line, '\n') == NULL && !feof(stdin)) {
			int ch;
			do {
				ch = getchar();
			} while (ch != '\n' && ch != EOF);
		} else {
			char *end;
			double number;

			errno = 0;
			if (whole)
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
