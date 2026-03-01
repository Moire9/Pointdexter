#include "LED.h"

#include <BOARD.h>
#include <stdbool.h>

#include "common.h"

#ifdef DEBUG_LEDS
uint8_t LED_Init() {
	GPIO_InitTypeDef GPIO_InitStruct = {
		.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11,
		.Mode = GPIO_MODE_OUTPUT_PP,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0 // unused
	};
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	LED_Set(0);

	return SUCCESS;
}

uint8_t LED_Get() {
	return
		READ_PIN(C, 8) << 0 |
		READ_PIN(C, 9) << 1 |
		READ_PIN(C, 10)<< 2 |
		READ_PIN(C, 11)<< 3 |
		READ_PIN(B, 0) << 4 |
		READ_PIN(B, 1) << 5 |
		READ_PIN(B, 2) << 6 |
		READ_PIN(B, 3) << 7 ;
}

uint8_t LED_Set(const uint8_t value) {
	WRITE_PIN(C, 8, value & 1 << 0);
	WRITE_PIN(C, 9, value & 1 << 1);
	WRITE_PIN(C, 10,value & 1 << 2);
	WRITE_PIN(C, 11,value & 1 << 3);
	WRITE_PIN(B, 0, value & 1 << 4);
	WRITE_PIN(B, 1, value & 1 << 5);
	WRITE_PIN(B, 2, value & 1 << 6);
	WRITE_PIN(B, 3, value & 1 << 7);

	return value;
}

uint8_t LED_And(uint8_t value) {
	if (!(value & 1 << 0) && READ_PIN(C, 8)) {
		value&= ~(1 << 0);  WRITE_PIN(C, 8, false);
	}
	if (!(value & 1 << 1) && READ_PIN(C, 9)) {
		value&= ~(1 << 1);  WRITE_PIN(C, 9, false);
	}
	if (!(value & 1 << 2) && READ_PIN(C, 10)) {
		value&= ~(1 << 2);  WRITE_PIN(C, 10,false);
	}
	if (!(value & 1 << 3) && READ_PIN(C, 11)) {
		value&= ~(1 << 3);  WRITE_PIN(C, 11,false);
	}
	if (!(value & 1 << 4) && READ_PIN(B, 0)) {
		value&= ~(1 << 4);  WRITE_PIN(B, 0, false);
	}
	if (!(value & 1 << 5) && READ_PIN(B, 1)) {
		value&= ~(1 << 5);  WRITE_PIN(B, 1, false);
	}
	if (!(value & 1 << 6) && READ_PIN(B, 2)) {
		value&= ~(1 << 6);  WRITE_PIN(B, 2, false);
	}
	if (!(value & 1 << 7) && READ_PIN(B, 3)) {
		value&= ~(1 << 7);  WRITE_PIN(B, 3, false);
	}
	return value;
}

uint8_t LED_Or(uint8_t value) {
	if (value & 1 << 0 && !READ_PIN(C, 8)) {
		value|= 1 << 0;  WRITE_PIN(C, 8, true);
	}
	if (value & 1 << 1 && !READ_PIN(C, 9)) {
		value|= 1 << 1;  WRITE_PIN(C, 9, true);
	}
	if (value & 1 << 2 && !READ_PIN(C, 10)) {
		value|= 1 << 2;  WRITE_PIN(C, 10,true);
	}
	if (value & 1 << 3 && !READ_PIN(C, 11)) {
		value|= 1 << 3;  WRITE_PIN(C, 11,true);
	}
	if (value & 1 << 4 && !READ_PIN(B, 0)) {
		value|= 1 << 4;  WRITE_PIN(B, 0, true);
	}
	if (value & 1 << 5 && !READ_PIN(B, 3)) {
		value|= 1 << 5;  WRITE_PIN(B, 3, true);
	}
	if (value & 1 << 6 && !READ_PIN(B, 1)) {
		value|= 1 << 6;  WRITE_PIN(B, 1, true);
	}
	if (value & 1 << 7 && !READ_PIN(B, 2)) {
		value|= 1 << 7;  WRITE_PIN(B, 2, true);
	}
	return value;
}

uint8_t LED_Xor(uint8_t value) {
	if (value & 1 << 0) {
		value^= 1 << 0; HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_8);
	}
	if (value & 1 << 1) {
		value^= 1 << 1; HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_9);
	}
	if (value & 1 << 2) {
		value^= 1 << 2; HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_10);
	}
	if (value & 1 << 3) {
		value^= 1 << 3; HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_11);
	}
	if (value & 1 << 4) {
		value^= 1 << 4; HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
	}
	if (value & 1 << 5) {
		value^= 1 << 5; HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_3);
	}
	if (value & 1 << 6) {
		value^= 1 << 6; HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
	}
	if (value & 1 << 7) {
		value^= 1 << 7; HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_2);
	}

	return value;
}
#else
uint8_t LED_Init() { return SUCCESS; }
uint8_t LED_Get() { return 0; }
uint8_t LED_Set(const uint8_t _) { return 0; }
uint8_t LED_And(const uint8_t _) { return 0; }
uint8_t LED_Or(const uint8_t _) { return 0; }
#endif
