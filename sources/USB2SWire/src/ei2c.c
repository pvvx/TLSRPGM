/*
 * ei2c.c
 *
 *  Created on: 24 нояб. 2026 г.
 *      Author: pvvx
 */

#include "common.h"
#include "swire.h"
#include "egpio.h"
#include "swire_utils.h"
#include "espi.h"

#define USE_SWIRE_I2C 1
typedef enum {
	I2C_GPIO_GROUP_A3A4,
	I2C_GPIO_GROUP_B6D7,
	I2C_GPIO_GROUP_C0C1,
	I2C_GPIO_GROUP_C2C3
}I2C_GPIO_GroupTypeDef;
#if USE_SWIRE_I2C

static int ei2c_gpio_set(I2C_GPIO_GroupTypeDef i2c_pin_group) {
	u16 sda, scl;
	int ret = ERR_FUNC;

	if(i2c_pin_group == I2C_GPIO_GROUP_A3A4) {
		sda = GPIO_PA3;
		scl = GPIO_PA4;
		ret = swire_and_or_reg(reg_b85_pin_i2c_spi_out_en,
				~(FLD_B85_PIN_PA3_SPI_EN | FLD_B85_PIN_PA4_SPI_EN),
				FLD_B85_PIN_PA3_I2C_EN | FLD_B85_PIN_PA4_I2C_EN);

	} else if(i2c_pin_group == I2C_GPIO_GROUP_B6D7) {
		sda = GPIO_PB6;
		scl = GPIO_PD7;
		ret = swire_and_or_reg(reg_b85_pin_i2c_spi_out_en,
			~(FLD_B85_PIN_PB6_SPI_EN | FLD_B85_PIN_PD7_SPI_EN),
			FLD_B85_PIN_PB6_I2C_EN | FLD_B85_PIN_PD7_I2C_EN);
	} else if(i2c_pin_group == I2C_GPIO_GROUP_C0C1){
		sda = GPIO_PC0;
		scl = GPIO_PC1;
		ret = ERR_NONE;
	} else if(i2c_pin_group == I2C_GPIO_GROUP_C2C3){
		sda = GPIO_PC2;
		scl = GPIO_PC3;
		ret = ERR_NONE;
	}
	// else return ret;
	if(ret != ERR_NONE) return ret;
	ret = egpio_set_up_down_resistor(sda, PM_PIN_PULLUP_10K);
	if(ret != ERR_NONE) return ret;
	ret = egpio_set_up_down_resistor(scl, PM_PIN_PULLUP_10K);
	if(ret != ERR_NONE) return ret;
	ret = egpio_set_func(sda, AS_I2C);
	if(ret != ERR_NONE) return ret;
	ret = egpio_set_func(scl, AS_I2C);
	if(ret != ERR_NONE) return ret;
	egpio_set_input_en(sda, 1);	//enable sda input
	if(ret != ERR_NONE) return ret;
	return egpio_set_input_en(scl, 1);	//enable scl input
}



// i2c_speed_div: CLOCK_SYS_CLOCK_HZ/(4*I2C_SPEED)
_attribute_ram_code_
int init_ei2c(I2C_GPIO_GroupTypeDef i2c_pin_group, int i2c_speed_div, int clk_stretch) {
	int ret = ERR_FUNC;
	u8 tmp = (u8)i2c_speed_div;
	ret = ei2c_gpio_set(i2c_pin_group); // I2C_GPIO_GROUP_C0C1, I2C_GPIO_GROUP_C2C3, I2C_GPIO_GROUP_B6D7, I2C_GPIO_GROUP_A3A4
	if(ret != ERR_NONE) return ret;
	ret = swire_write_bytes(0x0, &tmp, 1);
	if(ret != ERR_NONE) return ret;
    //Enable master mode, clock stretching
	ret = swire_and_or_reg(0x3, (clk_stretch)? 0xff : ~FLD_I2C_HOLD_MASTER, FLD_I2C_MODE_MASTER);
	if(ret != ERR_NONE) return ret;
	//Enable i2c clock
	ret = swire_and_or_reg(0x63, 0xff, BIT(1));
	if(ret != ERR_NONE) return ret;
    // force PADs act as I2C; i2c and spi share the hardware of IC
	ret = swire_and_or_reg(0x0a, ~FLD_SPI_ENABLE, 0);
	return ret;
}

/* Universal I2C/SMBUS read-write transaction struct */
typedef struct _i2c_utr_t {
	unsigned char mode;  // bit0..6: The byte number of the record for the new START (bit7: =1 - generate STOP/START)
	unsigned char rdlen; // bit0..6: Number of bytes read (bit7: =0 - the last byte read generates NACK, =1 - ACK)
	unsigned char wrdata[1]; // Array, the first byte is the address, then the bytes to write to the bus: i2c_addr_wr, wr_byte1, wr_byte2, wr_byte3, ... wr_byte126
} i2c_utr_t;

/* while(reg_i2c_status & FLD_I2C_CMD_BUSY); */
static int ei2c_busy(void) {
	int ret = ERR_NONE;
	int t = 7;
	u8 tmp;
	do {
		ret = swire_read_bytes(0x02, &tmp, 1);
		if(ret != ERR_NONE)
			break;
		if((tmp & FLD_I2C_CMD_BUSY) == 0)
			break;
		if(t-- == 0) {
			ret = ERR_BUSY;
			break;
		}
	} while(1);
	return ret;
}

/* Universal I2C/SMBUS read-write transaction
 * wrlen = 0..127 !
 * return NAK (=0 - ok) */
int ei2c_utr(void * outdata, i2c_utr_t * tr, int wrlen) {
	int ret;
	u8 * pwrdata = (u8 *) &tr->wrdata;
	u8 * poutdata = (u8 *) outdata;
	u32 cntstart = wrlen - (tr->mode & 0x7f);
	u32 rdlen = tr->rdlen & 0x7f;
	u8 tmp;
//	if ((reg_clk_en0 & FLD_CLK0_I2C_EN)==0)	init_i2c();
//	u8 r = irq_disable();
	tmp = *pwrdata++; //reg_i2c_id: or (wrlen == 0 && rdlen)
	ret = swire_write_bytes(0x01, &tmp, 1);
	if(ret != ERR_NONE) return ret;
	// reg_i2c_ctrl = FLD_I2C_CMD_START | FLD_I2C_CMD_ID;
	tmp = FLD_I2C_CMD_START | FLD_I2C_CMD_ID;
	ret = swire_write_bytes(0x01, &tmp, 1);
	if(ret != ERR_NONE) return ret;
	// while(reg_i2c_status & FLD_I2C_CMD_BUSY);
	ret = ei2c_busy();
	if(ret != ERR_NONE) return ret;

	int ret = reg_i2c_status & FLD_I2C_NAK;
	ret = swire_read_bytes(0x02, &tmp, 1);
	if(tmp & FLD_I2C_NAK) return ERR_READ;
	while(ret == ERR_NONE && wrlen) {
		// write data
		reg_i2c_do = *pwrdata++;
		reg_i2c_ctrl = FLD_I2C_CMD_DO;
		while(reg_i2c_status & FLD_I2C_CMD_BUSY);
		ret = reg_i2c_status & FLD_I2C_NAK;

		if(--wrlen == cntstart && ret == 0) { // + send start & id
			if(tr->mode & 0x80) {
				reg_i2c_ctrl = FLD_I2C_CMD_STOP;
			} else {
				// hw reset I2C
				reg_rst0 = FLD_RST0_I2C;
				reg_rst0 = 0;
			}
			while(reg_i2c_status & FLD_I2C_CMD_BUSY);
			reg_i2c_id = tr->wrdata[0] |  FLD_I2C_WRITE_READ_BIT;
			// start + id
			reg_i2c_ctrl = FLD_I2C_CMD_START | FLD_I2C_CMD_ID;
			while(reg_i2c_status & FLD_I2C_CMD_BUSY);
			ret = reg_i2c_status & FLD_I2C_NAK;
		}
	}
	if(ret == 0) {
		while(rdlen) {
			if(--rdlen == 0 && (tr->rdlen & 0x80) == 0)
				reg_i2c_ctrl = FLD_I2C_CMD_DI | FLD_I2C_CMD_READ_ID | FLD_I2C_CMD_ACK;
			else
				reg_i2c_ctrl = FLD_I2C_CMD_DI | FLD_I2C_CMD_READ_ID;
			while(reg_i2c_status & FLD_I2C_CMD_BUSY);
			*poutdata++ = reg_i2c_di;
		}
	}
	reg_i2c_ctrl = FLD_I2C_CMD_STOP; // launch start/stop cycle
	while(reg_i2c_status & FLD_I2C_CMD_BUSY);
	irq_restore(r);
	return ret;
}





#endif // USE_SWIRE_I2C

