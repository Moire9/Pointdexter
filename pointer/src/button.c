#include "button.h"

#include <BOARD.h>

void button_init() {
	// Enable pins PC4, PC5, PC6, and PD2 as inputs for buttons 1, 2, 3, and 4,
	// respectively.
	GPIO_InitTypeDef GPIO_InitStruct = {
		.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6,
		.Mode = GPIO_MODE_INPUT,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0 // unused
	};
	/* Configure GPIO pins : PC4,5,6 */
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

	/*Configure GPIO pin : PD2 */
	GPIO_InitStruct.Pin = GPIO_PIN_2;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
}
