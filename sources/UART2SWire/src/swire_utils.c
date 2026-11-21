/*
 * swire_utils.c
 *
 *  Created on: 19 нояб. 2026 г.
 *      Author: pvvx
 */
#include "common.h"
#include "swire.h"
#include "egpio.h"
#include "swire_utils.h"

/* Swire and-or register */
_attribute_ram_code_
int swire_and_or_reg(unsigned int addr, int and_value, int or_value) {
	int tmp;
	if(swire_read_bytes(addr, (unsigned char *) &tmp, 1) != 1) return ERR_READ;
	tmp &= and_value;
	tmp |= or_value;
	swire_write_bytes(addr, (unsigned char *) &tmp, 1);
	return ERR_NONE;
}

_attribute_ram_code_
static int _swire_busy_ana(void) {
	int ret = ERR_NONE;
	int busy_cnt = 7; // busy count
	unsigned char tmp;
	while(1) {
		if(swire_read_bytes(reg_b85_ana_ctrl, &tmp, 1) != 1) {
			ret = ERR_READ;
			break;
		}
		if((tmp & FLD_ANA_BUSY) == 0) {
			break;
		}
		if(busy_cnt-- <= 0) {
			ret = ERR_BUSY;
			break;
		}
	}
	return ret;
}

/* Swire read analog register */
_attribute_ram_code_
int swire_read_ana(unsigned char addr, unsigned char * pdata, unsigned int size) {
	int ret = ERR_NONE;
	unsigned char tmp[4];
	tmp[0] = addr;	//[0xb8] =  analog register address
	tmp[1] = 0;	//[0xb9] =  analog register data ?

	if (size > 1) { // fifo read?
		// analog fifo read
		tmp[2] = FLD_ANA_START | FLD_ANA_RSV; //[0xba]=0x50 multiple read
		swire_write_bytes(reg_b85_ana_addr, tmp, 3); //[0xb8..0xba] analog register address, data, ctrl
		// swire fifo read
		if(swire_fifo_read(reg_b85_ana_data, pdata, size) != size) {
			ret = ERR_READ;
		}
	} else {
		tmp[2] = FLD_ANA_START;	//[0xba] = BIT(6) analog register ctrl
		swire_write_bytes(reg_b85_ana_addr, tmp, 3); //[0xb8..0xba] analog register address, data, ctrl
		ret = _swire_busy_ana();
		if(ret == ERR_NONE) {
			if(swire_read_bytes(reg_b85_ana_data, pdata, 1) != 1) {
				ret = ERR_READ;
			}
		}
	}
	tmp[0] = 0;				//[0xb9] end of access add by ZQ
	swire_write_bytes(reg_b85_ana_ctrl, tmp, 1); // end of access
	return ret;
}

/* Swire write analog register */
_attribute_ram_code_
int swire_write_ana(unsigned char addr, unsigned char * pdata, unsigned int size){
	int ret = ERR_NONE;
	unsigned char tmp[4];
	tmp[0] = addr;	//[0xb8] analog register address
	if (size > 1) { // fifo write?
		swire_write_bytes(reg_b85_ana_addr, tmp, 1); //[0xb8] analog register address
		tmp[2] = FLD_ANA_START | FLD_ANA_RSV | FLD_ANA_RW;	//[0xba] = 0x70 set multiple write mode
		while(size--) {
			tmp[1] = *pdata++;	//[0xb9] analog register value
			swire_write_bytes(reg_b85_ana_data, &tmp[1], 2); //[0xb9, 0xba] analog register value, ctrl
			ret = _swire_busy_ana();
			if(ret != ERR_NONE)
				break;
		}
	} else {
		tmp[1] = pdata[0];	//[0xb9] analog register value
		tmp[2] = FLD_ANA_START | FLD_ANA_RW;	//[0xba] = BIT(5) | BIT(6) analog read trigger
		swire_write_bytes(reg_b85_ana_addr, tmp, 3); //[0xb8..0xba] analog register address, data, ctrl
		ret = _swire_busy_ana();
	}
	tmp[0] = 0;				//[0xb9] end of access add by ZQ
	swire_write_bytes(reg_b85_ana_ctrl, tmp, 1); // end of access
	return ret;
}

/* Swire and or value analog register */
_attribute_ram_code_
int swire_and_or_ana(u8 addr, int and_value, int or_value) {
	int tmp;
	int ret = swire_read_ana(addr, (unsigned char *) &tmp, 1);
	if(ret == ERR_NONE) {
		tmp &= and_value;
		tmp |= or_value;
		ret = swire_write_ana(addr, (unsigned char *) &tmp, 1);
	}
	return ret;
}
