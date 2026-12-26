/* Автор: Трофимовский Артём Анатольевич, бОТИ-261 */
#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <stdbool.h>

#define MAX_T 100
#define COMPONENTS 3
#define DEFAULT_K 3
#define DEFAULT_LIMIT 2.0

enum { NORMA, TREVOGA, OSHIBKA, NO_PAIR };
enum { READ_OK, READ_OPEN_ERROR, READ_BAD_RECORD, READ_IO_ERROR };

typedef struct {
	double x[COMPONENTS][MAX_T];
	bool has[COMPONENTS][MAX_T]; /* Была ли запись в файле. Ноль тоже значение. */
	int n; /* Самый большой номер, который прочитал из файла. */
	int records;
	int unknown;
	int out_of_range;
} Telemetry;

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

typedef struct {
	int count;
	double mean, min, max, range, cv;
	double first_mean, second_mean, difference;
} Stats;

int read_data(const char *filename, Telemetry *data, int *error_at);
int process_series(const Telemetry *data, int k, double limit, Result results[]);
Stats calculate_stats(const Result results[], int n, int component);

#endif
