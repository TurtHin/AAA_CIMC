/************************************************************
 * 版权：2025CIMC Copyright。 
 * 文件：usart0.c
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 版本: Lingyu Meng     2025/3/10     V0.01    original
************************************************************/


/************************* 头文件 *************************/

#include "USART0.h"

/************************* 宏定义 *************************/

/************************ 变量定义 ************************/

uint8_t data_recv = 0;  // 数据
char Serial_RxPacket[100];				//定义接收数据包数组，数据包格式"MSG\r\n"
uint8_t RxState = 0;		//定义表示当前状态机状态的静态变量
uint8_t pRxPacket = 0;	//定义表示当前接收数据位置的静态变量
uint8_t Serial_RxFlag = 0;//接受数据包标志位，需手动清零

/************************ 函数定义 ************************/

int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART0, (uint8_t)ch);
    while(RESET == usart_flag_get(USART0, USART_FLAG_TBE));
    return ch;
}

/************************************************************ 
 * Function :       USART0_Config
 * Comment  :       用于初始化usart0 相关配置
 * Parameter:       null
 * Return   :       null
 * Author   :       Lingyu Meng
 * Date     :       2025-03-10 V0.1 original
************************************************************/
void USART0_Config(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);    // 使能GPIO时钟
    rcu_periph_clock_enable(RCU_USART0);   // 使能串口时钟
	
	gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_9 | GPIO_PIN_10);				//配置端口复用
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_9);  		//端口类型配置为复用
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);  

	gpio_mode_set(GPIOA, GPIO_MODE_INPUT, GPIO_PUPD_NONE, GPIO_PIN_10);  	//端口类型配置为复用	
	gpio_output_options_set(GPIOA, GPIO_MODE_ANALOG, GPIO_OSPEED_50MHZ, GPIO_PIN_10);  


    usart_deinit(USART0);    						// 串口复位
    usart_word_length_set(USART0, USART_WL_8BIT);   // 字长为8位
    usart_stop_bit_set(USART0, USART_STB_1BIT);     // 停止位1位
    usart_parity_config(USART0, USART_PM_NONE);		// 无校验
    usart_baudrate_set(USART0, 115200U);     		// 波特率115200
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);     // 接收使能
	usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);   // 发送使能
	usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_enable(USART0);          							// 串口使能
}


/************************************************************ 
 * Function :       USART0_SendData
 * Comment  :       用usart0发送数据
 * Parameter:       数据指针，数据长度
 * Return   :       null
 * Author   :       Lingyu Meng
 * Date     :       2025-03-14 V0.2 original
************************************************************/
void USART0_SendData(uint16_t *buf,uint16_t len)
 {
     uint16_t t;
     for(t=0;t<len;t++)      
     {           
         while(usart_flag_get(USART0, USART_FLAG_TC) == RESET);  
         usart_data_transmit(USART0,buf[t]);
     }     
     while(usart_flag_get(USART0, USART_FLAG_TC) == RESET);          
}

/************************************************************ 
 * Function :       USART0_IRQHandler
 * Comment  :       串口中断服务函数，用来接收串口数据
 * Parameter:       null
 * Return   :       null
 * Author   :       Lingyu Meng
 * Date     :       2025-03-14 V0.2 original
************************************************************/
void USART0_IRQHandler(void)
{
    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE))
    {			
        data_recv = usart_data_receive(USART0);
        usart_interrupt_flag_clear(USART0, USART_INT_FLAG_RBNE);
        
        // 防止缓冲区溢出
        if(pRxPacket < sizeof(Serial_RxPacket) - 1) {
            process_data(data_recv);
            //Serial_RxFlag = 1; // 标志位在process_data中设置，表示数据包已接收完成
        } else {
            // 缓冲区已满，重置状态
            pRxPacket = 0;
            RxState = 0;
            Serial_RxFlag = 0;
        }
    }    
}

/************************************************************ 
 * Function :       process_data
 * Comment  :       数据为 ‘a’的时候点亮LED2
					数据为'b'的时候关断LED2
					其他数据则直接串口打印出来
 * Parameter:       char型的数据，只支持单字符
 * Return   :       null
 * Author   :       Lingyu Meng
 * Date     :       2025-03-14 V0.2 original
************************************************************/

void process_data(uint8_t data)
{
		/*使用状态机的思路，依次处理数据包的不同部分*/
	
		if (RxState == 0 && Serial_RxFlag == 0)
		{

			if (data  == '\r')			//如果收到第一个包尾
			{
				RxState = 1;			//置下一个状态
			}
			else						//接收到了正常的数据
			{
				Serial_RxPacket[pRxPacket] = data ;		//将数据存入数据包数组的指定位置
				pRxPacket ++;			//数据包的位置自增
			}
			
		}
		/*当前状态为1，接收数据包第二个包尾*/
		else if (RxState == 1)
		{
			if ( data == '\n')			//如果收到第二个包尾
			{
				RxState = 0;			//状态归0
				Serial_RxPacket[pRxPacket] = '\0';			//将收到的字符数据包添加一个字符串结束标志
				Serial_RxFlag = 1;		//接收数据包标志位置1，成功接收一个数据包
			}
		}
		
}

void clear_usart_buffer(void)
{
    while(usart_flag_get(USART0, USART_FLAG_RBNE) != RESET) {
        usart_data_receive(USART0);
    }
}


