#include <stdio.h>
#include <stdbool.h>

#include <BOARD.h>
#include <BNO055.h>
#include <I2c.h>

#define HISTORY_SIZE 1024

#define LOGS

#ifdef LOGS
#define printf(...) printf(__VA_ARGS__)
#else
#define printf(...)
#endif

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
} BNO055_P1_REGISTERS;

/** BNO055 power settings */
static enum {
	POWER_MODE_NORMAL = 0X00,
	POWER_MODE_LOWPOWER = 0X01,
	POWER_MODE_SUSPEND = 0X02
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
} BNO055_opmode;

/**
 *
 */
int imu_init() {
#define WRITE(addr, data) if (I2C_WriteReg(BNO055_ADDRESS_A, addr, data) != SUCCESS) { \
	printf("(writing " #addr " = " #data ")\r\n"); return ERROR; }

	printf("Initializing IMU... ");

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
	HAL_Delay(10 /* ms */);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET);

	if (I2C_Init() != SUCCESS) {
		printf("\r\nGeneric I2C initialization error\r\n");
		return ERROR;
	}

	// Delaying to ensure that successive programs do not glitch the sensor.
	HAL_Delay(1000);

	// Reset the device to allow for device reflashing without communication
	// breakdowns (they're always the same )':).
	WRITE(BNO055_SYS_TRIGGER_ADDR, 0x20);
	HAL_Delay(1000);

	// Read chip ID to verify sensor connection.
	if (I2C_ReadRegister(BNO055_ADDRESS_A, BNO055_CHIP_ID_ADDR) != BNO055_ID) {
		printf("Incorrect chip ID - do you have the right sensor?\r\n");
		return ERROR;
	}

	/**
	 * Default state is in CONFIG_MODE. This is the only mode in which all the
	 * writable register map entries can be changed. (Exceptions from this rule
	 * are the interrupt registers (INT and INT_MSK) and the operation mode
	 * register (OPR_MODE), which can be modified in any operation mode.)
	 */
	WRITE(BNO055_OPR_MODE_ADDR, OPERATION_MODE_CONFIG);

	// Delay between changing op modes > 19 msec.
	HAL_Delay(25);

	WRITE(BNO055_PWR_MODE_ADDR, POWER_MODE_NORMAL);

	// Set the register page to page 1.
	WRITE(BNO055_PAGE_ID_ADDR, BNO055_PAGE1);

	// Config gyro for 250 dps.
	WRITE(BNO055_GYR_CONFIG_0, GYRO_CONFIG_PARAMS_0);

	// Config accelerometer to +/- 2g.
	WRITE(BNO055_ACC_CONFIG, ACC_CONFIG_PARAMS);

	// Set the register page to page 0.
	WRITE(BNO055_PAGE_ID_ADDR, BNO055_PAGE0);

	HAL_Delay(20);

	// Set units.
	WRITE(BNO055_UNIT_SEL_ADDR, UNITS_PARAM);

	// Set operation mode to AMG.
	WRITE(BNO055_OPR_MODE_ADDR, OPERATION_MODE_AMG);

	HAL_Delay(30);

	printf("Done!\r\n");
	return SUCCESS;

#undef WRITE
}

double get_accel_x() {
	return 0.009864253394 * (BNO055_ReadAccelX() + 14.75);
}

double get_accel_y() {
	return 0.009839518556 * (BNO055_ReadAccelY() + 85);
}

double get_accel_z() {
	return 0.009795307039 * (BNO055_ReadAccelZ() + 13);
}

__attribute__((noreturn))
void log_accel() {
	int_fast16_t idx = 0;
	double accel_x_history[HISTORY_SIZE] = {}, accel_y_history[HISTORY_SIZE] = {}, accel_z_history[HISTORY_SIZE] = {};

	bool done_collecting = false;

	// ReSharper disable once CppDFAEndlessLoop
	while (1) {
		const double accel_x = get_accel_x(), accel_y = get_accel_y(), accel_z = get_accel_z();

		accel_x_history[idx] = accel_x;
		accel_y_history[idx] = accel_y;
		accel_z_history[idx] = accel_z;
		idx = (idx + 1) & (HISTORY_SIZE - 1);
		if (idx == 0) done_collecting = true;

		double accel_x_avg = 0, accel_y_avg = 0, accel_z_avg = 0;
		for (int i = 0; i < HISTORY_SIZE; i++) {
			accel_x_avg += accel_x_history[i];
			accel_y_avg += accel_y_history[i];
			accel_z_avg += accel_z_history[i];
		}
		if (done_collecting) {
			accel_x_avg /= HISTORY_SIZE;
			accel_y_avg /= HISTORY_SIZE;
			accel_z_avg /= HISTORY_SIZE;
		} else {
			accel_x_avg /= idx;
			accel_y_avg /= idx;
			accel_z_avg /= idx;
		}

		if (done_collecting)
			printf("\rAccel: (%+5f, %+5f, %+5f)	 ", accel_x_avg, accel_y_avg, accel_z_avg);
		else
			printf("\rAccel: (%+5f, %+5f, %+5f) %4d", accel_x_avg, accel_y_avg, accel_z_avg, idx);
	}
}

int main() {
	BOARD_Init();

	printf("\r\n\n"
			"================ SERIAL INIT ================\r\n"
			"Program file: " __FILE__ "\r\n"
			"Compile time: " __DATE__ " " __TIME__ "\r\n\n");

	if (imu_init() != SUCCESS) return 1;

	log_accel();
}
