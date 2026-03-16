# STM32 Pointer Application
Currently uses BNO0555 in default address A mode (0x28). Assumes that RESET pin
is connected to pin C6.

To configure, edit `platformio.ini` `[config]` section. 

### Config options: 
- DEBUG: prints out a lot of status information to the console. Can't use plotter if doing this
- DEGREES: uses degrees instead of radians. Also breaks plotter
- DO_FAST_CALIB: skips per-sensor calibration check
- DO_NO_CALIB: skips all calibration
- DEBUG_LEDS: shows debugging information on the LEDs. Highly recommmended

### Calibration
See ds 3.10. The hardest sensor to calibrate is the accelerometer. "Place the
device in 6 different stable positions for a period of few seconds to allow the
accelerometer to calibrate. Make sure that there is slow movement between 2
stable positions. The 6 stable positions could be in any direction, but make
sure that the device is lying at least onceperpendicular to the x, y and z
axis." Have patience!! 

Note that the term "calibration" is a bit broad. There are a few things that
could be called calibration:
- IMU internal calibration: the calibration routines performed by the onboard microprocessor when booting
- Reorientation: determining a new 0-point to make future measurements relative to
- Screen calibration: pointing the IMU & distance sensor at edges of a screen to determine their locations in space 

The IO shield buttons trigger, in numerical order, LT, RT, RB, LB calibration.
The blue user button reorients the zero-point.

### Notes when writing code:
There is a header `compile_flags.h` that defines macros based on compiler
directives. It should be the very first `#include` of every header file that
contains anything substantial.

#### Datasheet: https://cdn-shop.adafruit.com/datasheets/BST_BNO055_DS000_12.pdf
