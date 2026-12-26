/* Автор: Трофимовский Артём Анатольевич, бОТИ-261 */
#include <math.h>
#include "functions.h"

static double calc_q(double x_now, double x_old);
static int check_component(double q, double limit);
static bool is_incident(bool a, bool b, bool c);
static double calc_mean(const double values[], int start, int end);
static double calc_min(const double values[], int n);
static double calc_max(const double values[], int n);
static double calc_range(double min, double max);
static double calc_cv(const double values[], int n, double mean);
static void compare_interval_parts(const double values[], int n, int first_count, Stats *stats);

/* Сравниваю отсчёт i с i - k. Возвращаю число инцидентов за весь файл. */
int process_series(const Telemetry *data, int k, double limit, Result results[])
{
	int i, component, problem_count, state;
	int incidents = 0;
	bool problems[COMPONENTS];
	double q;

	for (i = 0; i < data->n; i++) {
		problem_count = 0;
		for (component = 0; component < COMPONENTS; component++) {
			q = NAN;
			state = NO_PAIR;
			if (i >= k && data->has[component][i] && data->has[component][i - k]) {
				q = calc_q(data->x[component][i], data->x[component][i - k]);
				state = check_component(q, limit);
			}

			results[i].q[component] = q;
			results[i].state[component] = state;
			problems[component] = state == TREVOGA || state == OSHIBKA;
			if (problems[component])
				problem_count++;
		}

		results[i].incident.count = 0;
		if (is_incident(problems[0], problems[1], problems[2])) {
			results[i].incident.time = i + 1;
			results[i].incident.type = 1;
			results[i].incident.count = problem_count;
			incidents++;
		}
	}

	return incidents;
}

/* Беру только те Q, которые удалось посчитать для этого компонента. */
Stats calculate_stats(const Result results[], int n, int component)
{
	double values[MAX_T];
	int i, count = 0, first_count = 0;
	Stats stats;

	for (i = 0; i < n; i++) {
		if (isfinite(results[i].q[component])) {
			values[count] = results[i].q[component];
			count++;
			if (i < n / 2)
				first_count++;
		}
	}

	stats.count = count;
	stats.mean = calc_mean(values, 0, count);
	stats.min = calc_min(values, count);
	stats.max = calc_max(values, count);
	stats.range = calc_range(stats.min, stats.max);
	stats.cv = calc_cv(values, count, stats.mean);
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

static double calc_mean(const double values[], int start, int end)
{
	double mean = 0.0;
	int i;

	if (start == end)
		return NAN;
	for (i = start; i < end; i++)
		mean += values[i] / (end - start);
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

static double calc_range(double min, double max)
{
	return max - min;
}

/* При среднем 0 делить нельзя. В выводе на месте CV будет «н/д». */
static double calc_cv(const double values[], int n, double mean)
{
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
	stats->first_mean = calc_mean(values, 0, first_count);
	stats->second_mean = calc_mean(values, first_count, n);
	stats->difference = stats->second_mean - stats->first_mean;
}
