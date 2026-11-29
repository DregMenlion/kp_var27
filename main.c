/*
 * Автор: Трофимовский Артём Анатольевич, группа бОТИ-261
 * Курсовой проект "Реализация программы контроля облачной инфраструктуры"
 * Вариант 27. КТ1 - пять тестовых значений, k = 1.
 */

#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define N 5
#define LIMIT 2.0

typedef struct {
	int time;
	int type;
	int count;
} Incident;

int read_data(double pwr[], double lat[], double qry[], int n);
double calc_q(double x_now, double x_old);
bool is_alarm(double q);
bool report_component(const char *name, double x_now, double x_old);

int main(void)
{
	double pwr[N], lat[N], qry[N];
	int incidents = 0;
	int problems;
	int i;

	if (read_data(pwr, lat, qry, N) != 0)
		return 1;

#ifdef _WIN32
	UINT output_cp = GetConsoleOutputCP();
	SetConsoleOutputCP(CP_UTF8);
#endif

	printf("Здравствуйте! Это программа контроля облачной инфраструктуры (вариант 27).\n");
	printf("Она сравнивает соседние отсчеты PWR, LAT и QRY и ищет инциденты.\n");
	printf("k = 1, L = %.1f\n\n", LIMIT);
	printf("Отсчет 1: прошлого значения нет, Q не считается\n\n");

	for (i = 1; i < N; i++) {
		printf("--- Отсчет %d (пара с отсчетом %d) ---\n", i + 1, i);
		problems = report_component("PWR", pwr[i], pwr[i - 1]);
		problems += report_component("LAT", lat[i], lat[i - 1]);
		problems += report_component("QRY", qry[i], qry[i - 1]);

		if (problems >= 2) {
			Incident inc = { i + 1, 1, problems };
			printf("  -> ИНЦИДЕНТ! time = %d, type = %d, count = %d\n\n", inc.time, inc.type, inc.count);
			incidents++;
		} else {
			printf("  -> инцидента нет\n\n");
		}
	}

	printf("Всего инцидентов: %d\n", incidents);
#ifdef _WIN32
	if (output_cp != 0)
		SetConsoleOutputCP(output_cp);
#endif
	return 0;
}

int read_data(double pwr[], double lat[], double qry[], int n)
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

double calc_q(double x_now, double x_old)
{
	if (x_old == 0.0)
		return NAN;

	return (x_now - x_old) / x_old;
}

bool is_alarm(double q)
{
	return fabs(q) > LIMIT;
}

bool report_component(const char *name, double x_now, double x_old)
{
	double q = calc_q(x_now, x_old);
	bool alarm;

	if (!isfinite(q)) {
		printf("  %s: ОШИБКА расчета Q\n", name);
		return true;
	}

	alarm = is_alarm(q);
	printf("  %s: (%.1f - %.1f) / %.1f = %.4f - %s\n",
		name, x_now, x_old, x_old, q, alarm ? "ТРЕВОГА" : "НОРМА");
	return alarm;
}
