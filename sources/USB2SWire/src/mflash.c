#include "common.h"
#include "flash.h"

extern _attribute_ram_code_ void sleep_us (u32 us);

_attribute_ram_code_ static inline void mspi_wait(void){
	while(reg_master_spi_ctrl & FLD_MASTER_SPI_BUSY)
		;
}

_attribute_ram_code_ static inline void mspi_high(void){
	reg_master_spi_ctrl = FLD_MASTER_SPI_CS;
}

_attribute_ram_code_ static inline void mspi_low(void){
	reg_master_spi_ctrl = 0;
}

_attribute_ram_code_ static inline u8 mspi_get(void){
	return reg_master_spi_data;
}

_attribute_ram_code_ static inline void mspi_write(u8 c){
	reg_master_spi_data = c;
}

_attribute_ram_code_ static inline void mspi_ctrl_write(u8 c){
	reg_master_spi_ctrl = c;
}

_attribute_ram_code_ static inline u8 mspi_read(void){
	mspi_write(0);		// dummy, issue clock
	mspi_wait();
	return mspi_get();
}


_attribute_ram_code_ static inline int flash_is_busy(){
	return mspi_read() & 0x01;				//  the busy bit, pls check flash spec
}

_attribute_ram_code_ static void flash_send_cmd(u8 cmd){
	mspi_high();
	sleep_us(1);
	mspi_low();
	mspi_write(cmd);
	mspi_wait();
}

_attribute_ram_code_ static void flash_send_addr(u32 addr){
	mspi_write((u8)(addr>>16));
	mspi_wait();
	mspi_write((u8)(addr>>8));
	mspi_wait();
	mspi_write((u8)(addr));
	mspi_wait();
}

//  make this a asynchorous version
_attribute_ram_code_ static void flash_wait_done()
{
	int i;
	sleep_us(100);
	flash_send_cmd(FLASH_READ_STATUS_CMD);
	for(i = 0; i < 10000000; ++i){
		if(!flash_is_busy()){
			break;
		}
	}
	mspi_high();
}

_attribute_ram_code_ void mflash_erase_all(void){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif

	WATCHDOG_CLEAR;  //in case of watchdog timeout

	flash_send_cmd(FLASH_WRITE_ENABLE_CMD);
	flash_send_cmd(FLASH_CHIP_ERASE_CMD);
	mspi_high();
	flash_wait_done();

#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}

_attribute_ram_code_ void mflash_erase_sector(u32 addr){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif

	WATCHDOG_CLEAR;  //in case of watchdog timeout

	flash_send_cmd(FLASH_WRITE_ENABLE_CMD);
	flash_send_cmd(FLASH_SECT_ERASE_CMD);
	flash_send_addr(addr);
	mspi_high();
	flash_wait_done();

#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}

_attribute_ram_code_ void mflash_write_page(u32 addr, u32 len, u8 *buf){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif
	// important:  buf must not reside at flash, such as constant string.  If that case, pls copy to memory first before write
	flash_send_cmd(FLASH_WRITE_ENABLE_CMD);
	flash_send_cmd(FLASH_WRITE_CMD);
	flash_send_addr(addr);

	u32 i;
	for(i = 0; i < len; ++i){
		mspi_write(buf[i]);		/* write data */
		mspi_wait();
	}
	mspi_high();
	flash_wait_done();

#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}

_attribute_ram_code_ void mflash_read_page(u32 addr, u32 len, u8 *buf){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif
	flash_send_cmd(FLASH_READ_CMD);
	flash_send_addr(addr);
	mspi_write(0x00);		/* dummy,  to issue clock */
	mspi_wait();
	mspi_ctrl_write(0x0a);	/* auto mode */
	mspi_wait();
	/* get data */
	u32 i;
	for(i = 0; i < len; ++i){
		*buf++ = mspi_get();
		mspi_wait();
	}
	mspi_high();

#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}

#if 1
// out 3 bytes: manufacturer, mem_type, cap_id
_attribute_ram_code_ void mflash_get_jedec_id(u8 *p){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif
	flash_send_cmd(FLASH_GET_JEDEC_ID);
	*p++  = mspi_read(); // manufacturer
	*p++  = mspi_read(); // mem_type
	*p  = mspi_read(); // cap_id
	mspi_high();
#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}
#endif

#if USE_FLASH_SERIAL_UID
/**
 * @brief	  Read UID.
 * @param[in] buf   - store UID of flash
 * @return    none.
 */
//_attribute_ram_code_
void mflash_read_uid(unsigned char *buf)
{
	unsigned char j = 0;
	unsigned char r = irq_disable();
	flash_send_cmd(FLASH_GD_PUYA_READ_UID_CMD);
	flash_send_addr(0x00);
	mspi_write(0x00);		/* dummy,  to issue clock */
	mspi_wait();
	mspi_write(0x00);			/* dummy,  to issue clock */
	mspi_wait();
	mspi_ctrl_write(0x0a);		/* auto mode */
	mspi_wait();

	for(j = 0; j < 16; ++j){
		*buf++ = mspi_get();
		mspi_wait();
	}
	mspi_high();
	irq_restore(r);
}
#endif

