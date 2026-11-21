/*
 * swire_utils.h
 *
 *  Created on: 19 нояб. 2026 г.
 *      Author: pvvx
 */

#ifndef _INC_SWIRE_UTILS_H_
#define _INC_SWIRE_UTILS_H_

/* Swire and-or register */
int swire_and_or_reg(unsigned int addr, int and_value, int or_value);

/* Swire read analog register */
int swire_read_ana(unsigned char addr, unsigned char * pdata, unsigned int size);
/* Swire write analog register */
int swire_write_ana(unsigned char addr, unsigned char * pdata, unsigned int size);
/* Swire and or value analog register */
int swire_and_or_ana(unsigned char addr, int and_value, int or_value);


#endif /* _INC_SWIRE_UTILS_H_ */
