#ifndef POINTER_LED_H
#define POINTER_LED_H

#include "compile_flags.h"

// ReSharper disable once CppUnusedIncludeDirective; IntelliJ is tweaking
#include <stdint.h>

/**
 * LEDS in order:
 * C8, C9, C10, C11, B0, B1, B2, B3
 */
uint8_t LED_Init();

uint8_t LED_Get();
uint8_t LED_Set(uint8_t);
uint8_t LED_And(uint8_t);
uint8_t LED_Or(uint8_t);
// uint8_t LED_Xor(uint8_t);


#endif //POINTER_LED_H
