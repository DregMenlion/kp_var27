/* Автор: Трофимовский Артём Анатольевич, бОТИ-261 */
#include <math.h>
#include "functions.h"

static double calc_q(double x_now, double x_old);
static int check_component(double q, double limit);
static bool is_incident(bool a, bool b, bool c);
static double calc_mean(const double values[], int n);
static double calc_min(const double values[], int n);
static double calc_max(const double values[], int n);
static double calc_range(const double values[], int n);
static double calc_cv(const double values[], int n);
static void compare_interval_parts(const double values[], int n, int first_count, Stats *stats);

/* Считает Q и состояния для доступных пар, возвращает число инцидентов. */
int process_series(const Telemetry *data, int k, double limit, Result results[])
{
	int incidents = 0;
	int i, component;
	bool pwr, lat, qry;
	Result *result;

	for (i = 0; i < data->n; i++) {
		result = &results[i];
		for (component = 0; component < COMPONENTS; component++) {
			if (i < k || !data->has[component][i] || !data->has[component][i - k]) {
				result->q[component] = NAN;
				result->state[component] = NO_PAIR;
			} else {
				result->q[component] = calc_q(data->x[component][i], data->x[component][i - k]);
				result->state[component] = check_component(result->q[component], limit);
			}
		}

		pwr = result->state[0] == TREVOGA || result->state[0] == OSHIBKA;
		lat = result->state[1] == TREVOGA || result->state[1] == OSHIBKA;
		qry = result->state[2] == TREVOGA || result->state[2] == OSHIBKA;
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

/* Копирует только рассчитанные Q одного компонента, сохраняя порядок. */
Stats calculate_stats(const Result results[], int n, int component)
{
	double values[MAX_T];
	int i, count = 0, first_count = 0;
	Stats stats;

	for (i = 0; i < n; i++) {
		if (results[i].state[component] == NORMA || results[i].state[component] == TREVOGA) {
			values[count++] = results[i].q[component];
			if (i < n / 2)
				first_count++;
		}
	}

	stats.count = count;
	stats.mean = calc_mean(values, count);
	stats.min = calc_min(values, count);
	stats.max = calc_max(values, count);
	stats.range = calc_range(values, count);
	stats.cv = calc_cv(values, count);
	compare_interval_parts(values, count, first_count, &stats);
	return stats;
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

static double calc_mean(const double values[], int n)
{
	double mean = 0.0;
	int i;

	if (n == 0)
		return NAN;
	for (i = 0; i < n; i++)
		mean += values[i] / n;
	return mean;
}

static double calc_min(const double values[], int n)
{
	double min;
	int i;

	if (n == 0)
		return NAN;
	min = values[0];
	for (i = 1; i < n; i++)
		if (values[i] < min)
			min = values[i];
	return min;
}

static double calc_max(const double values[], int n)
{
	double max;
	int i;

	if (n == 0)
		return NAN;
	max = values[0];
	for (i = 1; i < n; i++)
		if (values[i] > max)
			max = values[i];
	return max;
}

static double calc_range(const double values[], int n)
{
	return calc_max(values, n) - calc_min(values, n);
}

/* Коэффициент вариации в процентах. Для среднего 0 не определён. */
static double calc_cv(const double values[], int n)
{
	double mean = calc_mean(values, n);
	double sum = 0.0;
	double delta;
	int i;

	if (!isfinite(mean) || mean == 0.0)
		return NAN;

	for (i = 0; i < n; i++) {
		delta = (values[i] - mean) / fabs(mean);
		sum += delta * delta / n;
	}

	return 100.0 * sqrt(sum);
}

static void compare_interval_parts(const double values[], int n, int first_count, Stats *stats)
{
	stats->first_mean = calc_mean(values, first_count);
	stats->second_mean = calc_mean(values + first_count, n - first_count);
	stats->difference = stats->second_mean - stats->first_mean;
}
