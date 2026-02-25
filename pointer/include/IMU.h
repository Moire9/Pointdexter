#ifndef POINTER_IMU_H
#define POINTER_IMU_H

#define BNO055_ADDRESS_A (0x28)
/** BNO055 Address B: when ADR (COM3) pin is tied to +3.3V. **/
#define BNO055_ADDRESS_B (0x29)

#define BNO055_UNITS_CONFIG ((uint8_t) 10010110)

#define BNO055_ID (0xA0)

int imu_init();

#endif // POINTER_IMU_H
