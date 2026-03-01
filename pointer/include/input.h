#ifndef POINTER_SWITCH_H
#define POINTER_SWITCH_H

#include "common.h"

// Buttons are inverted for some reason
/** Blue USER Button on the MB1136 board */
#define BTN0 (!READ_PIN(C, 13))
#define BTN1 (!READ_PIN(C, 4))
#define BTN2 (!READ_PIN(C, 5))
#define BTN3 (!READ_PIN(C, 12))
#define BTN4 (!READ_PIN(D, 2))

/** Note that this differs from the buttons macro in the original library */
#define BUTTONS (BTN4 << 4 | BTN3 << 3  | BTN2 << 2 | BTN1 << 1 | BTN0)

#define SW1 READ_PIN(A, 6)
#define SW2 READ_PIN(A, 7)

void input_init();

#endif //POINTER_SWITCH_H
