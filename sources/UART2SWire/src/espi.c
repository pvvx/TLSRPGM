/*
 * espi.c
 *
 * Only TLSR8258 series
 *
 *      Author: pvvx
 */
#include "common.h"
#include "swire.h"
#include "egpio.h"
#include "swire_utils.h"
#include "espi.h"

#if USE_SWIRE_SPI

//-------------------------------------- Ext.SPI data

#define LOW_SPEED_SPI_DIV	16

u16 spi_cs_pin;
u8 spi_div;

//-------------------------------------- Ext.SPI functions

/* SPI pset:
 * u8 bit[0] GPIO group: 0 - A2A3A4D6, 1 - B6B7D2D7
 * u8 bit[0:6] div clock: 0..0x7F,
 * u8 bit[0:1] mode: 0..3,
 * u16 cs_pin: 0 = none - use SPI_CN/CN */
int espi_init(u8 * pset) {
	u32 tmp;
	// reg_clk_en0 |= FLD_CLK0_SPI_EN; //enable spi clock
	int ret = swire_and_or_reg(0x0063, 0xff, 1);
	if(ret != ERR_NONE) return ret;
	//0x09: reg_spi_ctrl: FLD_SPI_DATA_OUT_DIS | FLD_SPI_MASTER_MODE_EN | FLD_SPI_CS
	//0x0a: bit0~bit6 set spi clock ; spi clock=system clock/((DivClock+1)*2)
	//0x0b: bit0~bit1 select SPI mode, support four modes
	spi_div = pset[1];
	tmp = FLD_SPI_MASTER_MODE_EN | FLD_SPI_CS //  FLD_SPI_DATA_OUT_DIS
			| (pset[1] << 8) | (FLD_SPI_ENABLE << 8)
			| (pset[2] << 16);
	spi_cs_pin = pset[3] | (pset[4] << 8);
	tmp &= 0x03ffff;
	swire_write_bytes(reg_b85_spi_ctrl, (unsigned char *)&tmp, 3);
	if(pset[0]) {
		// SPI_GPIO_GROUP_B6B7D2D7
		// 0x5b6 reg_pin_i2c_spi_out_en |= (FLD_B85_PIN_PBGROUP_SPI_EN | FLD_B85_PIN_PDGROUP_SPI_EN);
		// 0x5b7 reg_pin_i2c_spi_en |= (FLD_B85_PIN_PB6_SPI_EN | FLD_B85_PIN_PD7_SPI_EN);
		// 0x5b7 reg_pin_i2c_spi_en &= ~(FLD_B85_PIN_PB6_I2C_EN | FLD_B85_PIN_PD7_I2C_EN);

		ret = swire_and_or_reg(reg_b85_pin_i2c_spi_out_en,
				 ~(FLD_B85_PIN_PAGROUP_SPI_EN),
				FLD_B85_PIN_PBGROUP_SPI_EN | FLD_B85_PIN_PDGROUP_SPI_EN);
		if(ret != ERR_NONE) return ret;
		ret = swire_and_or_reg(reg_b85_pin_i2c_spi_en,
				~(FLD_B85_PIN_PB6_I2C_EN | FLD_B85_PIN_PD7_I2C_EN
				| FLD_B85_PIN_PA3_SPI_EN | FLD_B85_PIN_PA4_SPI_EN),
				FLD_B85_PIN_PB6_SPI_EN | FLD_B85_PIN_PD7_SPI_EN);
		if(ret != ERR_NONE) return ret;
		// sclk = GPIO_PD7 0x5af[7:6] = 0: SPI_CK/I2C_SCL
		// sdi  = GPIO_PB6 0x5ab[5:4] = 1: SPI_DI/I2C_SDA
		// sdo  = GPIO_PB7 0x5ab[7:6] = 1: SPI_DO
		ret = swire_and_or_reg(reg_b85_gpio_mix(GPIO_PD7), ~(BIT(6)|BIT(7)), 0);
		if(ret != ERR_NONE) return ret;
		//if(swire_and_or_reg(reg_b85_gpio_mix(GPIO_PB6), ~(BIT(5)), BIT(4)) < 0) return -1;
		ret = swire_and_or_reg(reg_b85_gpio_mix(GPIO_PB6), ~(BIT(5)|BIT(7)), BIT(4)|BIT(6));
		if(ret != ERR_NONE) return ret;
		// GPIO_PB6 input enable
		// analog_write(areg_gpio_pb_ie, analog_read(areg_gpio_pb_ie) | bit);
		ret = swire_and_or_ana(areg_b85_gpio_pb_ie, 0xff, GPIO_PB6 & 0xff);
		if(ret != ERR_NONE) return ret;
		if(!spi_cs_pin) {
			// cs   = GPIO_PD2 0x5ae[5:4] = 0: SPI_CN
			ret = swire_and_or_reg(reg_b85_gpio_mix(GPIO_PD2), ~(BIT(4) | BIT(5)), 0);
			if(ret != ERR_NONE) return ret;
			// GPIO_PD2 disable GPIO function
			ret = swire_and_or_reg(reg_b85_gpio_func(GPIO_PD2), ~(GPIO_PD2 & 0xff), 0);
		} else {
			// GPIO_PD2 enable GPIO function
			ret = swire_and_or_reg(reg_b85_gpio_func(GPIO_PD2), 0xff, (GPIO_PD2 & 0xff));
		}
	} else {
		// SPI_GPIO_GROUP_A2A3A4D6:
		// 0x5b6 reg_pin_i2c_spi_out_en |= (FLD_PIN_PAGROUP_SPI_EN | FLD_PIN_PDGROUP_SPI_EN);
		// 0x5b7 reg_pin_i2c_spi_en |= (FLD_PIN_PA3_SPI_EN | FLD_PIN_PA4_SPI_EN);
		// 0x5b7 reg_pin_i2c_spi_en &= ~(FLD_PIN_PA3_I2C_EN | FLD_PIN_PA4_I2C_EN);
		ret = swire_and_or_reg(reg_b85_pin_i2c_spi_out_en,
				~(FLD_B85_PIN_PBGROUP_SPI_EN),
				FLD_B85_PIN_PAGROUP_SPI_EN | FLD_B85_PIN_PDGROUP_SPI_EN);
		if(ret != ERR_NONE) return ret;
		ret = swire_and_or_reg(reg_b85_pin_i2c_spi_en,
				~(FLD_B85_PIN_PA3_I2C_EN | FLD_B85_PIN_PA4_I2C_EN
				| FLD_B85_PIN_PB6_SPI_EN | FLD_B85_PIN_PD7_SPI_EN),
				FLD_B85_PIN_PA3_SPI_EN | FLD_B85_PIN_PA4_SPI_EN);
		if(ret != ERR_NONE) return ret;
		// sdo  = GPIO_PA2 0x5a8[5:4] = 0: DO
		// sdi  = GPIO_PA3 0x5a8[7:6] = 0: SPI_DI / I2C_SDA
		// sclk = GPIO_PA4 0x5a9[1:0] = 0: SPI_DO / I2C_SCL
		//swire_and_or_reg(reg_gpio_gpio_func(GPIO_PA2), ~(BIT(6)|BIT(7)), 0);
		ret = swire_and_or_reg(reg_b85_gpio_mix(GPIO_PA3), ~(BIT(4)|BIT(5)|BIT(6)|BIT(7)), 0);
		if(ret != ERR_NONE) return ret;
		ret = swire_and_or_reg(reg_b85_gpio_mix(GPIO_PA4), ~(BIT(0)|BIT(1)), 0);
		if(ret != ERR_NONE) return ret;
		// GPIO_PA3 input enable
		ret = swire_and_or_reg(reg_b85_gpio_ie(GPIO_PA3), 0xff, GPIO_PA3 & 0xff);
		if(ret != ERR_NONE) return ret;
		if(!spi_cs_pin) {
			// cs   = GPIO_PD6 0x5af[5:4] = 0: CN
			ret = swire_and_or_reg(reg_b85_gpio_mix(GPIO_PD6), ~(BIT(4) | BIT(5)), 0);
			// GPIO_PD6 disable GPIO function
			ret = swire_and_or_reg(reg_b85_gpio_func(GPIO_PD6), ~(GPIO_PD6 & 0xff), 0);
		} else {
			// GPIO_PD6 enable GPIO function
			ret = swire_and_or_reg(reg_b85_gpio_func(GPIO_PD6), 0xff, (GPIO_PD6 & 0xff));
		}
	}
	if(ret != ERR_NONE) return ret;
	if(spi_cs_pin) {
		ret = egpio_init(spi_cs_pin, AS_GPIO, 1, 1, 1);
	}
	return ret;
}

_attribute_ram_code_
static int _espi_busy(void) {
	u8 tmp;
	if(spi_div > LOW_SPEED_SPI_DIV) {
		// while(reg_spi_ctrl& FLD_SPI_BUSY); //wait finished
		int bysy_cnt = spi_div;
		while(1) {
			if(swire_read_bytes(reg_b85_spi_ctrl, &tmp, 1) != 1) return ERR_READ;
			if((tmp & FLD_SPI_BUSY) == 0) break;
			if(bysy_cnt-- == 0) return ERR_BUSY;
		};
	}
	return ERR_NONE;
}

/* spi write-read*/
_attribute_ram_code_
static int _swire_spi_wr_rd(u8 * pwr_data, int wr_len,  u8 * prd_data, int rd_len) {
	int ret = ERR_NONE;
	u8 tmp;
	if(wr_len) {
		//reg_spi_ctrl &= ~FLD_SPI_DATA_OUT_DIS; //0x09 - bit2 enables spi data output
	    //reg_spi_ctrl &= ~FLD_SPI_RD; //enable write, 0x09-bit3 : 0 for read, 1 for write
		tmp = FLD_SPI_MASTER_MODE_EN;
		swire_write_bytes(reg_b85_spi_ctrl, &tmp, 1);

		if(wr_len > 1 && spi_div <= LOW_SPEED_SPI_DIV) {
	    	// reg_spi_data = *wr_data;
			swire_fifo_write(reg_b85_spi_data, pwr_data, wr_len);
		} else {
			while(wr_len--) {
				// reg_spi_data = *wr_data;
				swire_write_bytes(reg_b85_spi_data, pwr_data++, 1);
				ret = _espi_busy();
				if(ret != ERR_NONE) return ret;
			}
		}
	}

	if(rd_len) {
	    //reg_spi_ctrl |=FLD_SPI_DATA_OUT_DIS;
	    /***when the read_bit was set 1, you can read 0x800008 to take eight clock cycle***/
	    //reg_spi_ctrl |= FLD_SPI_RD; //enable read,0x09-bit3 : 0 for read ,1 for write
		tmp = FLD_SPI_RD | FLD_SPI_DATA_OUT_DIS | FLD_SPI_MASTER_MODE_EN;
		swire_write_bytes(reg_b85_spi_ctrl, &tmp, 1);
	    //temp = reg_spi_data; // first byte isn't useful data,only take 8 clock cycle
		if(swire_read_bytes(reg_b85_spi_data, &tmp, 1) != 1) return ERR_READ;
	    // while(reg_spi_ctrl &FLD_SPI_BUSY ); //wait reading finished
		tmp = FLD_SPI_DATA_OUT_DIS | FLD_SPI_MASTER_MODE_EN  | FLD_SPI_CS;
	    /***read data***/
#if 0 // chip bag in swire_fifo_read() !
	    if(rd_len > 1 && spi_div <= LOW_SPEED_SPI_DIV) {
	    	if(swire_fifo_read(reg_b85_spi_data, prd_data, rd_len - 1) != rd_len - 1) return ERR_READ;
	    	prd_data += rd_len - 1;
	    	swire_write_bytes(reg_b85_spi_ctrl, &tmp, 1);
			if(swire_read_bytes(reg_b85_spi_data, prd_data, 1) != 1) return ERR_READ;

	    } else
#endif
	    {
		    while(rd_len--) {
		        // while(reg_spi_ctrl & FLD_SPI_BUSY ); //wait reading finished
				ret = _espi_busy();
				if(ret != ERR_NONE) return ret;
				if(!rd_len) {
					swire_write_bytes(reg_b85_spi_ctrl, &tmp, 1);
				}
		        // data = reg_spi_data; // take 8 clock cycles
				if(swire_read_bytes(reg_b85_spi_data, prd_data++, 1) != 1) return ERR_READ;
		    }
	    }
	}
	return 0;
}

/* spi write-read*/
_attribute_ram_code_
int espi_wr_rd(u8 * pwr_data, int wr_len,  u8 * prd_data, int rd_len) {
	int ret;
	if(spi_cs_pin) {
		if(egpio_write(spi_cs_pin, 0) < 0) return ERR_READ;
	}
	ret = _swire_spi_wr_rd(pwr_data, wr_len, prd_data, rd_len);
	if(spi_cs_pin) {
		if(egpio_write(spi_cs_pin, 1) < 0) return ERR_READ;
	}
	return ret;
}

#endif // USE_SWIRE_SPI

