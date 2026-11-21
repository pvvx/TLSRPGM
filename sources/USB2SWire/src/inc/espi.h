/*
 * espi.h
 *
 *  Created on: 19 нояб. 2026 г.
 *      Author: pvvx
 */

#ifndef _INC_ESPI_H_
#define _INC_ESPI_H_

/* eSPI pset:
 * u8 bit[0] GPIO group: 0 - A2A3A4D6, 1 - B6B7D2D7
 * u8 bit[0:6] div clock: 0..0x7F,
 * u8 bit[0:1] mode: 0..3,
 * u16 cs_pin: 0 = none - use SPI_CN/CN */
int espi_init(u8 * pset);

/* eSPI write-read*/
int espi_wr_rd(u8 * pwr_data, int wr_len,  u8 * prd_data, int rd_len);


#endif /* _INC_ESPI_H_ */
