#ifndef POINTER_COMMON_H
#define POINTER_COMMON_H

#include <stm32f411xe.h>

#define PIN(PORT, PIN) ((GPIO_Pin){GPIO##PORT, 1 << PIN})

typedef const struct {
	GPIO_TypeDef* port;
	const uint16_t pin;
} GPIO_Pin;

// void init_pin(GPIO_Pin pin, )

#endif //POINTER_COMMON_H
