/*
 * Автор: Трофимовский Артём Анатольевич, группа бОТИ-261
 *
 * Курсовой проект "Реализация программы контроля облачной инфраструктуры"
 * Вариант 27. КТ1 - пять тестовых значений.
 * Считаю Q = (X[i] - X[i-1]) / X[i-1] для PWR, LAT, QRY,
 * из 5 значений получается 4 Q, и на каждом отсчете
 * проверяю правило "два из трех".
 */

#include <stdio.h>
#include <locale.h>

#define N 5		/* сколько отсчетов */
#define LIMIT 2.0f	/* порог L */
#define MIN_ALARM 2	/* сколько компонентов в тревоге нужно для инцидента */
#define INC_TYPE 1	/* тип инцидента "два из трех" */

typedef struct {
	int time;	/* номер отсчета */
	int type;	/* тип инцидента */
	int count;	/* сколько компонентов в тревоге */
} Incident;

float calc_q(float x_now, float x_old);
int is_alarm(float q);

int main()
{
	/* данные из карточки, разложил по времени t = 1..5, ZZZ выкинул */
	float pwr[N] = { 45.5f, 46.0f, 46.5f, 47.0f, 52.9f };
	float lat[N] = { 55.6f, 53.6f, 57.0f, 55.0f, 53.0f };
	float qry[N] = { 33.9f, 33.1f, 32.4f, 31.6f, 30.9f };
	float q_pwr, q_lat, q_qry;	/* Q для каждого компонента */
	int alarms;			/* сколько компонентов в тревоге на отсчете */
	int incidents = 0;		/* сколько всего инцидентов */
	Incident inc;			/* найденный инцидент */
	int i;

	setlocale(LC_ALL, "RUS");

	printf("Здравствуйте! Это программа контроля облачной инфраструктуры (вариант 27).\n");
	printf("Она считает, насколько изменились показатели PWR, LAT, QRY\n");
	printf("по сравнению с прошлым отсчетом, и ищет инциденты: когда в тревоге 2 или 3 компонента.\n");
	printf("L = %.1f\n\n", LIMIT);

	printf("Отсчет 1: прошлого значения нет, Q не считается\n\n");

	/* начинаю с i = 1, потому что у первого значения нет прошлого */
	for (i = 1; i < N; i++) {
		q_pwr = calc_q(pwr[i], pwr[i - 1]);
		q_lat = calc_q(lat[i], lat[i - 1]);
		q_qry = calc_q(qry[i], qry[i - 1]);

		alarms = 0;
		printf("--- Отсчет %d (пара с отсчетом %d) ---\n", i + 1, i);

		printf("  PWR: (%.1f - %.1f) / %.1f = %.4f - ", pwr[i], pwr[i - 1], pwr[i - 1], q_pwr);
		if (is_alarm(q_pwr) == 1) {
			printf("ТРЕВОГА\n");
			alarms++;
		} else {
			printf("НОРМА\n");
		}

		printf("  LAT: (%.1f - %.1f) / %.1f = %.4f - ", lat[i], lat[i - 1], lat[i - 1], q_lat);
		if (is_alarm(q_lat) == 1) {
			printf("ТРЕВОГА\n");
			alarms++;
		} else {
			printf("НОРМА\n");
		}

		printf("  QRY: (%.1f - %.1f) / %.1f = %.4f - ", qry[i], qry[i - 1], qry[i - 1], q_qry);
		if (is_alarm(q_qry) == 1) {
			printf("ТРЕВОГА\n");
			alarms++;
		} else {
			printf("НОРМА\n");
		}

		/* правило "два из трех" */
		if (alarms >= MIN_ALARM) {
			inc.time = i + 1;
			inc.type = INC_TYPE;
			inc.count = alarms;
			printf("  -> ИНЦИДЕНТ! time = %d, type = %d, count = %d\n\n", inc.time, inc.type, inc.count);
			incidents++;
		} else {
			printf("  -> инцидента нет\n\n");
		}
	}

	printf("Всего инцидентов: %d\n", incidents);
	printf("\nНажмите Enter, чтобы выйти");
	getchar();
	return 0;
}

/*
 * считает Q = (x_now - x_old) / x_old
 * x_now - текущее значение X[i], x_old - прошлое значение X[i-1]
 * возвращает Q
 */
float calc_q(float x_now, float x_old)
{
	return (x_now - x_old) / x_old;
}

/*
 * проверяет в тревоге компонент или нет
 * q - посчитанное Q компонента
 * возвращает 1 если тревога (|q| > L), 0 если норма
 */
int is_alarm(float q)
{
	if (q > LIMIT || q < -LIMIT)
		return 1;
	return 0;
}
