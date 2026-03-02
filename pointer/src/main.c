#include "main.h"

#include <stdio.h>
#include <stdbool.h>

#include <BOARD.h>

#include "IMU.h"
#include "distance_sensor.h"
#include "LED.h"
#include "input.h"

#define HISTORY_SIZE 16
#if (HISTORY_SIZE != 1) && (HISTORY_SIZE & (HISTORY_SIZE - 1))
#error "HISTORY_SIZE must be power of two"
#endif

__attribute__((noreturn))
void main_loop() {
	uint16_t loops_until_next_button_press_allowed = 0;

	int_fast16_t idx = 0;
	unsigned int dist_history[HISTORY_SIZE] = {};

	bool done_collecting = false;

	// ReSharper disable once CppDFAEndlessLoop
	while (1) {
		LED_Set(0);
		if (BTN0) imu_reset_offsets();

		if (loops_until_next_button_press_allowed > 0) loops_until_next_button_press_allowed--;

		const double heading = imu_heading(), pitch = imu_pitch(), roll = imu_roll();


		dist_history[idx] = distance_sensor_mm();
		idx = (idx + 1) & (HISTORY_SIZE - 1);
		if (idx == 0) done_collecting = true;

		unsigned int dist_avg = 0;
		for (int i = 0; i < HISTORY_SIZE; i++) {
			dist_avg += dist_history[i];
		}
		if (done_collecting) {
			dist_avg /= HISTORY_SIZE;
		} else {
			dist_avg /= idx;
		}

#ifdef DEBUG
		LOG("\r(%+5f, %+5f, %+5f), %5d", heading, pitch, roll, dist_avg);
#else
		const int buttons = BUTTONS >> 1;
		// Check if exactly one bit of `buttons` is high:
		if (buttons && (buttons & (buttons - 1)) == 0 && (loops_until_next_button_press_allowed <= 0 || SW2)) {
			loops_until_next_button_press_allowed = 32;
			LED_Set(buttons);

			switch (buttons) {
				case 0b0001: {
					printf("=LT,%+5f,%+5f,%d\r\n", heading, pitch, dist_avg);
				} break;
				case 0b0010: {
					printf("=RT,%+5f,%+5f,%d\r\n", heading, pitch, dist_avg);
				} break;
				case 0b0100: {
					printf("=RB,%+5f,%+5f,%d\r\n", heading, pitch, dist_avg);
				} break;
				case 0b1000: {
					printf("=LB,%+5f,%+5f,%d\r\n", heading, pitch, dist_avg);
				} break; default:;
			}
		} else if (SW1) printf("~%+5f,%+5f,%d\r\n", heading, pitch, dist_avg);
#endif

		HAL_Delay(SW2 ? 1000 : 30 /* ms */);
		LED_Set(0b10000000);
	}
}

int init() {
	if (BOARD_Init() != SUCCESS) {
		LOG("\r\nInit failure for board (you probably can't see this message)\r\n");
		return 1;
	}

	if (LED_Init() != SUCCESS) {
		LOG("\r\nInit failure for LEDs\r\n");
		return 2;
	}

	LOG("\r\n\n"
			"================ STM32 INIT ================\r\n"
			"Program file: " __FILE__ "\r\n"
			"Compile time: " __DATE__ " " __TIME__ "\r\n"
			"Compile flags: " __BUILDFLAGS__ "\r\n"
			"Compile options: " __OPTIONS__ "\r\n"
			"\n");

	if (distance_sensor_init() != SUCCESS) {
		LOG("\r\nInit failure for ping sensor\r\n");
		return 3;
	}

	input_init();

	LED_Set(0xFF);

	if (imu_init() != SUCCESS) {
		LOG("\r\nInit failure for IMU sensor\r\n");
		return 4;
	}

	return 0;
}

__attribute__((noreturn))
void main_() {
	const int status = init();

	if (status != 0) {
		while (true) {
			LED_Set(0);
			HAL_Delay(300);
			LED_Set(1 << status);
			HAL_Delay(700);
		}
	}

	main_loop();
}
