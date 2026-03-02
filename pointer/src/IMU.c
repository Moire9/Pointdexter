#include "IMU.h"

#include <stdio.h>
#include <I2c.h>
#include <stdbool.h>
#include <BOARD.h>

#include "BNO055_fields.h"
#include "common.h"
#include "LED.h"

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

	WRITE_PIN(C, 6, false);
	HAL_Delay(10); // wait 10ms, in theory we only need to wait 20ns
	WRITE_PIN(C, 6, true);

	if (I2C_Init() != SUCCESS) {
		LOG("\r\nFAILED! Generic I2C initialization error\r\n");
		return ERROR;
	}

	// Delaying to ensure that successive programs do not glitch the sensor.
	HAL_Delay(1000);

	LED_Set(0b10101010);

	/** Resets the device (ds 3.2) */
	IMU_WRITE(BNO055_SYS_TRIGGER_ADDR, 0b00100000);
	HAL_Delay(1000);

	LED_Set(0b01010101);

	// ================================ START IN PAGE 0 ================================

	// Read chip ID to verify sensor connection.
	const uint8_t chip_id = IMU_READ(BNO055_CHIP_ID_ADDR);
	if (chip_id != BNO055_ID) {
		LOG("FAILED! Incorrect chip ID 0x%02X, do you have the right sensor?\r\n", chip_id);
		return ERROR;
	}

	// Trigger self-test
	IMU_WRITE(BNO055_SYS_TRIGGER_ADDR, 0b00000001);

	const uint8_t bootloader_version = IMU_READ(BNO055_BL_REV_ID_ADDR);
	const uint16_t sw_version = IMU_READ(BNO055_SW_REV_ID_MSB_ADDR) << 8 | IMU_READ(BNO055_SW_REV_ID_LSB_ADDR);

	// ================================ SET TO PAGE 1 ================================
	IMU_WRITE(BNO055_PAGE_ID_ADDR, 1);
	HAL_Delay(20);

	LOG("Detected BNO055 (bootloader version = 0x%02X, software version = 0x%04X,\r\n"
		"id = 0x%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X)\r\n",
		bootloader_version, sw_version, /* unique ID: */ IMU_READ(0x5F), IMU_READ(0x5E), IMU_READ(0x5D), IMU_READ(0x5C),
		IMU_READ(0x5B), IMU_READ(0x5A), IMU_READ(0x59), IMU_READ(0x58), IMU_READ(0x57), IMU_READ(0x56), IMU_READ(0x55),
		IMU_READ(0x54), IMU_READ(0x53), IMU_READ(0x52), IMU_READ(0x51), IMU_READ(0x50)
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
	IMU_WRITE(BNO055_PAGE_ID_ADDR, 0);
	HAL_Delay(20);

	// Set power mode
	IMU_WRITE(BNO055_PWR_MODE_ADDR, POWER_MODE_NORMAL);

	// Set units
	IMU_WRITE(BNO055_UNIT_SEL_ADDR, BNO055_UNITS_CONFIG);

	LED_Set(0);

	while (true) {
		const uint8_t post_status = IMU_READ(BNO055_SELFTEST_RESULT_ADDR) & 0b00001111;
		LED_Or(post_status);

		LOG("Waiting for self-test... [%d%d%d%d]\r",
			post_status & 0b00001000 >> 3, post_status & 0b00000100 >> 2,
			post_status & 0b00000010 >> 1, post_status & 0b00000001);

		if (post_status == 0xF) break;
	}
	LOG("\r\n");

	LED_Set(0xFF);

	// Set operation mode to NDOF
	IMU_WRITE(BNO055_OPR_MODE_ADDR, OPERATION_MODE_NDOF);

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

static double off_h = 0, off_r = 0, off_p = 0;

void imu_reset_offsets() {
	const double // outline variables to prevent duplicate function calls
		delta_h = off_h - imu_heading(),
		delta_r = off_r - imu_roll(),
		delta_p = off_p - imu_pitch();

	off_h = CONSTRAIN(delta_h);
	off_r = CONSTRAIN(delta_r);
	off_p = CONSTRAIN(delta_p);
}

int imu_heading_raw() { return I2C_ReadInt(BNO055_ADDRESS_A, BNO055_EULER_H_LSB_ADDR, 0); }
int imu_roll_raw()    { return I2C_ReadInt(BNO055_ADDRESS_A, BNO055_EULER_R_LSB_ADDR, 0); }
int imu_pitch_raw()   { return I2C_ReadInt(BNO055_ADDRESS_A, BNO055_EULER_P_LSB_ADDR, 0); }

double imu_heading() {
	const double scaled = off_h + imu_heading_raw() / (double) BITS_PER_UNIT;
	return CONSTRAIN(scaled);
}

double imu_roll() {
	const double scaled = off_r + imu_roll_raw() / (double) BITS_PER_UNIT;
	return CONSTRAIN(scaled);
}

double imu_pitch() {
	const double scaled = off_p + imu_pitch_raw() / (double) BITS_PER_UNIT;
	return CONSTRAIN(scaled);
}
