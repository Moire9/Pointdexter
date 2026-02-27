#include "LED.h"

#include <BOARD.h>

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
		(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_SET) << 0 |
		(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_9) == GPIO_PIN_SET) << 1 |
		(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_10)== GPIO_PIN_SET) << 2 |
		(HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_11)== GPIO_PIN_SET) << 3 |
		(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET) << 4 |
		(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_SET) << 5 |
		(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_SET) << 6 |
		(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_3) == GPIO_PIN_SET) << 7 ;
}

__attribute__((always_inline)) inline
GPIO_PinState S(const uint8_t bit) {
	return bit ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

uint8_t LED_Set(const uint8_t value) {
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, S(value & 1 << 0));
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, S(value & 1 << 1));
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10,S(value & 1 << 2));
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11,S(value & 1 << 3));
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, S(value & 1 << 4));
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, S(value & 1 << 5));
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, S(value & 1 << 6));
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, S(value & 1 << 7));

	return value;
}

uint8_t LED_And(uint8_t value) {
	if (!(value & 1 << 0) && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_SET) {
		value&= ~(1 << 0);  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
	}
	if (!(value & 1 << 1) && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_9) == GPIO_PIN_SET) {
		value&= ~(1 << 1);  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);
	}
	if (!(value & 1 << 2) && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_10)== GPIO_PIN_SET) {
		value&= ~(1 << 2);  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10,GPIO_PIN_RESET);
	}
	if (!(value & 1 << 3) && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_11)== GPIO_PIN_SET) {
		value&= ~(1 << 3);  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11,GPIO_PIN_RESET);
	}
	if (!(value & 1 << 4) && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_SET) {
		value&= ~(1 << 4);  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
	}
	if (!(value & 1 << 5) && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_SET) {
		value&= ~(1 << 5);  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
	}
	if (!(value & 1 << 6) && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_SET) {
		value&= ~(1 << 6);  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_RESET);
	}
	if (!(value & 1 << 7) && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_3) == GPIO_PIN_SET) {
		value&= ~(1 << 7);  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_RESET);
	}
	return value;
}

uint8_t LED_Or(uint8_t value) {
	if (value & 1 << 0 && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8) == GPIO_PIN_RESET) {
		value|= 1 << 0;  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET);
	}
	if (value & 1 << 1 && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_9) == GPIO_PIN_RESET) {
		value|= 1 << 1;  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);
	}
	if (value & 1 << 2 && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_10)== GPIO_PIN_RESET) {
		value|= 1 << 2;  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_10,GPIO_PIN_SET);
	}
	if (value & 1 << 3 && HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_11)== GPIO_PIN_RESET) {
		value|= 1 << 3;  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11,GPIO_PIN_SET);
	}
	if (value & 1 << 4 && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET) {
		value|= 1 << 4;  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
	}
	if (value & 1 << 5 && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_3) == GPIO_PIN_RESET) {
		value|= 1 << 5;  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3, GPIO_PIN_SET);
	}
	if (value & 1 << 6 && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET) {
		value|= 1 << 6;  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
	}
	if (value & 1 << 7 && HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2) == GPIO_PIN_RESET) {
		value|= 1 << 7;  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_2, GPIO_PIN_SET);
	}
	return value;
}

uint8_t LED_Xor(const uint8_t value) {
	return 0; // TODO
}
#else
uint8_t LED_Init() { return SUCCESS; }
uint8_t LED_Get() { return 0; }
uint8_t LED_Set(const uint8_t _) { return 0; }
uint8_t LED_And(const uint8_t _) { return 0; }
uint8_t LED_Or(const uint8_t _) { return 0; }
#endif
