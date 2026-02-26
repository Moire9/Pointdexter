#ifndef POINTER_IMU_H
#define POINTER_IMU_H

#include "compile_flags.h"

#define BNO055_ADDRESS_A (0x28)
/** BNO055 Address B: when ADR (COM3) pin is tied to +3.3V. **/
#define BNO055_ADDRESS_B (0x29)

#ifdef DEGREE_MODE
#define BNO055_UNITS_CONFIG ((uint8_t) 10010000)
#else
#define BNO055_UNITS_CONFIG ((uint8_t) 10010110)
#endif

#define BNO055_ID (0xA0)


int imu_init();
int imu_heading_raw();
/** The angle difference between the sensor's +Y axis and magnetic north. */
double imu_heading();
int imu_roll_raw();
double imu_roll();
int imu_pitch_raw();

double imu_pitch();

#endif // POINTER_IMU_H
