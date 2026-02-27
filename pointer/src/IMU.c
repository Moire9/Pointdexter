#include "IMU.h"

#include <stdio.h>
#include <I2c.h>
#include <stdbool.h>
#include <BOARD.h>

#include "BNO055_fields.h"
#include "LED.h"

#define READ(addr) I2C_ReadRegister(BNO055_ADDRESS_A, addr)

// #ifdef DEBUG
#define WRITE(addr, data) if (I2C_WriteReg(BNO055_ADDRESS_A, addr, data) != SUCCESS) { \
	LOG("(writing " #addr " = " #data ")\r\n"); return ERROR; }
// #else
// #define WRITE(addr, data) if (I2C_WriteReg(BNO055_ADDRESS_A, addr, data) != SUCCESS) { return ERROR; }
// #endif


/**
 * Initializes an Inertial Measurement Unit (IMU) using the BNO055 sensor over I2C.
 * This function handles all necessary hardware and sensor configuration, including
 * electrical reset, self-test, calibration, and setting operational modes. It
 * configures the IMU for NDOF (Nine Degrees of Freedom) fusion mode and ensures
 * all required settings are correctly applied before making the IMU operational.
 *
 * @return SUCCESS if the initialization is successful; ERROR if an error occurred
 * during I2C communication, incorrect chip ID, failed self-test, or any other
 * initialization failure.
 */
int imu_init() {
	LOG("Initializing IMU...\r\n");

	/** Send electrical reset signal to BNO055 to prevent I2C TX errors */
	GPIO_InitTypeDef PC6_init = {
		.Pin = GPIO_PIN_6,
		.Mode = GPIO_MODE_OUTPUT_PP,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0 // unused
	};
	HAL_GPIO_Init(GPIOC, &PC6_init);

	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
	HAL_Delay(10); // wait 10ms, in theory we only need to wait 20ns
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);

	if (I2C_Init() != SUCCESS) {
		LOG("\r\nFAILED! Generic I2C initialization error\r\n");
		return ERROR;
	}

	// Delaying to ensure that successive programs do not glitch the sensor.
	HAL_Delay(1000);

	LED_Set(0b10101010);

	/** Resets the device (ds 3.2) */
	WRITE(BNO055_SYS_TRIGGER_ADDR, 0b00100000);
	HAL_Delay(1000);

	LED_Set(0b01010101);

	// ================================ START IN PAGE 0 ================================

	// Read chip ID to verify sensor connection.
	const uint8_t chip_id = READ(BNO055_CHIP_ID_ADDR);
	if (chip_id != BNO055_ID) {
		LOG("FAILED! Incorrect chip ID 0x%02X, do you have the right sensor?\r\n", chip_id);
		return ERROR;
	}

	// Trigger self-test
	WRITE(BNO055_SYS_TRIGGER_ADDR, 0b00000001);

	const uint8_t bootloader_version = READ(BNO055_BL_REV_ID_ADDR);
	const uint16_t sw_version = READ(BNO055_SW_REV_ID_MSB_ADDR) << 8 | READ(BNO055_SW_REV_ID_LSB_ADDR);

	// ================================ SET TO PAGE 1 ================================
	WRITE(BNO055_PAGE_ID_ADDR, 1);
	HAL_Delay(20);

	LOG("Detected BNO055 (bootloader version = 0x%02X, software version = 0x%04X,\r\n"
		"id = 0x%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X)\r\n",
		bootloader_version, sw_version, // unique ID:
		READ(0x5F), READ(0x5E), READ(0x5D), READ(0x5C), READ(0x5B), READ(0x5A), READ(0x59), READ(0x58),
		READ(0x57), READ(0x56), READ(0x55), READ(0x54), READ(0x53), READ(0x52), READ(0x51), READ(0x50)
	);


	/**
	 * In order to program the chip, we have to enter config mode (which is automatic
	 * after reset) and write to the config registers (see ds 4). In all other modes,
	 * the chip registers are locked (except for the mode switch reg OPR_MODE and the
	 * interrupt registers INT, INT_MSK).
	 *
	 * There are a lot of settings for us to play around with. The most important ones:
	 * - Operational mode		default: CONFIG MODE
	 * - Global power mode		default: NORMAL
	 * - Accelerometer
	 *     - Power mode			default: NORMAL
	 *     - Range*				default: +-4g
	 *     - Bandwidth			default: 62.5 Hz
	 *     - Resolution			default: 14 bits
	 * - Gyroscope
	 *     - Power mode			default: NORMAL
	 *     - Range				default: 2000 deg/s
	 *     - Bandwidth			default: 32 Hz
	 *     - Resolution			default: 16 bits
	 * - Magnetometer
	 *     - Power mode			default: FORCED
	 *     - ODR				default: 20 Hz
	 *     - XY repetition		default: 15
	 *     - Z repetition		default: 16
	 *     - Resolution
	 *         - X				default: 13 bits
	 *         - Y				default: 13 bits
	 *         - Z				default: 15 bits
	 *
	 * Asterisk means configurable in fusion modes.
	 *
	 * We start in page 0, so we should configure everything in it first.
	 *
	 * We need to select the output unit mode (ds 3.6.1). We choose:
	 * Acceleration            [0]: m/s^2
	 * Angular rate            [1]: ANG/sec
	 * Euler angles            [2]: ANG
	 * Temperature             [4]: Fahrenheit
	 * Fusion angle convention [7]: Android (ds table 3-13)
	 * (name [bit]: value)
	 *
	 * Whether ANG is degrees or radians depends on compile flags.
	 *
	 * For this we set reg UNIT_SEL = 1xx1 xAA0
	 * Where A = 0 for degrees, 1 for readians
	 *
	 * We choose operating mode NDOF, which outputs data at 100Hz (ds table 3-14).
	 * Fusion modes: see ds page 35
	 *
	 * Interrupts: not used (ds 3.7)
	 */

	// // Config gyro for 250 dps.
	// WRITE(BNO055_GYR_CONFIG_0, GYRO_CONFIG_PARAMS_0);

	// // Config accelerometer to +/- 2g.
	// WRITE(BNO055_ACC_CONFIG, ACC_CONFIG_PARAMS);

	// ================================ SET TO PAGE 0 ================================
	WRITE(BNO055_PAGE_ID_ADDR, 0);
	HAL_Delay(20);

	// Set power mode
	WRITE(BNO055_PWR_MODE_ADDR, POWER_MODE_NORMAL);

	// Set units
	WRITE(BNO055_UNIT_SEL_ADDR, BNO055_UNITS_CONFIG);

	LED_Set(0);

	while (true) {
		const uint8_t post_status = READ(BNO055_SELFTEST_RESULT_ADDR) & 0b00001111;
		LED_Or(post_status);

		LOG("Waiting for self-test... [%d%d%d%d]\r",
			post_status & 0b00001000 >> 3, post_status & 0b00000100 >> 2,
			post_status & 0b00000010 >> 1, post_status & 0b00000001);

		if (post_status == 0xF) break;
	}
	LOG("\r\n");

	LED_Set(0xFF);

	// Set operation mode to NDOF
	WRITE(BNO055_OPR_MODE_ADDR, OPERATION_MODE_NDOF);

	HAL_Delay(30);

	LED_Set(0);

#ifndef SKIP_CALIB
	while (true) { // see ds 3.10
		const uint8_t status = I2C_ReadRegister(BNO055_ADDRESS_A, BNO055_CALIB_STAT_ADDR);
		LED_Or(status);

#ifdef FAST_CALIB
		LOG("Waiting for calibration... [%d%d]\r",
			(status & 0b10000000) >> 7, (status & 0b01000000) >> 6
		);

		if ((status & 0b11000000) == 0b11000000) break;
#else
		LOG("Waiting for calibration... [%d%d%d%d%d%d%d%d]\r",
			(status & 0b10000000) >> 7, (status & 0b01000000) >> 6, (status & 0b00100000) >> 5, (status & 0b00010000) >> 4,
			(status & 0b00001000) >> 3, (status & 0b00000100) >> 2, (status & 0b00000010) >> 1, (status & 0b00000001)
		);

		if (status == 0xFF) break;
#endif
	}
#endif

	LOG("\n\nInitialization complete!\r\n");

	LED_Set(0);

	return SUCCESS;
}

int imu_heading_raw() {
	return I2C_ReadInt(BNO055_ADDRESS_A, BNO055_EULER_H_LSB_ADDR, 0);
}

int imu_roll_raw() {
	return I2C_ReadInt(BNO055_ADDRESS_A, BNO055_EULER_R_LSB_ADDR, 0);
}

int imu_pitch_raw() {
	return I2C_ReadInt(BNO055_ADDRESS_A, BNO055_EULER_P_LSB_ADDR, 0);
}

#ifdef DEGREE_MODE
double imu_heading() { return imu_heading_raw() / 16.; }
double imu_roll() { return imu_roll_raw() / 16.; }
double imu_pitch() { return imu_pitch_raw() / 16.; }
#else
double imu_heading() { return imu_heading_raw() / 900.; }
double imu_roll() { return imu_roll_raw() / 900.; }
double imu_pitch() { return imu_pitch_raw() / 900.; }
#endif


#undef WRITE
#undef READ
