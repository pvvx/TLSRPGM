/*
 * egpio.c
 *
 *  Created on: 19 нояб. 2026 г.
 *      Author: pvvx
 */
#include "common.h"
#include "swire.h"
#include "egpio.h"
#include "swire_utils.h"

int egpio_set_output_en(u16 pin, int enable) {
	int ret;
	unsigned char	bit = pin & 0xff;
	if(!enable) {
		// BM_SET(reg_gpio_oen(pin), bit);
		ret = swire_and_or_reg(reg_b85_gpio_oen(pin), 0xff, bit);
	} else {
		// BM_CLR(reg_gpio_oen(pin), bit);
		ret = swire_and_or_reg(reg_b85_gpio_oen(pin), ~bit, 0);
	}
	return ret;
}

int egpio_write(u16 pin, int value) {
	int ret;
	unsigned char	bit = pin & 0xff;
	if(value) {
		// BM_SET(reg_gpio_out(pin), bit);
		ret = swire_and_or_reg(reg_b85_gpio_out(pin), 0xff, bit);
	} else {
		// BM_CLR(reg_gpio_out(pin), bit);
		ret = swire_and_or_reg(reg_b85_gpio_out(pin), ~bit, 0);
	}
	return ret;
}

int egpio_gpio_en(u16 pin, int enable) {
	int ret;
	unsigned char	bit = pin & 0xff;
	if(enable) {
		// enable GPIO function
		ret = swire_and_or_reg(reg_b85_gpio_func(pin), 0xff, bit);
	} else {
		// disable GPIO function
		ret = swire_and_or_reg(reg_b85_gpio_func(pin), ~bit, 0);
	}
	return ret;
}

int egpio_set_input_en(u16 pin, int enable) {
	int ret = ERR_FUNC;
	u8	bit = pin & 0xff;
	u16 group = pin & 0xf00;

	if(group == GPIO_GROUPA || group == GPIO_GROUPD || group == GPIO_GROUPE) {
		if(enable) {
			// BM_SET(reg_gpio_ie(pin), bit);
			ret = swire_and_or_reg(reg_b85_gpio_ie(pin), 0xff, bit);
		} else {
			// BM_CLR(reg_gpio_ie(pin), bit);
			ret = swire_and_or_reg(reg_b85_gpio_ie(pin), ~bit, 0);
		}
	} else if(group == GPIO_GROUPB) {
    	if(enable) {
    		// analog_write(areg_gpio_pb_ie, analog_read(areg_gpio_pb_ie)|bit);
    		ret = swire_and_or_ana(areg_b85_gpio_pb_ie, 0xff, bit);
    	} else {
    		// analog_write(areg_gpio_pb_ie, analog_read(areg_gpio_pb_ie)&(~bit));
    		ret = swire_and_or_ana(areg_b85_gpio_pb_ie, ~bit, 0);
    	}
    } else if(group == GPIO_GROUPC) {
    	if(enable) {
    		//analog_write(areg_gpio_pc_ie, analog_read(areg_gpio_pc_ie)|bit);
    		ret = swire_and_or_ana(areg_b85_gpio_pc_ie, 0xff, bit);
    	} else {
    		//analog_write(areg_gpio_pc_ie, analog_read(areg_gpio_pc_ie)&(~bit));
    		ret = swire_and_or_ana(areg_b85_gpio_pc_ie, ~bit, 0);
    	}
    }
	return ret;
}


static int _egpio_set_mux(u16 pin, GPIO_FuncTypeDef func) {
	//config gpio mux
	unsigned char val = 0;
	unsigned char mask = 0xff;
	switch (pin) {
	case GPIO_PA0:
		//0x5a8[1:0]
		//0. DMIC_DI
		//1. PWM0_N
		//2. UART_RX
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_DMIC) {

		} else if (func == AS_PWM0_N) {
			val = BIT(0);
		} else if (func == AS_UART) {
			val = BIT(1);
		}
		break;
	case GPIO_PA1:
		//0x5a8[3:2]
		//0. DMIC_CLK
		//1. UART_7816_CLK
		//2. I2S_CLK
		mask = (unsigned char) ~(BIT(3) | BIT(2));
		if (func == AS_DMIC) {

		} else if (func == AS_UART) {
			val = BIT(2);
		} else if (func == AS_I2S) {
			val = BIT(3);
		}
		break;
	case GPIO_PA2:
		//0x5a8[5:4]
		//0. DO
		//1. UART_TX
		//2. PWM0
		mask = (unsigned char) ~(BIT(5) | BIT(4));
		if (func == AS_SPI) {

		} else if (func == AS_UART) {
			val = BIT(4);
		} else if (func == AS_PWM0) {
			val = BIT(5);
		}
		break;
	case GPIO_PA3:
		//0x5a8[7:6]
		//0. SPI_DI / I2C_SDA
		//1. UART_CTS
		//2. PWM1
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_SPI || func == AS_I2C) {

		} else if (func == AS_UART) {
			val = BIT(6);
		} else if (func == AS_PWM1) {
			val = BIT(7);
		}
		break;
	case GPIO_PA4:
		//0x5a9[1:0]
		//0. SPI_DO / I2C_SCL
		//1. UART_RTS
		//2. PWM2
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_SPI || func == AS_I2C) {

		} else if (func == AS_UART) {
			val = BIT(0);
		} else if (func == AS_PWM2) {
			val = BIT(1);
		}
		break;
	case GPIO_PA5:
	case GPIO_PA6:
		{
			//only USB, no need set special func, but we can DM/DP input enable here
			int ret = egpio_set_input_en(pin, 1);
			if(ret != ERR_NONE)
				return ret;
		}
		break;
	case GPIO_PA7:
		//0x5a9[7:6]
		//0. SWS:
		//1. UART_RTS
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_SWIRE) {

		} else if (func == AS_UART) {
			val = BIT(6);
		}
		break;
	case GPIO_PB0:
		//0x5aa[1:0]
		//0. PWM3
		//1. UART_RX
		//2. ATSEL1
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_PWM3) {

		} else if (func == AS_UART) {
			val = BIT(0);
		} else if (func == AS_ATS) {
			val = BIT(1);
		}
		break;
	case GPIO_PB1:
		//0x5aa[3:2]
		//0. PWM4
		//1. UART_TX
		//2. ATSEL2
		mask = (unsigned char) ~(BIT(3) | BIT(2));
		if (func == AS_PWM4) {

		} else if (func == AS_UART) {
			val = BIT(2);
		} else if (func == AS_ATS) {
			val = BIT(3);
		}
		break;
	case GPIO_PB2:
		//0x5aa[5:4]
		//0. PWM5
		//1. UART_CTS
		//2. RX_CYC2LNA
		mask = (unsigned char) ~(BIT(5) | BIT(4));
		if (func == AS_PWM5) {

		} else if (func == AS_UART) {
			val = BIT(4);
		}
//			else if(func == AS_CYC){
//				val = BIT(5);
//			}
		break;
	case GPIO_PB3:
		//0x5aa[7:6]
		//0. PWM0_N
		//1. UART_RTS
		//2. TX_CYC2PA
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_PWM0_N) {

		} else if (func == AS_UART) {
			val = BIT(6);
		}
//			else if(func == AS_CYC){
//				val = BIT(7);
//			}
		break;
	case GPIO_PB4:
		//0x5ab[1:0]
		//0. SDM_P0
		//1. PWM4
		//2. CMP_D
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_SDM) {

		} else if (func == AS_PWM4) {
			val = BIT(0);
		} else if (func == AS_CMP) {
			val = BIT(1);
		}
		break;
	case GPIO_PB5:
		//0x5ab[3:2]
		//0. SDM_N0
		//1. PWM5
		//2. CMP_DF
		mask = (unsigned char) ~(BIT(3) | BIT(2));
		if (func == AS_SDM) {

		} else if (func == AS_PWM5) {
			val = BIT(2);
		} else if (func == AS_CMP) {
			val = BIT(3);
		}
		break;
	case GPIO_PB6:
		//0x5ab[5:4]
		//0. SDM_P1
		//1. SPI_DI/I2C_SDA
		//2. UART_RTS
		mask = (unsigned char) ~(BIT(5) | BIT(4));
		if (func == AS_SDM) {

		} else if (func == AS_SPI || func == AS_I2C) {
			val = BIT(4);
		} else if (func == AS_UART) {
			val = BIT(5);
		}
		break;
	case GPIO_PB7:
		//0x5ab[7:6]
		//0. SDM_N1
		//1. SPI_DO
		//2. UART_RX
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_SDM) {

		} else if (func == AS_SPI) {
			val = BIT(6);
		} else if (func == AS_UART) {
			val = BIT(7);
		}
		break;
	case GPIO_PC0:
		//0x5ac[1:0]
		//0. I2C_SDA
		//1. PWM4_N
		//2. UART_RTS
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_I2C) {

		} else if (func == AS_PWM4_N) {
			val = BIT(0);
		} else if (func == AS_UART) {
			val = BIT(1);
		}
		break;
	case GPIO_PC1:
		//0x5ac[3:2]
		//0. I2C_SCK
		//1. PWM1_N
		//2. PWM0
		mask = (unsigned char) ~(BIT(3) | BIT(2));
		if (func == AS_I2C) {
		} else if (func == AS_PWM1_N) {
			val = BIT(2);
		} else if (func == AS_PWM0) {
			val = BIT(3);
		}
		break;
	case GPIO_PC2:
		//0x5ac[5:4]
		//0. PWM0
		//1. 7816_TRX
		//2. I2C_SDA
		mask = (unsigned char) ~(BIT(5) | BIT(4));
		if (func == AS_PWM0) {

		} else if (func == AS_UART) {
			val = BIT(4);
		} else if (func == AS_I2C) {
			val = BIT(5);
		}
		break;
	case GPIO_PC3:
		//0x5ac[7:6]
		//0. PWM1
		//1. UART_RX
		//2. I2C_SCK
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_PWM1) {

		} else if (func == AS_UART) {
			val = BIT(6);
		} else if (func == AS_I2C) {
			val = BIT(7);
		}
		break;
	case GPIO_PC4:
		//0x5ad[1:0]
		//0. PWM2
		//1. UART_CTS
		//2. PWM0_N
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_PWM2) {

		} else if (func == AS_UART) {
			val = BIT(0);
		} else if (func == AS_PWM0_N) {
			val = BIT(1);
		}
		break;
	case GPIO_PC5:
		//0x5ad[3:2]
		//0. PWM3_N
		//1. UART_RX
		//2. ATSEL_0
		mask = (unsigned char) ~(BIT(3) | BIT(2));
		if (func == AS_PWM3_N) {

		} else if (func == AS_UART) {
			val = BIT(2);
		} else if (func == AS_ATS) {
			val = BIT(3);
		}
		break;
	case GPIO_PC6:
		//0x5ad[5:4]
		//0. RX_CYC2LNA
		//1. ATSEL1
		//2. PWM4_N
		mask = (unsigned char) ~(BIT(5) | BIT(4));

		if (func == AS_ATS) {
			val = BIT(4);
		} else if (func == AS_PWM4_N) {
			val = BIT(5);
		}
		break;
	case GPIO_PC7:
		//0x5ad[7:6]
		//0. TX_CYC2PA
		//1. ATSEL2
		//2. PWM5_N
		mask = (unsigned char) ~(BIT(7) | BIT(6));

		if (func == AS_ATS) {
			val = BIT(6);
		} else if (func == AS_PWM5_N) {
			val = BIT(7);
		}
		break;
	case GPIO_PD0:
		//0x5ae[1:0]
		//0. RX_CYC2LNA
		//1. CMP_D
		//2. 7816_TRX
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_CMP) {
			val = BIT(0);
		} else if (func == AS_UART) {
			val = BIT(1);
		}
		break;
	case GPIO_PD1:
		//0x5ae[3:2]
		//0. TX_CYC2PA
		//1. CMP_DF
		//2. UART_CTS
		mask = (unsigned char) ~(BIT(3) | BIT(2));

		if (func == AS_CMP) {
			val = BIT(2);
		} else if (func == AS_UART) {
			val = BIT(3);
		}
		break;
	case GPIO_PD2:
		//0x5ae[5:4]
		//0. SPI_CN
		//1. I2S_LR
		//2. PWM3
		mask = (unsigned char) ~(BIT(5) | BIT(4));
		if (func == AS_SPI) {

		} else if (func == AS_I2S) {
			val = BIT(4);
		} else if (func == AS_PWM3) {
			val = BIT(5);
		}
		break;
	case GPIO_PD3:
		//0x5ae[7:6]
		//0. PWM1_N
		//1. I2S_SDI
		//2. UART_TX��7816��
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_PWM1_N) {

		} else if (func == AS_I2S) {
			val = BIT(6);
		} else if (func == AS_UART) {
			val = BIT(7);
		}
		break;
	case GPIO_PD4:
		//0x5af[1:0]
		//0. SWM
		//1. I2S_SDO
		//2. PWM2_N
		mask = (unsigned char) ~(BIT(1) | BIT(0));
		if (func == AS_SWIRE) {

		} else if (func == AS_I2S) {
			val = BIT(0);
		} else if (func == AS_PWM2_N) {
			val = BIT(1);
		}
		break;
	case GPIO_PD5:
		//0x5af[3:2]
		//0. PWM0
		//1. CMP_D
		//2. PWM0_N
		mask = (unsigned char) ~(BIT(3) | BIT(2));
		if (func == AS_PWM0) {

		} else if (func == AS_CMP) {
			val = BIT(2);
		} else if (func == AS_PWM0_N) {
			val = BIT(3);
		}
		break;
	case GPIO_PD6:
		//0x5af[5:4]
		//0. CN
		//1. UART_RX
		//2. ATSEL0
		mask = (unsigned char) ~(BIT(5) | BIT(4));
		if (func == AS_SPI) {

		} else if (func == AS_UART) {
			val = BIT(4);
		} else if (func == AS_ATS) {
			val = BIT(5);
		}
		break;
	case GPIO_PD7:
		//0x5af[7:6]
		//0. SPI_CK/I2C_SCL
		//1. I2S_BCK
		//2. 7816_TRX
		mask = (unsigned char) ~(BIT(7) | BIT(6));
		if (func == AS_SPI || func == AS_I2C) {

		} else if (func == AS_I2S) {
			val = BIT(6);
		} else if (func == AS_UART) {
			val = BIT(7);
		}
		break;
	default:
		break;
	}
	unsigned short reg = 0x5a8 + ((pin >> 8) << 1) + ((pin & 0x0f0) ? 1 : 0);
	return swire_and_or_reg(reg, mask, val);
}

int egpio_set_func(u16 pin, GPIO_FuncTypeDef func) {
	if(func > AS_GPIO) {
		int ret = _egpio_set_mux(pin, func);
		if(ret != ERR_NONE) {
			return ret;
		}
	}
	return egpio_gpio_en(pin, (func == AS_GPIO));
}

int egpio_set_up_down_resistor(u16 pin, int up_down) {
	unsigned char r_val = up_down & 0x03;

	unsigned char base_ana_reg = 0x0e + ((pin >> 8) << 1) + ( (pin & 0xf0) ? 1 : 0 );  //group = gpio>>8;
	unsigned char shift_num, mask_not;

	if(pin & 0x11){
		shift_num = 0;
		mask_not = 0xfc;
	}
	else if(pin & 0x22){
		shift_num = 2;
		mask_not = 0xf3;
	}
	else if(pin & 0x44){
		shift_num = 4;
		mask_not = 0xcf;
	}
	else if(pin & 0x88){
		shift_num = 6;
		mask_not = 0x3f;
	}
	else {
		return ERR_FUNC;
	}

    if(GPIO_DP == pin){
        //usb_dp_pullup_en (0);
    }
	// analog_write(base_ana_reg, (analog_read(base_ana_reg) & mask_not) | (r_val << shift_num));
    return swire_and_or_ana(base_ana_reg, mask_not, r_val << shift_num);
}

int egpio_init(u16 pin, GPIO_FuncTypeDef func, int inp_en, int out_en, int out_value) {

	int ret = egpio_write(pin, out_value);
	if(ret == ERR_NONE) {
		ret = egpio_set_func(pin, func);
		if(ret == ERR_NONE) {
			ret = egpio_set_input_en(pin, inp_en);
			if(ret == ERR_NONE) {
				ret = egpio_set_output_en(pin, out_en);
			}
		}
	}
	return ret;
}

