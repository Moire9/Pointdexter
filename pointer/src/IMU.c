#include "IMU.h"

#include <stdio.h>
#include <I2c.h>
#include <stdbool.h>
#include <BOARD.h>

/**
 * Register address copied from Adafruit Github
 * https://github.com/adafruit/Adafruit_BNO055/blob/master/Adafruit_BNO055.h
 */
static enum {
	/* PAGE0 REGISTER DEFINITION START*/
	BNO055_CHIP_ID_ADDR = 0x00,
	BNO055_ACCEL_REV_ID_ADDR = 0x01,
	BNO055_MAG_REV_ID_ADDR = 0x02,
	BNO055_GYRO_REV_ID_ADDR = 0x03,
	BNO055_SW_REV_ID_LSB_ADDR = 0x04,
	BNO055_SW_REV_ID_MSB_ADDR = 0x05,
	BNO055_BL_REV_ID_ADDR = 0X06,

	/* Page id register definition */
	BNO055_PAGE_ID_ADDR = 0X07,

	/* Accel data register */
	BNO055_ACCEL_DATA_X_LSB_ADDR = 0X08,
	BNO055_ACCEL_DATA_X_MSB_ADDR = 0X09,
	BNO055_ACCEL_DATA_Y_LSB_ADDR = 0X0A,
	BNO055_ACCEL_DATA_Y_MSB_ADDR = 0X0B,
	BNO055_ACCEL_DATA_Z_LSB_ADDR = 0X0C,
	BNO055_ACCEL_DATA_Z_MSB_ADDR = 0X0D,

	/* Mag data register */
	BNO055_MAG_DATA_X_LSB_ADDR = 0X0E,
	BNO055_MAG_DATA_X_MSB_ADDR = 0X0F,
	BNO055_MAG_DATA_Y_LSB_ADDR = 0X10,
	BNO055_MAG_DATA_Y_MSB_ADDR = 0X11,
	BNO055_MAG_DATA_Z_LSB_ADDR = 0X12,
	BNO055_MAG_DATA_Z_MSB_ADDR = 0X13,

	/* Gyro data registers */
	BNO055_GYRO_DATA_X_LSB_ADDR = 0X14,
	BNO055_GYRO_DATA_X_MSB_ADDR = 0X15,
	BNO055_GYRO_DATA_Y_LSB_ADDR = 0X16,
	BNO055_GYRO_DATA_Y_MSB_ADDR = 0X17,
	BNO055_GYRO_DATA_Z_LSB_ADDR = 0X18,
	BNO055_GYRO_DATA_Z_MSB_ADDR = 0X19,

	/* Euler data registers */
	BNO055_EULER_H_LSB_ADDR = 0X1A,
	BNO055_EULER_H_MSB_ADDR = 0X1B,
	BNO055_EULER_R_LSB_ADDR = 0X1C,
	BNO055_EULER_R_MSB_ADDR = 0X1D,
	BNO055_EULER_P_LSB_ADDR = 0X1E,
	BNO055_EULER_P_MSB_ADDR = 0X1F,

	/* Quaternion data registers */
	BNO055_QUATERNION_DATA_W_LSB_ADDR = 0X20,
	BNO055_QUATERNION_DATA_W_MSB_ADDR = 0X21,
	BNO055_QUATERNION_DATA_X_LSB_ADDR = 0X22,
	BNO055_QUATERNION_DATA_X_MSB_ADDR = 0X23,
	BNO055_QUATERNION_DATA_Y_LSB_ADDR = 0X24,
	BNO055_QUATERNION_DATA_Y_MSB_ADDR = 0X25,
	BNO055_QUATERNION_DATA_Z_LSB_ADDR = 0X26,
	BNO055_QUATERNION_DATA_Z_MSB_ADDR = 0X27,

	/* Linear acceleration data registers */
	BNO055_LINEAR_ACCEL_DATA_X_LSB_ADDR = 0X28,
	BNO055_LINEAR_ACCEL_DATA_X_MSB_ADDR = 0X29,
	BNO055_LINEAR_ACCEL_DATA_Y_LSB_ADDR = 0X2A,
	BNO055_LINEAR_ACCEL_DATA_Y_MSB_ADDR = 0X2B,
	BNO055_LINEAR_ACCEL_DATA_Z_LSB_ADDR = 0X2C,
	BNO055_LINEAR_ACCEL_DATA_Z_MSB_ADDR = 0X2D,

	/* Gravity data registers */
	BNO055_GRAVITY_DATA_X_LSB_ADDR = 0X2E,
	BNO055_GRAVITY_DATA_X_MSB_ADDR = 0X2F,
	BNO055_GRAVITY_DATA_Y_LSB_ADDR = 0X30,
	BNO055_GRAVITY_DATA_Y_MSB_ADDR = 0X31,
	BNO055_GRAVITY_DATA_Z_LSB_ADDR = 0X32,
	BNO055_GRAVITY_DATA_Z_MSB_ADDR = 0X33,

	/* Temperature data register */
	BNO055_TEMP_ADDR = 0X34,

	/* Status registers */
	BNO055_CALIB_STAT_ADDR = 0X35,
	BNO055_SELFTEST_RESULT_ADDR = 0X36,
	BNO055_INTR_STAT_ADDR = 0X37,

	BNO055_SYS_CLK_STAT_ADDR = 0X38,
	BNO055_SYS_STAT_ADDR = 0X39,
	BNO055_SYS_ERR_ADDR = 0X3A,

	/* Unit selection register */
	BNO055_UNIT_SEL_ADDR = 0X3B,

	/* Mode registers */
	BNO055_OPR_MODE_ADDR = 0X3D,
	BNO055_PWR_MODE_ADDR = 0X3E,

	BNO055_SYS_TRIGGER_ADDR = 0X3F,
	BNO055_TEMP_SOURCE_ADDR = 0X40,

	/* Axis remap registers */
	BNO055_AXIS_MAP_CONFIG_ADDR = 0X41,
	BNO055_AXIS_MAP_SIGN_ADDR = 0X42,

	/* SIC registers */
	BNO055_SIC_MATRIX_0_LSB_ADDR = 0X43,
	BNO055_SIC_MATRIX_0_MSB_ADDR = 0X44,
	BNO055_SIC_MATRIX_1_LSB_ADDR = 0X45,
	BNO055_SIC_MATRIX_1_MSB_ADDR = 0X46,
	BNO055_SIC_MATRIX_2_LSB_ADDR = 0X47,
	BNO055_SIC_MATRIX_2_MSB_ADDR = 0X48,
	BNO055_SIC_MATRIX_3_LSB_ADDR = 0X49,
	BNO055_SIC_MATRIX_3_MSB_ADDR = 0X4A,
	BNO055_SIC_MATRIX_4_LSB_ADDR = 0X4B,
	BNO055_SIC_MATRIX_4_MSB_ADDR = 0X4C,
	BNO055_SIC_MATRIX_5_LSB_ADDR = 0X4D,
	BNO055_SIC_MATRIX_5_MSB_ADDR = 0X4E,
	BNO055_SIC_MATRIX_6_LSB_ADDR = 0X4F,
	BNO055_SIC_MATRIX_6_MSB_ADDR = 0X50,
	BNO055_SIC_MATRIX_7_LSB_ADDR = 0X51,
	BNO055_SIC_MATRIX_7_MSB_ADDR = 0X52,
	BNO055_SIC_MATRIX_8_LSB_ADDR = 0X53,
	BNO055_SIC_MATRIX_8_MSB_ADDR = 0X54,

	/* Accelerometer Offset registers */
	ACCEL_OFFSET_X_LSB_ADDR = 0X55,
	ACCEL_OFFSET_X_MSB_ADDR = 0X56,
	ACCEL_OFFSET_Y_LSB_ADDR = 0X57,
	ACCEL_OFFSET_Y_MSB_ADDR = 0X58,
	ACCEL_OFFSET_Z_LSB_ADDR = 0X59,
	ACCEL_OFFSET_Z_MSB_ADDR = 0X5A,

	/* Magnetometer Offset registers */
	MAG_OFFSET_X_LSB_ADDR = 0X5B,
	MAG_OFFSET_X_MSB_ADDR = 0X5C,
	MAG_OFFSET_Y_LSB_ADDR = 0X5D,
	MAG_OFFSET_Y_MSB_ADDR = 0X5E,
	MAG_OFFSET_Z_LSB_ADDR = 0X5F,
	MAG_OFFSET_Z_MSB_ADDR = 0X60,

	/* Gyroscope Offset register s*/
	GYRO_OFFSET_X_LSB_ADDR = 0X61,
	GYRO_OFFSET_X_MSB_ADDR = 0X62,
	GYRO_OFFSET_Y_LSB_ADDR = 0X63,
	GYRO_OFFSET_Y_MSB_ADDR = 0X64,
	GYRO_OFFSET_Z_LSB_ADDR = 0X65,
	GYRO_OFFSET_Z_MSB_ADDR = 0X66,

	/* Radius registers */
	ACCEL_RADIUS_LSB_ADDR = 0X67,
	ACCEL_RADIUS_MSB_ADDR = 0X68,
	MAG_RADIUS_LSB_ADDR = 0X69,
	MAG_RADIUS_MSB_ADDR = 0X6A
	// ReSharper disable once CppDeclaratorNeverUsed
} BNO055_P0_REGISTERS;

static enum {
	/* PAGE1 REGISTER DEFINITION START*/
	/*sensor configurations*/
	BNO055_ACC_CONFIG = 0x08,
	BNO055_MAG_CONFIG = 0x09,
	BNO055_GYR_CONFIG_0 = 0x0A,
	BNO055_GYR_CONFIG_1 = 0x0B,
	BNO055_ACC_SLEEP_CONFIG = 0x0C,
	BNO055_GYR_SLEEP_CONFIG = 0x0D,
	BNO055_INT_MSK = 0x0F,
	BNO055_INT_EN = 0x10,
	BNO055_ACC_AM_THRES = 0x11,
	BNO055_ACC_INT_SETTINGS = 0x12,
	BNO055_ACC_HG_DURATION = 0x13,
	BNO055_ACC_HG_THRES = 0x14,
	BNO055_ACC_NM_THRES = 0x15,
	BNO055_ACC_NM_SET = 0x16,
	BNO055_GYR_INT_SETTINGS = 0x17,
	BNO055_GYR_HR_X_SET = 0x18,
	BNO055_GYR_DUR_X = 0x19,
	BNO055_GYR_HR_Y_SET = 0x1A,
	BNO055_GYR_DUR_Y = 0x1B,
	BNO055_GYR_HR_Z_SET = 0x1C,
	BNO055_GYR_DUR_Z = 0x1D,
	BNO055_GYR_AM_THRES = 0x1E,
	BNO055_GYR_AM_SET = 0x1F
	// ReSharper disable once CppDeclaratorNeverUsed
} BNO055_P1_REGISTERS;

/** BNO055 power settings */
static enum {
	POWER_MODE_NORMAL = 0X00,
	POWER_MODE_LOWPOWER = 0X01,
	POWER_MODE_SUSPEND = 0X02
	// ReSharper disable once CppDeclaratorNeverUsed
} BNO055_powermode;

/** Operation mode settings **/
static enum {
	OPERATION_MODE_CONFIG = 0X00,
	OPERATION_MODE_ACCONLY = 0X01,
	OPERATION_MODE_MAGONLY = 0X02,
	OPERATION_MODE_GYRONLY = 0X03,
	OPERATION_MODE_ACCMAG = 0X04,
	OPERATION_MODE_ACCGYRO = 0X05,
	OPERATION_MODE_MAGGYRO = 0X06,
	OPERATION_MODE_AMG = 0X07,
	OPERATION_MODE_IMUPLUS = 0X08,
	OPERATION_MODE_COMPASS = 0X09,
	OPERATION_MODE_M4G = 0X0A,
	OPERATION_MODE_NDOF_FMC_OFF = 0X0B,
	OPERATION_MODE_NDOF = 0X0C
	// ReSharper disable once CppDeclaratorNeverUsed
} BNO055_opmode;


/**
 *
 */
int imu_init() {
#define WRITE(addr, data) if (I2C_WriteReg(BNO055_ADDRESS_A, addr, data) != SUCCESS) { \
	printf("(writing " #addr " = " #data ")\r\n"); return ERROR; }
#define READ(addr) I2C_ReadRegister(BNO055_ADDRESS_A, addr)

	printf("Initializing IMU...\r\n");

	/** Send electrical reset signal to BNO055 to prevent I2C TX errors */
	GPIO_InitTypeDef PC6_init = {
		.Pin = GPIO_PIN_6,
		.Mode = GPIO_MODE_OUTPUT_PP,
		.Pull = GPIO_NOPULL,
		.Speed = GPIO_SPEED_FREQ_LOW,
		.Alternate = 0
	};
	HAL_GPIO_Init(GPIOC, &PC6_init);

	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_RESET);
	HAL_Delay(10); // wait 10ms, in theory we only need to wait 20ns
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);

	if (I2C_Init() != SUCCESS) {
		printf("\r\nFAILED! Generic I2C initialization error\r\n");
		return ERROR;
	}

	// Delaying to ensure that successive programs do not glitch the sensor.
	HAL_Delay(1000);

	/** Resets the device (ds 3.2) */
	WRITE(BNO055_SYS_TRIGGER_ADDR, 0b00100000);
	HAL_Delay(1000);

	// ================================ START IN PAGE 0 ================================

	// Read chip ID to verify sensor connection.
	const uint8_t chip_id = READ(BNO055_CHIP_ID_ADDR);
	if (chip_id != BNO055_ID) {
		printf("FAILED! Incorrect chip ID 0x%02X, do you have the right sensor?\r\n", chip_id);
		return ERROR;
	}

	// Trigger self-test
	WRITE(BNO055_SYS_TRIGGER_ADDR, 0b00000001);

	const uint8_t bootloader_version = READ(BNO055_BL_REV_ID_ADDR);
	const uint16_t sw_version = READ(BNO055_SW_REV_ID_MSB_ADDR) << 8 | READ(BNO055_SW_REV_ID_LSB_ADDR);

	// ================================ SET TO PAGE 1 ================================
	WRITE(BNO055_PAGE_ID_ADDR, 1);
	HAL_Delay(20);

	printf("Detected BNO055 (bootloader version = 0x%02X, software version = 0x%04X,\r\n"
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
	 * Angular rate            [1]: rad/sec
	 * Euler angles            [2]: radians
	 * Temperature             [4]: Fahrenheit
	 * Fusion angle convention [7]: Android (ds table 3-13)
	 * (name [bit]: value)
	 *
	 * For this we set reg UNIT_SEL = 1xx1 x110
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


	while (true) {
		const uint8_t post_status = READ(BNO055_SELFTEST_RESULT_ADDR) & 0b00001111;

		printf("Waiting for self-test... [%d%d%d%d]\r",
			post_status & 0b00001000 >> 3, post_status & 0b00000100 >> 2,
			post_status & 0b00000010 >> 1, post_status & 0b00000001);

		if (post_status == 0xF) break;
	}
	printf("\r\n");


	// Set operation mode to NDOF
	WRITE(BNO055_OPR_MODE_ADDR, OPERATION_MODE_NDOF);

	HAL_Delay(30);


	while (true) { // see ds 3.10
		const uint8_t status = I2C_ReadRegister(BNO055_ADDRESS_A, BNO055_CALIB_STAT_ADDR);

		printf("Waiting for calibration... [%d%d%d%d%d%d%d%d]\r",
			(status & 0b10000000) >> 7, (status & 0b01000000) >> 6, (status & 0b00100000) >> 5, (status & 0b00010000) >> 4,
			(status & 0b00001000) >> 3, (status & 0b00000100) >> 2, (status & 0b00000010) >> 1, (status & 0b00000001)
		);

		if (status == 0xFF) break;
	}
	printf("\n\nInitialization complete!\r\n");

	return SUCCESS;

#undef WRITE
}
