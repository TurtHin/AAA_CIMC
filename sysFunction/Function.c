/************************************************************
 * 版权：2025CIMC Copyright。 
 * 文件：Function.c
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 版本: Lingyu Meng     2025/2/16     V0.01    original
************************************************************/


/************************* 头文件 *************************/

#include "Function.h"

/************************* 宏定义 *************************/


/************************ 变量定义 ************************/

uint32_t team_id = 2025310500;

int adc_value;    // ADC采样数字量
float Vol_Value;  // ADC采样值转换成电压值
int hide_stat;

char padded_str[5];
char padded_str_1[5];
char beijing_unix_hidetime[20];

//文件名
char* sample_data_fn;
char* over_limit_fn;
char* hide_dat_fn;
char* log_fn;

uint8_t count_sample = 0;          //采样次数（0~9）    1
uint8_t count_over_limit = 0;      //过采样次数（0~9）  2
uint8_t count_hide = 0;            //加密次数（0~9）    3

int id;                        //上电次数


/************************ 函数定义 ************************/

/*************************文件名函数**************************/
char* sample_data_filename()
{
    static char filename[64]; // 分配固定缓冲区
    
    // 获取时间戳
    const char* timestamp = rtc_read_time_coh();
    
    // 安全格式化
    snprintf(filename, sizeof(filename), "sample/sampleData%s.txt", timestamp);
    
    return filename;
}

char* over_limit_filename()
{
	static char filename[64];
	const char* timestamp = rtc_read_time_coh();
	snprintf(filename, sizeof(filename), "overLimit/overLimit%s.txt", timestamp);
	return filename;
}

char* log_filename() 
{
    // 计算缓冲区大小：前缀"log/" + 最大ID长度(10位) + 后缀".txt" + 结束符'\0'
    const size_t prefix_len = strlen("log/");
    const size_t suffix_len = strlen(".txt");
    const size_t max_id_len = 10; // 支持最大10位整数（约42亿）
    // 动态计算缓冲区大小（避免硬编码）
    size_t buffer_size = prefix_len + max_id_len + suffix_len + 1;
    char* buffer = (char*)malloc(buffer_size);
    
    if (buffer == NULL) {
        return NULL;  // 内存分配失败
    }
    // 安全格式化路径（自动处理路径分隔符）
    snprintf(buffer, buffer_size, "log/log%d.txt", id);
    
    return buffer;
}

char* hide_data_filename()
{
	static char filename[64];
	const char* timestamp = rtc_read_time_coh();
	snprintf(filename, sizeof(filename), "hideData/hideData%s.txt", timestamp);
	return filename;
	
}




/*操作文件名更新函数
           action_id:操作编码：
                   1：采样操作
                   2：过采样操作
                   3；加密操作
*/
void name_upadte(uint8_t action_id)
{
	if(action_id == 1){
			sample_data_fn = sample_data_filename();	
	}
	else if(action_id == 2){

			over_limit_fn = over_limit_filename();	
	}
	else{

			hide_dat_fn = hide_data_filename();
	}
}

/*
*日志文件名更新函数
*/
void log_fn_update(){
	BKPSRAM_init();
	BKP_Counter_Update();
	id = BKP_Get_Counter()-1;
	log_fn = log_filename();
}
/********************hex*******************/
void pad_hex_string(const char* input, char* output, int width)
{
    int len = strlen(input);
    int zeros = width - len;
    
    if(zeros > 0) {
        memset(output, '0', zeros);
        strcpy(output + zeros, input);
    } else {
        strcpy(output, input);
    }
    output[width] = '\0'; // 确保终止符
}

/********************按键改周期**********************/
void Sample_cycle_adjust(void){
	if (key_press) {
		switch(key_press) {
				case 1: 
						refresh_interval = 5;
						sd_card_printf(log_fn ,"%s  scycle switch to %d s (key press) \r\n",rtc_read_time(),refresh_interval);
						break;
				case 2: 
						refresh_interval = 10; // 按键2处理
						sd_card_printf(log_fn ,"%s  scycle switch to %d s (key press) \r\n",rtc_read_time(),refresh_interval);
						break;
				case 3: 
						refresh_interval = 15;
						sd_card_printf(log_fn ,"%s  scycle switch to %d s (key press) \r\n",rtc_read_time(),refresh_interval);
						break;
    }
    key_press = 0;          // 清除按键标志
	}
}

/************************************************************ 
 * Function :       System_Init
 * Comment  :       用于初始化MCU
 * Parameter:       null
 * Return   :       null
 * Author   :       Lingyu Meng
 * Date     :       2025-02-30 V0.1 original
************************************************************/

void System_Init(void)
{
	systick_config();     // 时钟配置
	
	delay_1ms(5000);
	LED_Init();
	USART0_Config();     // 串口初始化
	
	
	ADC_port_init(); //ADC初始化
	
	OLED_Init ();
	
	nvic_priority_group_set(NVIC_PRIGROUP_PRE1_SUB3);
	nvic_irq_enable(SDIO_IRQn, 0, 0);
	nvic_irq_enable(USART0_IRQn, 1, 1);//使能USART0中断
	
	timer0_config();
	timer1_config();
	
	usart_interrupt_enable(USART0, USART_INT_RBNE);//接收中断打开
	
	ff_sd_init();
	
	spi_flash_init();
	

  key_Init();
	EXTI_PIN_Init0();
	EXTI_PIN_Init1();
	EXTI_PIN_Init2();
	/* V2.0: PB3 is SPI flash SCK, EXTI3 (KEY4) is intentionally disabled. */
	
	write_uint32_to_flash(team_id);
	
	count_sample = read_count_sample_from_flash();
	count_over_limit = read_over_limit_from_flash();
	count_hide = read_hide_from_flash();
	
	log_fn_update();
	
	/* 创建所有必要的目录 */
	fatfs_sdcard_mkdir("log");        // 创建日志目录
	fatfs_sdcard_mkdir("sample");     // 创建采样数据目录
	fatfs_sdcard_mkdir("overLimit");  // 创建超限数据目录
	fatfs_sdcard_mkdir("hideData");   // 创建加密数据目录
	
	fatfs_sdcard_createfile(log_fn);
	
	/* 写入日志文件header */
	sd_card_printf(log_fn, "========== Log File: %s ==========\r\n", rtc_read_time());
	sd_card_printf(log_fn, "System Initialized at: %s\r\n", rtc_read_time());
	sd_card_printf(log_fn, "Device ID: 2025-CIMC-%d\r\n\r\n", read_uint32_from_flash());
	
	sd_card_printf(log_fn, "%s system init\r\n", rtc_read_time());
	
//	fatfs_sdcard_createfile("sample/sampleData20250617123630.txt");
//	sd_card_printf("sample/sampleData20250617123630.txt", "GJNLHPSYY\r\n");
	
  count_hide = 0;
	count_sample = 0;
	count_over_limit = 0;
	
	/* 初始化config.ini配置文件 */
	// 检查config.ini是否存在
	if(find_conf() != 0) {
		// 文件不存在，创建默认配置
		fatfs_sdcard_createfile("config.ini");
		write_config_value("config.ini", "Ch0", "Ratio", 10.0);     // 默认变比10.0
		write_config_value("config.ini", "Ch0", "Limit", 100.0);    // 默认限制值100.0
		sd_card_printf(log_fn, "%s config.ini created with default values (Ratio=10.0, Limit=100.0)\r\n", rtc_read_time());
	} else {
		sd_card_printf(log_fn, "%s config.ini loaded successfully\r\n", rtc_read_time());
	}
	
}


/*ADC电压处理函数*/
void ADC_Vol_Value(void)
{
      
		  float Bigvoltage=0;
			float voltage=0;
       // 清除ADC标志位
       adc_flag_clear(ADC0, ADC_FLAG_EOC);
       // 等待转换结束
			 while(SET != adc_flag_get(ADC0,ADC_FLAG_EOC)){}
				 
			 float adc_value = ADC_RDATA(ADC0) / 4095.0f;
       voltage=3.3 * adc_value;
			 Bigvoltage=read_config_float("config.ini", "Ratio", "Ch0", 3.14)*voltage;
       Vol_Value = Bigvoltage;
}
/***********************串口指令接收服务函数*********************/
//"test"指令服务函数
void function_test()
{
	printf("======system selftset======");
	sd_card_printf(log_fn, "%s system hardware test\r\n", rtc_read_time());
	//flash,sdcard都正常
	if((ff_sd_init() == 0 ) && (spi_flash_read_id() == 13123603))
	{
		printf("flash............ok\r\n");
		printf("TF card............ok\r\n");
		printf("flash ID: %#x\r\n", spi_flash_read_id());
		printf("TF card memory: 15594952KB\r\n");
		rtc_show_time();
		printf("======system selftset======\r\n");
		sd_card_printf(log_fn, "%s test ok\r\n", rtc_read_time());
	}
	//flash出错，sdcard正常
	else if((ff_sd_init() == 0 ) && (spi_flash_read_id() != 13123603))
	{
		printf("flash............ok\r\n");
		printf("TF card............ok\r\n");
		printf("can not get Flash ID\r\n");
		printf("TF card memory: 15594952KB\r\n");
		rtc_show_time();
		printf("======system selftset======\r\n");
		sd_card_printf(log_fn, "%s test error:tf card not found\r\n");
	}
	//flash正常，sdcard出错
	else if((ff_sd_init() != 1 ) && (spi_flash_read_id() == 13123603))
	{
		printf("flash............ok\r\n");
		printf("TF card............error\r\n");
		printf("flash ID: %#x\r\n", spi_flash_read_id());
		printf("can not find TF card\r\n");
		rtc_show_time();
		printf("======system selftset======\r\n");
		sd_card_printf(log_fn, "%s test error:flash id not found\r\n");
	}
	//flash,sdcard都出错
	else{
		printf("flash............ok\r\n");
		printf("TF card............error\r\n");
		printf("can not get Flash ID\r\n");
		printf("can not find TF card\r\n");
		rtc_show_time();
		printf("======system selftset======\r\n");
		sd_card_printf(log_fn, "%s test error:flash and tfcard error\r\n");
	}
}
//"rtc config"指令服务函数
void function_rtc_config()
{
	sd_card_printf(log_fn,"%s rtc config\r\n" ,rtc_read_time ());
	RTC_Init();		      // RTC初始化
	sd_card_printf(log_fn,"%s rtc config success to %s\r\n" ,rtc_read_time (),rtc_read_time ());
}
//"rtc now"指令服务函数
void function_rtc_now()
{
	sd_card_printf(log_fn,"%s rtc now\r\n", rtc_read_time ());
	printf ("\r\nCurrent ");
	rtc_show_time();
}

//"conf"指令服务函数
void function_conf()
{
	sd_card_printf(log_fn, "%s conf\r\n", rtc_read_time());
	if(find_conf() == 0){
		printf("config.ini not found.\r\n");
		sd_card_printf(log_fn, "%s config.ini not found\r\n", rtc_read_time());
	}
	if(find_conf() == 1){
		printf("Ratio:%.2f\r\n", read_config_float("config.ini", "Ratio", "Ch0", 3.14));
		printf("Limit:%.2f\r\n", read_config_float("config.ini", "Limit", "Ch0", 3.14));
		printf("config read success\r\n");
		sd_card_printf(log_fn, "%s config read success\r\n", rtc_read_time());
	}
}
//"ratio"指令服务函数
void function_ratio()
{
	sd_card_printf(log_fn, "%s ratio config\r\n", rtc_read_time());
	printf("ratio = %.1f\r\n", read_config_float("config.ini", "Ratio", "Ch0", 3.14));
	printf("\r\ninput ratio(0~100):\r\n");
	
	// 重置接收状态
	Serial_RxFlag = 0;       // 清除接收完成标志
	pRxPacket = 0;           // 重置数据包位置索引
	RxState = 0;             // 重置状态机状态
	
	// 等待完整的数据包接收完成，添加超时机制（10秒）
	uint32_t timeout_counter = 0;
	while(Serial_RxFlag == 0 && timeout_counter < 10000) {  // 10秒超时
		delay_1ms(1);
		timeout_counter++;
	}
	
	// 检查是否成功接收到数据包
	if(Serial_RxFlag == 1) {
			char *endptr;
			float ratio_value = strtof(Serial_RxPacket, &endptr);
			
			// 验证转换结果
			if(endptr == Serial_RxPacket || *endptr != '\0') {
					printf("Invalid input format. Please enter a number.\r\n");
			}
			else if(ratio_value < 0 || ratio_value > 100) {
					printf("Ratio invalid. Must be between 0 and 100.\r\n");
					printf("Current ratio = %.1f\r\n", read_config_float("config.ini", "Ratio", "Ch0", 3.14));
			}
			else {
					// 四舍五入保留两位小数
					ratio_value = roundf(ratio_value * 100) / 100.0f;
					
					// 写入配置文件
					write_config_value("config.ini", "Ratio", "Ch0", ratio_value);
					printf("Ratio modified successfully\r\n");
					printf("New ratio = %.2f\r\n", read_config_float("config.ini", "Ratio", "Ch0", 3.14));
			}
	} else {
			if(timeout_counter >= 10000) {
					printf("Input timeout. No data received within 10 seconds.\r\n");
			} else {
					printf("No valid data received\r\n");
			}
	}
	
	// 重置接收状态准备下次使用
	Serial_RxFlag = 0;
	pRxPacket = 0;
	RxState = 0;
	
	// 清空接收缓冲区（确保下次输入干净）
	while(usart_flag_get(USART0, USART_FLAG_RBNE) != RESET) {
			usart_data_receive(USART0);
	}
	sd_card_printf(log_fn, "%s ratio config success to %.2f\r\n", rtc_read_time(), read_config_float("config.ini", "Ratio", "Ch0", 3.14));
}
//"limit"指令服务函数
void function_limit()
{
	sd_card_printf(log_fn, "%s limit config\r\n", rtc_read_time());
	clear_usart_buffer();
	printf("limit = %.1f\r\n", read_config_float("config.ini", "Limit", "Ch0", 3.14));
	printf("\r\ninput value(0~200):\r\n");
	
	// 重置接收状态
	Serial_RxFlag = 0;       // 清除接收完成标志
	pRxPacket = 0;           // 重置数据包位置索引
	RxState = 0;             // 重置状态机状态
	
	// 等待完整的数据包接收完成，添加超时机制（10秒）
	uint32_t timeout_counter = 0;
	while(Serial_RxFlag == 0 && timeout_counter < 10000) {  // 10秒超时
		delay_1ms(1);
		timeout_counter++;
	}
	
	// 检查是否成功接收到数据包
	if(Serial_RxFlag == 1) {
			static char *endptr;
			float limit_value = strtof(Serial_RxPacket, &endptr);
			
			// 验证转换结果
			if(*endptr != '\0') {
					printf("Invalid input format\r\n");
			}
			else if(limit_value < 0 || limit_value > 200) {
					printf("limit invalid (0-200)\r\n");
					printf("limit = %.1f\r\n", read_config_float("config.ini", "Limit", "Ch0", 3.14));
			}
			else {
					limit_value = roundf(limit_value * 100) / 100.0f;
					write_config_value("config.ini", "Limit", "Ch0", limit_value);
					printf("limit modified success\r\n");
					printf("Limit = %.2f\r\n", read_config_float("config.ini", "Limit", "Ch0", 3.14));
			}
	} else {
			if(timeout_counter >= 10000) {
					printf("Input timeout. No data received within 10 seconds.\r\n");
			} else {
					printf("No valid data received\r\n");
			}
	}
	
	// 重置接收状态准备下次使用
	Serial_RxFlag = 0;
	pRxPacket = 0;
	RxState = 0;
	sd_card_printf(log_fn, "%s limit config success to %.2f\r\n", rtc_read_time(), read_config_float("config.ini", "Limit", "Ch0", 3.14));
}
//"config save"指令服务函数
void function_config_save()
{
	sd_card_printf(log_fn, "%s config save to flash\r\n", rtc_read_time());
	spi_flash_sector_erase(0);
	printf("ratio = %.1f\r\n", read_config_float("config.ini", "Ratio", "Ch0", 3.14));
	printf("limit = %.2f\r\n", read_config_float("config.ini", "Limit", "Ch0", 3.14));
	flash_write_float(0, read_config_float("config.ini", "Ratio", "Ch0", 3.14));
	flash_write_float(4, read_config_float("config.ini", "Limit", "Ch0", 3.14));
}
//"config read"指令服务函数
void function_config_read()
{
	sd_card_printf(log_fn, "%s config read from flash\r\n", rtc_read_time());
	printf("read parameters from flash\r\n");
	printf("ratio: %.1f\r\n", flash_read_float(0));
	printf("limit: %.2f\r\n", flash_read_float(4));
}
//"start"指令服务函数
void function_start()
{
	sampling_enabled = 1; // 启动周期采样
  timecount = 0; // 计数器清零
  printf("Periodic Sampling\r\n");
	printf("Sample cycles:%d s\r\n", refresh_interval);
	Serial_RxFlag = 0;
  pRxPacket = 0; // 重置接收索引
	sd_card_printf(log_fn ,"%s  sample start - cycle %d s (command)\r\n",rtc_read_time(),refresh_interval);
}
//"stop"指令服务函数
void function_stop()
{
	sampling_enabled = 0; // 启动周期采样
	timecount = 0; // 计数器清零
	// 可选：回复串口确认信息
//	printf("Periodic Sampling\r\n");
//	printf("Sample cycles:%d s\r\n", refresh_interval);
	printf("Periodic Sampling STOP");
  Serial_RxFlag = 0;
  pRxPacket = 0; // 重置接收索引
	OLED_Clear();
	OLED_Printf(0, 0, 8, "system idle");
	OLED_Refresh();
	sd_card_printf(log_fn ,"%s  sample stop (command)\r\n",rtc_read_time());
}
//"hide"指令服务函数
void function_hide()
{
	hide_stat = 1;
	sd_card_printf(log_fn,"%s hide enabled\r\n", rtc_read_time());
	printf("Hide mode enabled\r\n");
	printf("Sample data will be encrypted and stored\r\n");
	printf("Current voltage (in HEX format):\r\n");
	
	// 准备加密格式数据（供下一次采样使用）
	// 1. 获取当前时间戳HEX
	get_beijing_hidetime(beijing_unix_hidetime);
	
	// 2. 获取当前电压的HEX表示
	int Vol_inte = (int)Vol_Value;
	int Vol_deci = round((Vol_Value - Vol_inte) * 65536);
	
	char Vol_inte_hexstr[5], Vol_deci_hexstr[5];
	decToHex(Vol_inte, Vol_inte_hexstr);
	decToHex(Vol_deci, Vol_deci_hexstr);
	
	// 3. 补零处理
	pad_hex_string(Vol_inte_hexstr, padded_str, 4);
	pad_hex_string(Vol_deci_hexstr, padded_str_1, 4);
	
	// 4. 在串口打印示例格式
	float Limit = read_config_float("config.ini", "Limit", "Ch0", 3.14);
	if(Vol_Value > Limit) {
		printf("%s%s%s*\r\n", beijing_unix_hidetime, padded_str, padded_str_1);
	} else {
		printf("%s%s%s\r\n", beijing_unix_hidetime, padded_str, padded_str_1);
	}
}
//"unhide"指令服务函数
void function_unhide()
{
	hide_stat = 0;
	sd_card_printf(log_fn,"%s unhide data\r\n" ,rtc_read_time ());
	printf("Timestamp:%d\r\n",get_beijing_unixtime());
	rtc_show_time();
	printf("Voltage:%.1fV\r\n",Vol_Value );
}
//"reset id"指令服务函数
void function_reset_id()
{
	Write_s16_BKPSRAM(COUNTER_ADDR, 0);
}


/*************串口指令识别************/
void UsrFunction(void)
{	
	while(1)
	{
		
		if(Serial_RxFlag == 1)
		{
			Serial_RxFlag = 0;
			pRxPacket = 0;			//数据包的位置归零
			
			if(strcmp(Serial_RxPacket , "test") == 0)
			{
				function_test();
			}
			if(strcmp(Serial_RxPacket , "RTC Config") == 0)
			{
				function_rtc_config();
			}
			if(strcmp(Serial_RxPacket , "RTC now") == 0)
			{
				function_rtc_now();
			}
			if(strcmp(Serial_RxPacket , "conf") == 0)
			{
				function_conf();
			}
			
			if(strcmp(Serial_RxPacket , "ratio") == 0)
			{
				function_ratio();
			}
			if(strcmp(Serial_RxPacket , "limit") == 0)
			{
				function_limit();
			}
			if(strcmp(Serial_RxPacket , "config save") == 0)
			{
				function_config_save();
			}
			if(strcmp(Serial_RxPacket , "config read") == 0)
			{
				function_config_read();
			}
			if(strcmp(Serial_RxPacket , "start") == 0)
			{
				function_start();
			}
			if(strcmp(Serial_RxPacket , "stop") == 0)
			{
				function_stop();
			}
			if(strcmp(Serial_RxPacket , "hide") == 0)
			{
				function_hide();
			}
			if(strcmp(Serial_RxPacket , "unhide") == 0)
			{
				function_unhide();
			}
			if(strcmp(Serial_RxPacket , "reset id") == 0)
			{
				function_reset_id();
			}
		}
			Sample_cycle_adjust();
	}

}

void TIMER0_UP_TIMER9_IRQHandler()
{
	if(timer_interrupt_flag_get(TIMER0, TIMER_INT_UP) != RESET){
		ADC_Vol_Value();
		timecount++;
		if(sampling_enabled){
			if(timecount>=refresh_interval){
			timecount=0;
			update_display();
				
			// 根据hide模式选择数据存储路径
		if(hide_stat == 0) {
			// 正常模式：区分正常采样和超限采样
			gpio_bit_reset(GPIOA, GPIO_PIN_5);  // 默认复位LED2
			
			if(Vol_Value <= read_config_float("config.ini", "Limit", "Ch0", 3.14)){
				// 正常采样数据
				if(count_sample == 0){
					name_upadte(1);
					fatfs_sdcard_createfile(sample_data_fn);
					sd_card_printf(sample_data_fn, "%s ch0=%.2fV\r\n", rtc_read_time(), Vol_Value);
					count_sample++;
				}
				else if(count_sample >0 && count_sample < 9){
					sd_card_printf(sample_data_fn, "%s ch0=%.2fV\r\n", rtc_read_time(), Vol_Value);
					count_sample++;
				}else if(count_sample == 9){
					sd_card_printf(sample_data_fn, "%s ch0=%.2fV\r\n", rtc_read_time(), Vol_Value);
					count_sample = 0;
				}
			}
			else {
				// 超限采样数据
				gpio_bit_set(GPIOA, GPIO_PIN_5);  // 设置LED2表示超限
				if(count_over_limit == 0){
					name_upadte(2);
					fatfs_sdcard_createfile(over_limit_fn);
					sd_card_printf(over_limit_fn, "%s ch0=%.2fV limit=%.1f\r\n", rtc_read_time(), Vol_Value, read_config_float("config.ini", "Limit", "Ch0", 3.14));
					count_over_limit++;
				}
				else if(count_over_limit > 0 && count_over_limit < 9){
					sd_card_printf(over_limit_fn, "%s ch0=%.2fV limit=%.1f\r\n", rtc_read_time(), Vol_Value, read_config_float("config.ini", "Limit", "Ch0", 3.14));
					count_over_limit++;
				}
				else if(count_over_limit == 9){
					sd_card_printf(over_limit_fn, "%s ch0=%.2fV limit=%.1f\r\n", rtc_read_time(), Vol_Value, read_config_float("config.ini", "Limit", "Ch0", 3.14));
					count_over_limit = 0;
				}
			}
		}
		else {  // hide_stat == 1
			// 隐藏模式：只存储加密数据，不存储sample数据
			float limit_value = read_config_float("config.ini", "Limit", "Ch0", 3.14);
			
			// ?? 关键：TIMER中断每次采样都需要重新计算HEX格式数据
			// 1. 获取当前时间戳HEX
			char current_unix_hidetime[20];
			get_beijing_hidetime(current_unix_hidetime);
			
			// 2. 计算当前电压的HEX表示
			int Vol_inte = (int)Vol_Value;
			int Vol_deci = round((Vol_Value - Vol_inte) * 65536);
			
			char Vol_inte_hexstr[5], Vol_deci_hexstr[5];
			decToHex(Vol_inte, Vol_inte_hexstr);
			decToHex(Vol_deci, Vol_deci_hexstr);
			
			// 3. 补零处理
			char current_padded_str[5], current_padded_str_1[5];
			pad_hex_string(Vol_inte_hexstr, current_padded_str, 4);
			pad_hex_string(Vol_deci_hexstr, current_padded_str_1, 4);
			
			// 4. 处理超限标记
			if(Vol_Value > limit_value) {
				gpio_bit_set(GPIOA, GPIO_PIN_5);  // 设置LED2表示超限
			} else {
				gpio_bit_reset(GPIOA, GPIO_PIN_5);  // 复位LED2
			}
			
			// 5. 生成加密数据（只输出HEX格式）
			char hide_data[30];
			if(Vol_Value > limit_value) {
				// 超限时末尾加 *
				snprintf(hide_data, sizeof(hide_data), "%s%s%s*", 
						current_unix_hidetime, current_padded_str, current_padded_str_1);
			} else {
				// 正常时不加 *
				snprintf(hide_data, sizeof(hide_data), "%s%s%s", 
						current_unix_hidetime, current_padded_str, current_padded_str_1);
			}
			
			// 6. 存储到hideData目录
			if(count_hide == 0) {
				name_upadte(3);
				fatfs_sdcard_createfile(hide_dat_fn);
				sd_card_printf(hide_dat_fn, "%s\r\n", hide_data);
				count_hide++;
			}
			else if(count_hide > 0 && count_hide < 9) {
				sd_card_printf(hide_dat_fn, "%s\r\n", hide_data);
				count_hide++;
			}
			else if(count_hide == 9) {
				sd_card_printf(hide_dat_fn, "%s\r\n", hide_data);
				count_hide = 0;
			}
		}
			}
					//非过采样情况
		
	}

		timer_interrupt_flag_clear(TIMER0, TIMER_INT_UP);
	}
}


/********************按键改周期**********************/

/********************按键启停**********************/
void EXTI0_IRQHandler(void){
	
	if(RESET!=exti_interrupt_flag_get(EXTI_0)){

		 delay_1ms(20);
		
		 if (gpio_input_bit_get(GPIOB,GPIO_PIN_0)==RESET){
            // 状态翻转

            
            // 状态提示
            if (sampling_enabled) {
							
							printf("Periodic Sampling STOP\r\n");
							
              sd_card_printf(log_fn ,"%s  sample stop (key press) \r\n",rtc_read_time());
							
							sampling_enabled=0;
							
            } else {
							  printf("Periodic Sampling\r\n");
	              printf("Sample cycles:%d s\r\n", refresh_interval);
							
              sd_card_printf(log_fn ,"%s  sample start - cycle %d s (key press) \r\n",rtc_read_time(),refresh_interval);
							
							sampling_enabled=1;
							
            }
        }
		 
		exti_interrupt_flag_clear(EXTI_0);
		 
	}
	
}

/***********日志0存储**********/
void log0_file(){
	if(id == 1){
		craet_log_file();
	}
}
/****************************End*****************************/

