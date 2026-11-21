/*
 * egpio.h
 *
 *  Created on: 19 нояб. 2026 г.
 *      Author: pvvx
 */

#ifndef SRC_INC_EGPIO_H_
#define SRC_INC_EGPIO_H_

#if CHIP_TYPE != MCU_CORE_825x

typedef enum{
	AS_GPIO 	=  0,
	AS_MSPI 	=  1,
	AS_SWIRE	=  2,
	AS_UART		=  3,
	AS_I2C		=  4,
	AS_SPI		=  5,
	AS_I2S		=  6,
	AS_AMIC		=  7,
	AS_DMIC		=  8,
	AS_SDM		=  9,
	AS_USB		= 10,
	AS_ADC		= 11,
	AS_CMP		= 12,
	AS_ATS		= 13,

	AS_PWM0 	= 20,
	AS_PWM1		= 21,
	AS_PWM2 	= 22,
	AS_PWM3		= 23,
	AS_PWM4 	= 24,
	AS_PWM5		= 25,
	AS_PWM0_N	= 26,
	AS_PWM1_N	= 27,
	AS_PWM2_N	= 28,
	AS_PWM3_N	= 29,
	AS_PWM4_N	= 30,
	AS_PWM5_N	= 31,
} GPIO_FuncTypeDef;
#endif

#define reg_b85_spi_data			0x08
#define reg_b85_spi_ctrl			0x09

#define reg_b85_gpio_in(i)			(0x580+((i>>8)<<3))
#define reg_b85_gpio_ie(i)			(0x581+((i>>8)<<3))
#define reg_b85_gpio_oen(i)			(0x582+((i>>8)<<3))
#define reg_b85_gpio_out(i)			(0x583+((i>>8)<<3))
#define reg_b85_gpio_pol(i)			(0x584+((i>>8)<<3))
#define reg_b85_gpio_ds(i)			(0x585+((i>>8)<<3))
#define reg_b85_gpio_func(i)		(0x586+((i>>8)<<3))
#define reg_b85_gpio_mix(i)			(0x5a8 + ((i>>8)<<1) + ((i&0x0f0) ? 1 : 0 ))
#define areg_b85_gpio_pb_ie			0xbd
#define areg_b85_gpio_pb_ds			0xbf
#define areg_b85_gpio_pc_ie			0xc0
#define areg_b85_gpio_pc_ds			0xc2
#define areg_b85_06_pll_bg			0x06
#define areg_b85_0e_pa0_pa3_pull	0x0E
#define areg_b85_0f_pa4_pa7_pull	0x0F
#define areg_b85_10_pb0_pb3_pull	0x10
#define areg_b85_11_pb4_pb7_pull	0x11
#define areg_b85_12_pc0_pc3_pull	0x12
#define areg_b85_13_pc4_pc7_pull	0x13
#define areg_b85_14_pd0_pd3_pull	0x14
#define areg_b85_15_pd4_pd7_pull	0x15
#define reg_b85_ana_ctrl32			0xb8
#define reg_b85_ana_addr_data		0xb8
#define reg_b85_ana_addr			0xb8
#define reg_b85_ana_data			0xb9
#define reg_b85_ana_ctrl			0xba


#define reg_b85_pin_i2c_spi_out_en	0x5b6
enum{
	FLD_B85_PIN_PAGROUP_SPI_EN =	BIT_RNG(4,5),
	FLD_B85_PIN_PBGROUP_SPI_EN =	BIT(6),
	FLD_B85_PIN_PDGROUP_SPI_EN =	BIT(7),
};


#define reg_b85_pin_i2c_spi_en		0x5b7  //poweron default  0xff
enum{
	FLD_B85_PIN_PA3_SPI_EN =	BIT(0),
	FLD_B85_PIN_PA4_SPI_EN =	BIT(1),
	FLD_B85_PIN_PB6_SPI_EN =	BIT(2),
	FLD_B85_PIN_PD7_SPI_EN =	BIT(3),
	FLD_B85_PIN_PA3_I2C_EN =	BIT(4),
	FLD_B85_PIN_PA4_I2C_EN =	BIT(5),
	FLD_B85_PIN_PB6_I2C_EN =	BIT(6),
	FLD_B85_PIN_PD7_I2C_EN =	BIT(7),
};

int egpio_set_output_en(u16 pin, int enable) ;
int egpio_set_input_en(u16 pin, int value);
int egpio_gpio_en(u16 pin, int enable);
int egpio_set_func(u16 pin, GPIO_FuncTypeDef func);
int egpio_write(u16 pin, int value);

int egpio_init(u16 pin, GPIO_FuncTypeDef func, int inp_en, int out_en, int out_value);
int egpio_set_up_down_resistor(u16 pin, int up_down);

#endif /* SRC_INC_EGPIO_H_ */
