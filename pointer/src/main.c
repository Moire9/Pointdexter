#include <stdio.h>
#include <stdbool.h>

#define LOGS

#ifdef LOGS
#define printf(...) printf(__VA_ARGS__)
#else
#define printf(...)
#endif

#include <BOARD.h>
#include <BNO055.h>
#include <IMU.h>

#define HISTORY_SIZE 1024


double get_accel_x() {
	return 0.009864253394 * (BNO055_ReadAccelX() + 14.75);
}

double get_accel_y() {
	return 0.009839518556 * (BNO055_ReadAccelY() + 85);
}

double get_accel_z() {
	return 0.009795307039 * (BNO055_ReadAccelZ() + 13);
}

__attribute__((noreturn))
void log_accel() {
	int_fast16_t idx = 0;
	double accel_x_history[HISTORY_SIZE] = {}, accel_y_history[HISTORY_SIZE] = {}, accel_z_history[HISTORY_SIZE] = {};

	bool done_collecting = false;

	// ReSharper disable once CppDFAEndlessLoop
	while (1) {
		const double accel_x = BNO055_ReadAccelX() // get_accel_x()
		, accel_y = BNO055_ReadAccelY() // get_accel_y()
		, accel_z = BNO055_ReadAccelZ() // get_accel_z()
		;

		accel_x_history[idx] = accel_x;
		accel_y_history[idx] = accel_y;
		accel_z_history[idx] = accel_z;
		idx = (idx + 1) & (HISTORY_SIZE - 1);
		if (idx == 0) done_collecting = true;

		double accel_x_avg = 0, accel_y_avg = 0, accel_z_avg = 0;
		for (int i = 0; i < HISTORY_SIZE; i++) {
			accel_x_avg += accel_x_history[i];
			accel_y_avg += accel_y_history[i];
			accel_z_avg += accel_z_history[i];
		}
		if (done_collecting) {
			accel_x_avg /= HISTORY_SIZE;
			accel_y_avg /= HISTORY_SIZE;
			accel_z_avg /= HISTORY_SIZE;
		} else {
			accel_x_avg /= idx;
			accel_y_avg /= idx;
			accel_z_avg /= idx;
		}

		if (done_collecting)
			printf("\rAccel: (%+5f, %+5f, %+5f)	 ", accel_x_avg, accel_y_avg, accel_z_avg);
		else
			printf("\rAccel: (%+5f, %+5f, %+5f) %4d", accel_x_avg, accel_y_avg, accel_z_avg, idx);
	}
}

int main() {
	BOARD_Init();

	printf("\r\n\n"
			"================ SERIAL INIT ================\r\n"
			"Program file: " __FILE__ "\r\n"
			"Compile time: " __DATE__ " " __TIME__ "\r\n\n");

	if (imu_init() != SUCCESS) return 1;

	log_accel();
}
