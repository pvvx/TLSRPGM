#include "common.h"
#if USE_EXT_FLASH
#include "inc/flash.h"

extern _attribute_ram_code_ void sleep_us (u32 us);

_attribute_ram_code_ static inline void spi_high(void){
	BM_SET(reg_gpio_out(CS_EXT_FLASH), (unsigned char)(CS_EXT_FLASH & 0xff));
}

_attribute_ram_code_ static inline void spi_low(void){
	BM_CLR(reg_gpio_out(CS_EXT_FLASH), (unsigned char)(CS_EXT_FLASH & 0xff));
}

_attribute_ram_code_ static inline u8 spi_get(void){
	return reg_spi_data;
}

_attribute_ram_code_ static inline void spi_write(u8 c){
	reg_spi_data = c;
}

_attribute_ram_code_ static inline void spi_wait(void){
	while(reg_spi_ctrl & FLD_SPI_BUSY);
}

_attribute_ram_code_ static inline void spi_ctrl_write(u8 c){
	reg_spi_ctrl = c;
}

_attribute_ram_code_ static void eflash_send_cmd(u8 cmd){
	spi_high();
	sleep_us(1);
	spi_low();
	spi_write(cmd);
	spi_wait();
}

_attribute_ram_code_ static void eflash_send_addr(u32 addr){
	spi_write((u8)(addr>>16));
	spi_wait();
	spi_write((u8)(addr>>8));
	spi_wait();
	spi_write((u8)(addr));
	spi_wait();
}

//  make this a asynchorous version
_attribute_ram_code_ static void eflash_wait_done()
{
	sleep_us(100);
	eflash_send_cmd(FLASH_READ_STATUS_CMD);
	reg_spi_ctrl |= MASK_VAL(FLD_SPI_RD, 1, FLD_SPI_DATA_OUT_DIS, 1);  //enable read and disable output
	spi_get();
	int i;
	for(i = 0; i < 10000000; ++i){
		spi_wait();
		if(!(spi_get() & 0x01)){ //  the busy bit, pls check flash spec
			break;
		}
	}
	spi_high();
}

_attribute_ram_code_ void eflash_write_page(u32 addr, u32 len, u8 *buf){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif
	BM_CLR(reg_spi_ctrl, BIT(5) | FLD_SPI_DATA_OUT_DIS | FLD_SPI_RD); //enable output, enable write, disabling share mode
	// important:  buf must not reside at flash, such as constant string.  If that case, pls copy to memory first before write
	eflash_send_cmd(FLASH_WRITE_ENABLE_CMD);
	eflash_send_cmd(FLASH_WRITE_CMD);
	eflash_send_addr(addr);

	u32 i;
	for(i = 0; i < len; ++i){
		spi_write(buf[i]);		/* write data */
		spi_wait();
	}
	spi_high();
	eflash_wait_done();

#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}

_attribute_ram_code_ void eflash_read_page(u32 addr, u32 len, u8 *buf){
	u32 i;
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif
	BM_CLR(reg_spi_ctrl, BIT(5) | FLD_SPI_DATA_OUT_DIS | FLD_SPI_RD); //enable output, enable write
	eflash_send_cmd(FLASH_READ_CMD);
	eflash_send_addr(addr);
	reg_spi_ctrl |= MASK_VAL(FLD_SPI_RD, 1, FLD_SPI_DATA_OUT_DIS, 1);  //enable read and disable output
	spi_get();
	spi_write(0x00);		/* dummy,  to issue clock */
	spi_wait();
	spi_ctrl_write(FLD_SPI_MASTER_MODE_EN | FLD_SPI_RD); // 0x0a	/* auto mode */
	spi_wait();
	/* get data */
	for(i = 0; i < len; ++i){
		*buf++ = spi_get();
		spi_wait();
	}
	spi_high();

#if USE_IRQ_SAVE
	irq_restore(r);
#endif
}

#if 1
// out 3 bytes: manufacturer, mem_type, cap_id
_attribute_ram_code_ void eflash_get_jedec_id(u8 *p){
#if USE_IRQ_SAVE
	u8 r = irq_disable();
#endif
	BM_CLR(reg_spi_ctrl, BIT(5) | FLD_SPI_DATA_OUT_DIS | FLD_SPI_RD); //enable output, enable write
	eflash_send_cmd(FLASH_GET_JEDEC_ID);
	reg_spi_ctrl |= MASK_VAL(FLD_SPI_RD, 1, FLD_SPI_DATA_OUT_DIS, 1);  //enable read and disable output
	spi_get();
	spi_wait();
	*p++  = spi_get(); // manufacturer
	spi_wait();
	*p++  = spi_get(); // mem_type
	spi_wait();
	*p  = spi_get(); // cap_id
	spi_high();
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
void eflash_read_uid(unsigned char *buf)
{
	unsigned char j = 0;
	unsigned char r = irq_disable();
	eflash_send_cmd(FLASH_GD_PUYA_READ_UID_CMD);
	eflash_send_addr(0x0);
	spi_write(0x00);		/* dummy,  to issue clock */
	spi_wait();
	spi_write(0x00);			/* dummy,  to issue clock */
	spi_wait();
	spi_ctrl_write(0x0a);		/* auto mode */
	spi_wait();

	for(j = 0; j < 16; ++j){
		*buf++ = spi_get();
		spi_wait();
	}
	spi_high();
	irq_restore(r);
}
#endif

#endif // USE_EXT_FLASH

