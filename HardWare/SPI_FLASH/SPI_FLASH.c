/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：SPI_FLASH.c
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 说明: 外部 SPI Flash (GD25Q40E) 驱动与业务封装
************************************************************/
//GD25Q40E总共有512k字节空间，每页有256字节空间，每扇区有4096（4K）字节空间
//芯片总共有16个扇区，每个扇区有16页，页地址都是24位
//擦除以扇区为单位进行
//写入以页为单位进行


#include "SPI_FLASH.h"

#define WRITE            0x02     /* write to memory instruction */
#define WRSR             0x01     /* write status register instruction */
#define WREN             0x06     /* write enable instruction */

#define READ             0x03     /* read from memory instruction */
#define RDSR             0x05     /* read status register instruction  */
#define RDID             0x9F     /* read identification */
#define SE               0x20     /* sector erase instruction */
#define BE               0xC7     /* bulk erase instruction */

#define WIP_FLAG         0x01     /* write in progress(wip)flag */
#define DUMMY_BYTE       0xA5

/*!
    \brief      initialize SPI0 GPIO and parameter
    \param[in]  none
    \param[out] none
    \retval     none
*/
void spi_flash_init(void)
{
    spi_parameter_struct spi_init_struct;

    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_SPI0);

	
	 /* SPI SCK/MISO/MOSI pin configuration (from Board_Pins.h) */
    gpio_af_set(BOARD_FLASH_SCK_PORT, GPIO_AF_5, BOARD_FLASH_SCK_PIN | BOARD_FLASH_MISO_PIN | BOARD_FLASH_MOSI_PIN);
    gpio_mode_set(BOARD_FLASH_SCK_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, BOARD_FLASH_SCK_PIN | BOARD_FLASH_MISO_PIN | BOARD_FLASH_MOSI_PIN);
    gpio_output_options_set(BOARD_FLASH_SCK_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_25MHZ, BOARD_FLASH_SCK_PIN | BOARD_FLASH_MISO_PIN | BOARD_FLASH_MOSI_PIN);

    /* FLASH_CS(PA15) GPIO pin configuration */
    gpio_mode_set(SPI_FLASH_CS_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, SPI_FLASH_CS_PIN);
    gpio_output_options_set(SPI_FLASH_CS_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, SPI_FLASH_CS_PIN);


    /* chip select invalid*/
    SPI_FLASH_CS_HIGH();

    /* SPI_FLASH_SPI_PERIPH parameter config */
    spi_init_struct.trans_mode           = SPI_TRANSMODE_FULLDUPLEX;
    spi_init_struct.device_mode          = SPI_MASTER;
    spi_init_struct.frame_size           = SPI_FRAMESIZE_8BIT;
    spi_init_struct.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi_init_struct.nss                  = SPI_NSS_SOFT;
    spi_init_struct.prescale             = SPI_PSC_8 ;
    spi_init_struct.endian               = SPI_ENDIAN_MSB;
    spi_init(SPI_FLASH_SPI_PERIPH, &spi_init_struct);

    /* enable SPI_FLASH_SPI_PERIPH */
    spi_enable(SPI_FLASH_SPI_PERIPH);
}

/*!
    \brief      erase the specified flash sector
    \param[in]  sector_addr: address of the sector to erase
    \param[out] none
    \retval     none
*/
void spi_flash_sector_erase(uint32_t sector_addr)
{
    /* send write enable instruction */
    spi_flash_write_enable();

    /* sector erase */
    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();
    /* send sector erase instruction */
    spi_flash_send_byte(SE);
    /* send sector_addr high nibble address byte */
    spi_flash_send_byte((sector_addr & 0xFF0000) >> 16);
    /* send sector_addr medium nibble address byte */
    spi_flash_send_byte((sector_addr & 0xFF00) >> 8);
    /* send sector_addr low nibble address byte */
    spi_flash_send_byte(sector_addr & 0xFF);
    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();

    /* wait the end of flash writing */
    spi_flash_wait_for_write_end();
}

/*!
    \brief      erase the entire flash
    \param[in]  none
    \param[out] none
    \retval     none
*/
void spi_flash_bulk_erase(void)
{
    /* send write enable instruction */
    spi_flash_write_enable();

    /* bulk erase */
    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();
    /* send bulk erase instruction  */
    spi_flash_send_byte(BE);
    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();

    /* wait the end of flash writing */
    spi_flash_wait_for_write_end();
}

/*!
    \brief      write more than one byte to the flash
    \param[in]  pbuffer: pointer to the buffer
    \param[in]  write_addr: flash's internal address to write
    \param[in]  num_byte_to_write: number of bytes to write to the flash
    \param[out] none
    \retval     none
*/
void spi_flash_page_write(uint8_t* pbuffer, uint32_t write_addr, uint16_t num_byte_to_write)
{
    /* enable the write access to the flash */
    spi_flash_write_enable();

    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();

    /* send "write to memory" instruction */
    spi_flash_send_byte(WRITE);
    /* send write_addr high nibble address byte to write to */
    spi_flash_send_byte((write_addr & 0xFF0000) >> 16);
    /* send write_addr medium nibble address byte to write to */
    spi_flash_send_byte((write_addr & 0xFF00) >> 8);
    /* send write_addr low nibble address byte to write to */
    spi_flash_send_byte(write_addr & 0xFF);

    /* while there is data to be written on the flash */
    while(num_byte_to_write--){
        /* send the current byte */
        spi_flash_send_byte(*pbuffer);
        /* point on the next byte to be written */
        pbuffer++;
    }

    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();

    /* wait the end of flash writing */
    spi_flash_wait_for_write_end();
}

/*!
    \brief      write block of data to the flash
    \param[in]  pbuffer: pointer to the buffer
    \param[in]  write_addr: flash's internal address to write
    \param[in]  num_byte_to_write: number of bytes to write to the flash
    \param[out] none
    \retval     none
*/


void spi_flash_buffer_write(uint8_t* pbuffer, uint32_t write_addr, uint16_t num_byte_to_write)
{
    uint8_t num_of_page = 0, num_of_single = 0, addr = 0, count = 0, temp = 0;

    addr          = write_addr % SPI_FLASH_PAGE_SIZE;
    count         = SPI_FLASH_PAGE_SIZE - addr;
    num_of_page   = num_byte_to_write / SPI_FLASH_PAGE_SIZE;
    num_of_single = num_byte_to_write % SPI_FLASH_PAGE_SIZE;

     /* write_addr is SPI_FLASH_PAGE_SIZE aligned  */
    if(0 == addr){
        /* num_byte_to_write < SPI_FLASH_PAGE_SIZE */
        if(0 == num_of_page)
            spi_flash_page_write(pbuffer,write_addr,num_byte_to_write);
        /* num_byte_to_write > SPI_FLASH_PAGE_SIZE */
        else{
            while(num_of_page--){
                spi_flash_page_write(pbuffer,write_addr,SPI_FLASH_PAGE_SIZE);
                write_addr += SPI_FLASH_PAGE_SIZE;
                pbuffer += SPI_FLASH_PAGE_SIZE;
            }
            spi_flash_page_write(pbuffer,write_addr,num_of_single);
        }
    }else{
        /* write_addr is not SPI_FLASH_PAGE_SIZE aligned  */
        if(0 == num_of_page){
            /* (num_byte_to_write + write_addr) > SPI_FLASH_PAGE_SIZE */
            if(num_of_single > count){
                temp = num_of_single - count;
                spi_flash_page_write(pbuffer,write_addr,count);
                write_addr += count;
                pbuffer += count;
                spi_flash_page_write(pbuffer,write_addr,temp);
            }else
                spi_flash_page_write(pbuffer,write_addr,num_byte_to_write);
        }else{
            /* num_byte_to_write > SPI_FLASH_PAGE_SIZE */
            num_byte_to_write -= count;
            num_of_page = num_byte_to_write / SPI_FLASH_PAGE_SIZE;
            num_of_single = num_byte_to_write % SPI_FLASH_PAGE_SIZE;

            spi_flash_page_write(pbuffer,write_addr, count);
            write_addr += count;
            pbuffer += count;

            while(num_of_page--){
                spi_flash_page_write(pbuffer,write_addr,SPI_FLASH_PAGE_SIZE);
                write_addr += SPI_FLASH_PAGE_SIZE;
                pbuffer += SPI_FLASH_PAGE_SIZE;
            }

            if(0 != num_of_single)
                spi_flash_page_write(pbuffer,write_addr,num_of_single);
        }
    }
}

/*!
    \brief      read a block of data from the flash
    \param[in]  pbuffer: pointer to the buffer that receives the data read from the flash
    \param[in]  read_addr: flash's internal address to read from
    \param[in]  num_byte_to_read: number of bytes to read from the flash
    \param[out] none
    \retval     none
*/
void spi_flash_buffer_read(uint8_t* pbuffer, uint32_t read_addr, uint16_t num_byte_to_read)
{
    /* select the flash: chip slect low */
    SPI_FLASH_CS_LOW();

    /* send "read from memory " instruction */
    spi_flash_send_byte(READ);

    /* send read_addr high nibble address byte to read from */
    spi_flash_send_byte((read_addr & 0xFF0000) >> 16);
    /* send read_addr medium nibble address byte to read from */
    spi_flash_send_byte((read_addr& 0xFF00) >> 8);
    /* send read_addr low nibble address byte to read from */
    spi_flash_send_byte(read_addr & 0xFF);

    /* while there is data to be read */
    while(num_byte_to_read--){
        /* read a byte from the flash */
        *pbuffer = spi_flash_send_byte(DUMMY_BYTE);
        /* point to the next location where the byte read will be saved */
        pbuffer++;
    }

    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();
}

/*!
    \brief      read flash identification
    \param[in]  none
    \param[out] none
    \retval     flash identification
*/
uint32_t spi_flash_read_id(void)
{
    uint32_t temp = 0, temp0 = 0, temp1 = 0, temp2 = 0;

    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();

    /* send "RDID " instruction */
    spi_flash_send_byte(0x9F);

    /* read a byte from the flash */
    temp0 = spi_flash_send_byte(DUMMY_BYTE);

    /* read a byte from the flash */
    temp1 = spi_flash_send_byte(DUMMY_BYTE);

    /* read a byte from the flash */
    temp2 = spi_flash_send_byte(DUMMY_BYTE);

    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();

    temp = (temp0 << 16) | (temp1 << 8) | temp2;

    return temp;
}

/*!
    \brief      initiate a read data byte (read) sequence from the flash
    \param[in]  read_addr: flash's internal address to read from
    \param[out] none
    \retval     none
*/
void spi_flash_start_read_sequence(uint32_t read_addr)
{
    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();

    /* send "read from memory " instruction */
    spi_flash_send_byte(READ);

    /* send the 24-bit address of the address to read from */
    /* send read_addr high nibble address byte */
    spi_flash_send_byte((read_addr & 0xFF0000) >> 16);
    /* send read_addr medium nibble address byte */
    spi_flash_send_byte((read_addr& 0xFF00) >> 8);
    /* send read_addr low nibble address byte */
    spi_flash_send_byte(read_addr & 0xFF);
}

/*!
    \brief      read a byte from the SPI flash
    \param[in]  none
    \param[out] none
    \retval     byte read from the SPI flash
*/
uint8_t spi_flash_read_byte(void)
{
    return(spi_flash_send_byte(DUMMY_BYTE));
}

/*!
    \brief      send a byte through the SPI interface and return the byte received from the SPI bus
    \param[in]  byte: byte to send
    \param[out] none
    \retval     the value of the received byte
*/
uint8_t spi_flash_send_byte(uint8_t byte)
{
    /* loop while data register in not emplty */
    while (RESET == spi_i2s_flag_get(SPI_FLASH_SPI_PERIPH,SPI_FLAG_TBE));

    /* send byte through the SPI_FLASH_SPI_PERIPH peripheral */
    spi_i2s_data_transmit(SPI_FLASH_SPI_PERIPH,byte);

    /* wait to receive a byte */
    while(RESET == spi_i2s_flag_get(SPI_FLASH_SPI_PERIPH,SPI_FLAG_RBNE));

    /* return the byte read from the SPI bus */
    return(spi_i2s_data_receive(SPI_FLASH_SPI_PERIPH));
}

/*!
    \brief      send a half word through the SPI interface and return the half word received from the SPI bus
    \param[in]  half_word: half word to send
    \param[out] none
    \retval     the value of the received byte
*/
uint16_t spi_flash_send_halfword(uint16_t half_word)
{
    /* loop while data register in not emplty */
    while(RESET == spi_i2s_flag_get(SPI_FLASH_SPI_PERIPH,SPI_FLAG_TBE));

    /* send half word through the SPI_FLASH_SPI_PERIPH peripheral */
    spi_i2s_data_transmit(SPI_FLASH_SPI_PERIPH,half_word);

    /* wait to receive a half word */
    while(RESET == spi_i2s_flag_get(SPI_FLASH_SPI_PERIPH,SPI_FLAG_RBNE));

    /* return the half word read from the SPI bus */
    return spi_i2s_data_receive(SPI_FLASH_SPI_PERIPH);
}

/*!
    \brief      enable the write access to the flash
    \param[in]  none
    \param[out] none
    \retval     none
*/
void spi_flash_write_enable(void)
{
    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();

    /* send "write enable" instruction */
    spi_flash_send_byte(WREN);

    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();
}

/*!
    \brief      poll the status of the write in progress(wip) flag in the flash's status register
    \param[in]  none
    \param[out] none
    \retval     none
*/
void spi_flash_wait_for_write_end(void)
{
    uint8_t flash_status = 0;

    /* select the flash: chip select low */
    SPI_FLASH_CS_LOW();

    /* send "read status register" instruction */
    spi_flash_send_byte(RDSR);

    /* loop as long as the memory is busy with a write cycle */
    do{
        /* send a dummy byte to generate the clock needed by the flash
        and put the value of the status register in flash_status variable */
        flash_status = spi_flash_send_byte(DUMMY_BYTE);
    }while((flash_status & WIP_FLAG) == SET);

    /* deselect the flash: chip select high */
    SPI_FLASH_CS_HIGH();
}



//调用此函数必须先使用扇区擦除函数：spi_flash_sector_erase
/**
  * brief  将float变量写入外部Flash
  * param  addr: 写入的起始地址 (必须4字节对齐)
  * param  value: 要写入的float值
  * retval 写入是否成功 (0:成功, -1:失败)
  */
int flash_write_float(uint32_t addr, float value)
{
    // 检查地址是否4字节对齐
    if(addr % 4 != 0) {
        return -1;  // 地址未对齐
    }

    // 将float转换为字节数组
    uint8_t data[4];
    *(float*)data = value;

    // 写入Flash (每次写入1个float/4字节)
    spi_flash_buffer_write(data, addr, 4);
    
    return 0;  // 写入成功
}

/**
  * brief  从外部Flash读取float变量
  * param  addr: 读取的起始地址 (必须4字节对齐)
  * retval 读取到的float值
  */
float flash_read_float(uint32_t addr)
{
    // 检查地址是否4字节对齐
    if(addr % 4 != 0) {
		return 0.0f / 0.0f;  // 返回NaN表示错误
    }

    // 从Flash读取4字节数据
    uint8_t data[4];
    spi_flash_buffer_read(data, addr, 4);
    
    // 将字节数组转换为float
    return *(float*)data;
}

//向flash第二扇区内写入uint32_t
//保存队伍编号
void write_uint32_to_flash(uint32_t value) {
    uint32_t write_addr = 0x1000; // 从扇区起始位置写入
    
    // 1. 必须擦除整个扇区 (Flash只能写0, 不能写1)
    spi_flash_sector_erase(write_addr);
    
    // 2. 准备数据 (转换为字节数组)
    uint8_t data[4];
    data[0] = (value >> 0) & 0xFF;   // 低字节 (LSB)
    data[1] = (value >> 8) & 0xFF;
    data[2] = (value >> 16) & 0xFF;
    data[3] = (value >> 24) & 0xFF;  // 高字节 (MSB)
    
    spi_flash_buffer_write(data, write_addr, sizeof(data));
}

uint32_t read_uint32_from_flash(void)
{
    uint8_t read_buf[4];
    uint32_t read_value = 0;
    
    // 从第二扇区起始地址读取4字节
    spi_flash_buffer_read(read_buf, 0x1000, sizeof(read_buf));
    
    // 组合为32位整数 (小端模式)
    // 注意: 根据写入时的字节顺序组合
    read_value = (uint32_t)read_buf[0]        |  // LSB (最低有效字节)
                 ((uint32_t)read_buf[1] << 8)  |
                 ((uint32_t)read_buf[2] << 16) |
                 ((uint32_t)read_buf[3] << 24); // MSB (最高有效字节)
    
    return read_value;
}


void write_count_sample_to_flash(uint8_t value) {
    uint32_t write_addr = 0x2000; // 从扇区起始位置写入
    
    // 1. 必须擦除整个扇区 (Flash只能写0, 不能写1)
    spi_flash_sector_erase(write_addr);
    
    // 2. 准备数据 (转换为字节数组)
    uint8_t data[1];
    data[0] = (value) & 0xFF;
    spi_flash_buffer_write(data, write_addr, sizeof(data));
}

void write_over_limit_to_flash(uint8_t value) {
    uint32_t write_addr = 0x3000; // 从扇区起始位置写入
    
    // 1. 必须擦除整个扇区 (Flash只能写0, 不能写1)
    spi_flash_sector_erase(write_addr);
    
    // 2. 准备数据 (转换为字节数组)
    uint8_t data[1];
    data[0] = (value) & 0xFF;
    spi_flash_buffer_write(data, write_addr, sizeof(data));
}

void write_hide_to_flash(uint8_t value) {
    uint32_t write_addr = 0x4000; // 从扇区起始位置写入
    
    // 1. 必须擦除整个扇区 (Flash只能写0, 不能写1)
    spi_flash_sector_erase(write_addr);
    
    // 2. 准备数据 (转换为字节数组)
    uint8_t data[1];
    data[0] = (value) & 0xFF;
    spi_flash_buffer_write(data, write_addr, sizeof(data));
}

uint8_t read_count_sample_from_flash(void)
{
    uint8_t read_buf[1];
    uint32_t read_value = 0;
    
    // 从第二扇区起始地址读取4字节
    spi_flash_buffer_read(read_buf, 0x2000, sizeof(read_buf));
    
    // 组合为32位整数 (小端模式)
    // 注意: 根据写入时的字节顺序组合
    read_value = (uint8_t)read_buf[0];
    
    return read_value;
}

uint8_t read_over_limit_from_flash(void)
{
    uint8_t read_buf[1];
    uint32_t read_value = 0;
    
    // 从第二扇区起始地址读取4字节
    spi_flash_buffer_read(read_buf, 0x3000, sizeof(read_buf));
    
    // 组合为32位整数 (小端模式)
    // 注意: 根据写入时的字节顺序组合
    read_value = (uint8_t)read_buf[0];
    
    return read_value;
}

uint8_t read_hide_from_flash(void)
{
    uint8_t read_buf[1];
    uint32_t read_value = 0;
    
    // 从第二扇区起始地址读取4字节
    spi_flash_buffer_read(read_buf, 0x4000, sizeof(read_buf));
    
    // 组合为32位整数 (小端模式)
    // 注意: 根据写入时的字节顺序组合
    read_value = (uint8_t)read_buf[0];
    
    return read_value;
}






	






