#ifndef POINTER_BUTTON_H
#define POINTER_BUTTON_H

#include "common.h"

// Buttons are inverted for some reason
#define BTN1 !READ_PIN(C, 4)
#define BTN2 !READ_PIN(C, 5)
#define BTN3 !READ_PIN(C, 6)
#define BTN4 !READ_PIN(D, 4)
#define BUTTONS (BTN1 | BTN2 >> 1 | BTN3 >> 2 | BTN4 >> 3)

void button_init();

#endif //POINTER_BUTTON_H
