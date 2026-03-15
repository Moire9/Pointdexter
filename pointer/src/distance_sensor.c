#include "distance_sensor.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "BOARD.h"
#include "common.h"
#include "Timers.h"
#include "stm32f4xx_hal.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal_tim.h"
#include "QEI.h"

// From Timers.c
extern uint8_t MX_TIM3_Init();
extern uint8_t MX_TIM5_Init();


char distance_sensor_init() {
	BOARD_Init(); // for good measure

	// ====== IO INIT ======

	// Initialize PB8 (shield PWM_5), used for sending the Trig signal
	GPIO_InitTypeDef PB8_init = {
		.Pin = GPIO_PIN_8,
		.Mode = GPIO_MODE_OUTPUT_PP,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0 // ignored
	};
	HAL_GPIO_Init(GPIOB, &PB8_init);

	// Initialize PB5 (shield ENC_B), used for receiving the Echo signal
	GPIO_InitTypeDef PB5_init = {
		.Pin = GPIO_PIN_5,
		.Mode = GPIO_MODE_IT_RISING_FALLING,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0
	};
	HAL_GPIO_Init(GPIOB, &PB5_init);
	// Enable interrupt requests when this pin's value changes
	HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

	// ===== TIMER INIT =====

	// We don't use timers 1, 2, or 4, so we don't initialize them.
	// The ToF measurement uses timer 5 internally (see Timers_GetMicroSeconds())
	// Also, timer 4 breaks the other timers for some reason (which is why we can't call Timers_init())
    if (MX_TIM3_Init() != SUCCESS) return ERROR;
    if (MX_TIM5_Init() != SUCCESS) return ERROR;

	if (Timers_ConfigTimer(&htim3, 83, 10) != SUCCESS) return ERROR;

	if (Timers_Start(&htim3) != SUCCESS) return ERROR;
	if (Timers_Start(&htim5) != SUCCESS) return ERROR;

	return SUCCESS;
}

/**
 * Set trigger high. Set 10us timer, after which set trigger low and move to waiting state. Set 60ms timer, after which
 * repeat.
 * While waiting, we will receive a high signal on ENC_B. When ENC_B goes high, we start a timer (or note the value of
 * a clk, etc) and then wait for it to go low. Calculate the width of the pulse. That is time of flight.
 */
static volatile bool waiting_for_bounce = false;

static volatile uint32_t pulse_high_time = 0;
static volatile uint32_t time_of_flight = 0; // maximum value is 60k

/**
 * Called when PB5 (ENC_B) changes state
 */
void EXTI9_5_IRQHandler(void) {
	if(__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_5) != RESET) {
		__HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_5); // clear interrupt flag

		if (waiting_for_bounce) {
			// Start (or stop) counting
			if (READ_PIN(B, 5)) {
				pulse_high_time = Timers_GetMicroSeconds();
			} else {
				// Measure distance between now and when it was high
				const uint32_t pulse_low_time = Timers_GetMicroSeconds();
				if (pulse_high_time == 0) return; // discard nonsense
				time_of_flight = pulse_low_time - pulse_high_time;
			}
		}
	}
	/* ===== Encoder B channel (PA6) ===== */
	if(__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_6) != RESET) {
		__HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_6);

		QEI_State();   // call your encoder state machine
	}
}

/**
 * Called every period of TIM3. So alternating 10us and 60ms.
 */
void TIM3_IRQHandler(void) {
	if (__HAL_TIM_GET_IT_SOURCE(&htim3, TIM_IT_UPDATE) != RESET) {
		Timers_Stop(&htim3);

		if (waiting_for_bounce) { // We are currently waiting, but it's been 60ms so it's time to send a new signal
			waiting_for_bounce = false;

			// Call this function again in 10us, which will trigger the other case of this if
			Timers_ConfigTimer(&htim3, 83, 10);

			WRITE_PIN(B, 8, true);
		} else { // 10us is over, time to go low and wait for bounce
			WRITE_PIN(B, 8, false);

			waiting_for_bounce = true;
			pulse_high_time = 0;
			// Call this function again in 60ms, which will trigger the other case of this if
			Timers_ConfigTimer(&htim3, 83, 60000);
		}

		__HAL_TIM_CLEAR_IT(&htim3, TIM_IT_UPDATE); // clear interrupt flag at the end so we don't call this too fast
		Timers_Start(&htim3);
	}
}


/**
 * @return distance in mm
 */
unsigned int distance_sensor_mm() {
	return (unsigned int)(time_of_flight * 0.1806 - 6.1135);
}

/**
 * @return time of flight in uSec
 */
unsigned int distance_sensor_us() { return time_of_flight; }
