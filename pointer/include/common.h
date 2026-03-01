#ifndef POINTER_COMMON_H
#define POINTER_COMMON_H

#include <stm32f411xe.h>

#define READ_PIN(PORT, PIN) (HAL_GPIO_ReadPin(GPIO##PORT, 1 << (PIN)) == GPIO_PIN_SET)
#define WRITE_PIN(PORT, PIN, VALUE) HAL_GPIO_WritePin(GPIO##PORT, 1 << (PIN), (VALUE) ? GPIO_PIN_SET : GPIO_PIN_RESET)

#define PIN(PORT, PIN) ((GPIO_Pin){GPIO##PORT, 1 << PIN})

typedef const struct {
	GPIO_TypeDef* port;
	const uint16_t pin;
} GPIO_Pin;

// void init_pin(GPIO_Pin pin, )

#endif //POINTER_COMMON_H
