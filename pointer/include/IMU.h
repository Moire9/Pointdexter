#ifndef POINTER_IMU_H
#define POINTER_IMU_H

#include "compile_flags.h"

#define BNO055_ADDRESS_A (0x28)
/** BNO055 Address B: when ADR (COM3) pin is tied to +3.3V. **/
#define BNO055_ADDRESS_B (0x29)
#define BNO055_ID (0xA0)

#ifdef DEGREE_MODE
	#define BNO055_UNITS_CONFIG ((uint8_t) 10010000)

	#define UNITS_PER_HALF 180 // required to make clang-tidy less stupid
	// #define UNITS_PER_TURN 360
	#define BITS_PER_UNIT 16
#else // RADIAN MODE
	#define BNO055_UNITS_CONFIG ((uint8_t) 10010110)

	#define UNITS_PER_HALF 3.14159265358979323846
	// #define UNITS_PER_TURN (2 * 3.14159265358979323846)
	#define BITS_PER_UNIT 900
#endif

#define UNITS_PER_TURN (2 * UNITS_PER_HALF)

// see ds 3.6.5.4 (table 3-29)
#define BITS_PER_TURN BITS_PER_UNIT * UNITS_PER_TURN

#define CONSTRAIN(ang) ((ang) < -UNITS_PER_HALF ? \
	(ang) + UNITS_PER_TURN : (ang) > UNITS_PER_HALF ? \
	(ang) - UNITS_PER_TURN : (ang))

#define CONSTRAIN_RAW(bits) ((bits) < -(BITS_PER_TURN / 2) ? \
	(bits) + BITS_PER_TURN : (bits) > (BITS_PER_TURN / 2) ? \
	(bits) - BITS_PER_TURN : (bits))

#define IMU_READ(addr) I2C_ReadRegister(BNO055_ADDRESS_A, addr)

#ifdef DEBUG
#define IMU_WRITE(addr, data) if (I2C_WriteReg(BNO055_ADDRESS_A, addr, data) != SUCCESS) { \
LOG("(writing " #addr " = " #data ")\r\n"); return ERROR; }
#else
#define IMU_WRITE(addr, data) if (I2C_WriteReg(BNO055_ADDRESS_A, addr, data) != SUCCESS) { return ERROR; }
#endif

int imu_init();
int imu_heading_raw();
/** The angle difference between the sensor's +Y axis and magnetic north. */
double imu_heading();

int imu_roll_raw();
double imu_roll();

int imu_pitch_raw();
double imu_pitch();

void imu_reset_offsets();

#endif // POINTER_IMU_H
