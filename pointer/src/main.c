#include "main.h"

#include <stdio.h>
#include <stdbool.h>

#include <BOARD.h>
#include <IMU.h>

#define HISTORY_SIZE 16
#if (HISTORY_SIZE != 1) && (HISTORY_SIZE & (HISTORY_SIZE - 1))
#error "HISTORY_SIZE must be power of two"
#endif

__attribute__((noreturn))
void log_orientation() {
	int_fast16_t idx = 0;
	double heading_history[HISTORY_SIZE] = {},
		pitch_history[HISTORY_SIZE] = {},
		roll_history[HISTORY_SIZE] = {};

	bool done_collecting = false;

	// ReSharper disable once CppDFAEndlessLoop
	while (1) {
		const double heading = imu_heading(), pitch = imu_pitch(), roll = imu_roll();

		heading_history[idx] = heading;
		pitch_history[idx] = pitch;
		roll_history[idx] = roll;
		idx = (idx + 1) & (HISTORY_SIZE - 1);
		if (idx == 0) done_collecting = true;

		double heading_avg = 0, pitch_avg = 0, roll_avg = 0;
		for (int i = 0; i < HISTORY_SIZE; i++) {
			heading_avg += heading_history[i];
			pitch_avg += pitch_history[i];
			roll_avg += roll_history[i];
		}
		if (done_collecting) {
			heading_avg /= HISTORY_SIZE;
			pitch_avg /= HISTORY_SIZE;
			roll_avg /= HISTORY_SIZE;
		} else {
			heading_avg /= idx;
			pitch_avg /= idx;
			roll_avg /= idx;
		}

		if (done_collecting)
			printf("\rFacing: (%+5f, %+5f, %+5f)        ", heading_avg, pitch_avg, roll_avg);
		else
			printf("\rFacing: (%+5f, %+5f, %+5f) %4d", heading_avg, pitch_avg, roll_avg, idx);
	}
}

int main() {
	BOARD_Init();

	LOG("\r\n\n"
			"================ STM32 INIT ================\r\n"
			"Program file: " __FILE__ "\r\n"
			"Compile time: " __DATE__ " " __TIME__ "\r\n"
			"Compile flags: " __BUILDFLAGS__ "\r\n"
			"Compile options: " __OPTIONS__ "\r\n"
			"\n");

	if (imu_init() != SUCCESS) return 1;

	log_orientation();
}
