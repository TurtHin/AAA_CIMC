#include "ff_sd.h"
#include "USART0.h"


/*******************变量*******************/
FIL fdst1;
FATFS fs_sd;
UINT br1, bw1;

//BYTE buffef_sd[128];
//BYTE sd_filebuffer1[128];

/*******************宏定义****************/

#define LINE_BUFFER_SIZE 128
#define SECTION_HEADER_SIZE 32

/*******************函数*****************/
//void ff_sd_init()
//{
//	int k = 5;
//	DSTATUS stat = 0;
//	do
//	{
//		stat = disk_initialize(0); 			//初始化SD卡（设备号0）,物理驱动器编号,每个物理驱动器（如硬盘、U 盘等）通常都被分配一个唯一的编号。
//	}while((stat != 0) && (--k));			//如果初始化失败，重试最多k次
//	printf("sd initialize succeed.\r\n");
//	stat = f_mount(0, &fs_sd);
//	if(stat == FR_OK){
//		printf("The drive has been mounted successfully.\r\n");
//	}
//}


/**
 * 返回值：
 *0: SD卡已插入且初始化成功
 *-1: SD卡未插入
 *-2: SD卡初始化失败
 *-3: 文件系统挂载失败
 */
int ff_sd_init()
{
    int retry_count = 5;  // 初始化重试次数
    DSTATUS disk_status;  // 磁盘状态
    
    // 尝试初始化SD卡
    do {
        disk_status = disk_initialize(0);  // 初始化SD卡（设备号0）
        
        // 检查是否未插入SD卡
        if (disk_status & STA_NODISK) {
            //printf("Error: No SD card detected\r\n");
            return -1;  // SD卡未插入
        }
    } while((disk_status != 0) && (--retry_count));
    
    // 检查初始化结果
    if (disk_status & STA_NOINIT) {
        //printf("Error: SD card initialization failed (status: 0x%02X)\r\n", disk_status);
        return -2;  // 初始化失败
    }
    
    //printf("SD card initialized successfully\r\n");
    
    // 挂载文件系统
    FRESULT mount_result =  f_mount(0, &fs_sd);  // 挂载到驱动器0:
    if (mount_result != FR_OK) {
        //printf("Error: Filesystem mount failed (code: %d)\r\n", mount_result);
        return -3;  // 挂载失败
    }
    
    //printf("Filesystem mounted successfully\r\n");
    return 0;  // 全部成功
}

/* 创建目录函数 */
FRESULT fatfs_sdcard_mkdir(const TCHAR *DirName) {
    FRESULT res;
    
    // 尝试创建目录
    res = f_mkdir(DirName);
    
    switch(res) {
        case FR_OK:
            // 目录创建成功
            break;
            
        case FR_EXIST:
            // 目录已存在，不需要重复创建
            res = FR_OK;  // 视为成功
            break;
            
        case FR_DENIED:
            // 拒绝访问（磁盘满或写保护）
            break;
            
        default:
            // 其他错误
            break;
    }
    
    return res;
}

//创建一个新的文件
//FileName:文件名
FRESULT fatfs_sdcard_createfile(const TCHAR *FileName) {
    FIL fil;
    FRESULT res;
    
    // 尝试创建文件（独占模式）
    res = f_open(&fil, FileName, FA_CREATE_NEW | FA_WRITE);
    
    switch(res) {
        case FR_OK:
            //printf("[Success] 文件创建: %s\n", FileName);
            
            // 可选：写入初始内容（如文件头）
            // f_printf(&fil, "File created at %s\n", ctime());
            
            f_close(&fil);  // 成功创建后正常关闭
            break;
            
        case FR_EXIST:
            //printf("[Warning] 文件已存在: %s\n", FileName);
            // 无需关闭！因为文件未打开
            break;
            
        case FR_DENIED:
            //printf("[Error] 拒绝访问: %s (磁盘满/写保护)\n", FileName);
            break;
            
        //default:
            //printf("[Critical] 创建失败(%d): %s\n", res, FileName);
            // 其他错误不执行f_close!
    }
    
    return res;  // 返回操作结果
}

//追加文件内容
//打开已经存在的文件并且增加内容
//filename:文件名
//write_buffer:指向写入缓冲区的指针
//size：缓冲区大小
void append_write_file(const TCHAR *FileName, const void *write_buffer, size_t size) {
    FIL fil1;
    FRESULT res = f_open(&fil1, FileName, FA_OPEN_EXISTING | FA_WRITE);  //以写模式打开一个已经存在的文件
    if(res != FR_OK) {
        //printf("文件打开错误，%d", res);
        return; // 退出函数，避免后续操作
    }
    f_lseek(&fil1, f_size(&fil1)); //将写文件的指针移到文件的最后一位
    //f_write(&fil1, "\r\n", sizeof("\r\n") - 1, &bw1); // 写入回车和换行符
    f_write(&fil1, write_buffer, size, &bw1); // 写入缓冲区中的数据
    //f_write(&fil1, "\r\n", sizeof("\r\n") - 1, &bw1); // 写入回车和换行符
    f_close(&fil1);
}


//printf实现sdcard打印
void sd_card_printf(const TCHAR *FileName, char *format, ...) {
    char String[256];						//定义字符数组
    va_list arg;							//定义可变参数列表数据类型的变量arg
    va_start(arg, format);					//从format开始，接收参数列表到arg变量
    vsprintf(String, format, arg);			//使用vsprintf打印格式化字符串和参数列表到字符数组中
    va_end(arg);
    append_write_file(FileName, String, strlen(String)); // 传递字符串的实际长度
	
		//printf("sdcard write success!");
}

FRESULT sd_card_read(const TCHAR *FileName)
{
	FIL fil1;
	//打开文件
	FRESULT res = f_open(&fil1, FileName, FA_READ);
	if(res != FR_OK){
		printf("FILE OPEN FAILED");
	}
	//读取文件
	while(1){
		static char sd_read_buffer[1024];
		UINT read_size;
		res = f_read(&fil1, sd_read_buffer, sizeof(sd_read_buffer) - 1, &read_size);
		if(res != FR_OK){
			printf("\n read error \n");
			break;
		}
		
		sd_read_buffer[sizeof(read_size)] = '\0';
		
		if(read_size < sizeof(sd_read_buffer)){
			printf("\n ----read comp--- \n");
			break;
		}
	}
	f_close(&fil1);
	return res;
}


//section:节名称，可以是 "Ratio"/"Limit"
//key:键名称，可以是 "Ch0"
//default_value；默认值
//返回值：读取到的值
float read_config_float(const char* filename, const char* section, 
                       const char* key, float default_value)
{
    FIL file;
    FRESULT res;
    char buffer[LINE_BUFFER_SIZE];
    UINT bytes_read;
    float value = default_value;
    int in_target_section = 0;
    int pos = 0;
    char c;
    
    // 构建节头
    char section_header[32];
    snprintf(section_header, sizeof(section_header), "[%s]", section);
    size_t section_header_len = strlen(section_header);
    
    res = f_open(&file, filename, FA_READ);
    if (res != FR_OK) {
        return default_value;
    }
    
    while (f_read(&file, &c, 1, &bytes_read) == FR_OK && bytes_read == 1) {
        // 处理行结束
        if (c == '\n' || c == '\r') {
            if (pos > 0) {
                buffer[pos] = '\0';
                
                // 检查节头
                if (strncmp(buffer, section_header, section_header_len) == 0) {
                    in_target_section = 1;
                } else if (buffer[0] == '[') {
                    in_target_section = 0;
                }
                
                // 处理目标节内容
                if (in_target_section) {
                    char *key_ptr = buffer;
                    // 替换isspace：跳过前导空格和制表符
                    while (*key_ptr == ' ' || *key_ptr == '\t') {
                        key_ptr++;
                    }
                    
                    // 检查键名
                    size_t key_len = strlen(key);
                    if (strncmp(key_ptr, key, key_len) == 0) {
                        // 检查键名后是否有空格或等号
                        char *after_key = key_ptr + key_len;
                        if (*after_key == ' ' || *after_key == '\t' || *after_key == '=') {
                            // 查找等号
                            char *equal_ptr = strchr(after_key, '=');
                            if (equal_ptr != NULL) {
                                char *value_ptr = equal_ptr + 1;
                                // 替换isspace：跳过等号后的空格和制表符
                                while (*value_ptr == ' ' || *value_ptr == '\t') {
                                    value_ptr++;
                                }
                                
                                char *end_ptr;
                                value = strtof(value_ptr, &end_ptr);
                                if (end_ptr != value_ptr) {
                                    f_close(&file);
                                    return value;
                                }
                            }
                        }
                    }
                }
            }
            pos = 0;
            continue;
        }
        
        // 跳过注释
        if (pos == 0 && (c == ';' || c == '#')) {
            while (f_read(&file, &c, 1, &bytes_read) == FR_OK && bytes_read == 1) {
                if (c == '\n' || c == '\r') break;
            }
            pos = 0;
            continue;
        }
        
        // 填充缓冲区
        if (pos < LINE_BUFFER_SIZE - 1) {
            buffer[pos++] = c;
        } else {
            pos = 0;  // 行过长，重置
        }
    }
    
    // 处理最后一行
    if (pos > 0) {
        buffer[pos] = '\0';
        if (in_target_section) {
            char *key_ptr = buffer;
            while (*key_ptr == ' ' || *key_ptr == '\t') {
                key_ptr++;
            }
            size_t key_len = strlen(key);
            if (strncmp(key_ptr, key, key_len) == 0) {
                char *after_key = key_ptr + key_len;
                if (*after_key == ' ' || *after_key == '\t' || *after_key == '=') {
                    char *equal_ptr = strchr(after_key, '=');
                    if (equal_ptr != NULL) {
                        char *value_ptr = equal_ptr + 1;
                        while (*value_ptr == ' ' || *value_ptr == '\t') {
                            value_ptr++;
                        }
                        char *end_ptr;
                        value = strtof(value_ptr, &end_ptr);
                        if (end_ptr == value_ptr) {
                            value = default_value;
                        }
                    }
                }
            }
        }
    }
    
    f_close(&file);
    return value;
}

//section:节名称，可以是 "Ratio"/"Limit"
//key:键名称，可以是 "Ch0"
//new_value:要写入的新的值
FRESULT write_config_value(const char* filename, const char* section, 
                          const char* key, float new_value)
{
    FIL src_file, dst_file;
    FRESULT res;
    char line_buffer[LINE_BUFFER_SIZE];
    char temp_filename[] = "temp_cfg.ini";
    int in_target_section = 0;
    int value_written = 0;
    char section_header[SECTION_HEADER_SIZE];
    UINT bytes_read, bytes_written;
    int pos = 0;
    int is_comment = 0;
    
    // 构建节头字符串
    snprintf(section_header, sizeof(section_header), "[%s]", section);
    size_t section_header_len = strlen(section_header);
    
    // 打开原始文件
    res = f_open(&src_file, filename, FA_READ);
    if (res != FR_OK) {
        // 文件不存在，创建新文件
        res = f_open(&dst_file, temp_filename, FA_WRITE | FA_CREATE_ALWAYS);
        if (res != FR_OK) return res;
        
        // 写入完整配置
        char header_line[64];
        snprintf(header_line, sizeof(header_line), "[%s]\r\n", section);
        f_write(&dst_file, header_line, strlen(header_line), &bytes_written);
        
        char value_line[64];
        snprintf(value_line, sizeof(value_line), "%s = %.2f\r\n", key, new_value);
        f_write(&dst_file, value_line, strlen(value_line), &bytes_written);
        
        f_close(&dst_file);
        
        // 重命名临时文件
        f_rename(temp_filename, filename);
        return FR_OK;
    }
    
    // 创建临时文件
    res = f_open(&dst_file, temp_filename, FA_WRITE | FA_CREATE_ALWAYS);
    if (res != FR_OK) {
        f_close(&src_file);
        return res;
    }
    
    // 逐字符读取文件
    while (1) {
        char c;
        UINT br;
        
        // 读取一个字符
        res = f_read(&src_file, &c, 1, &br);
        if (res != FR_OK || br == 0) break;
        
        // 处理行结束符
        if (c == '\r' || c == '\n') {
            if (pos > 0) {
                line_buffer[pos] = '\0';
                
                // 检查节头
                if (!in_target_section && strncmp(line_buffer, section_header, section_header_len) == 0) {
                    in_target_section = 1;
                } else if (line_buffer[0] == '[') {
                    in_target_section = 0;
                }
                
                // 处理目标键
                if (in_target_section && !value_written) {
                    // 精确匹配键名
                    char *ptr = line_buffer;
                    // 跳过前导空格
                    while (*ptr == ' ' || *ptr == '\t') ptr++;
                    
                    size_t key_len = strlen(key);
                    if (strncmp(ptr, key, key_len) == 0) {
                        // 检查键名后是否有空格或等号
                        char *after_key = ptr + key_len;
                        if (*after_key == ' ' || *after_key == '\t' || *after_key == '=') {
                            // 查找等号
                            char *equal_sign = strchr(ptr, '=');
                            if (equal_sign != NULL) {
                                // 创建新行（保留空格）
                                char new_line[LINE_BUFFER_SIZE];
                                
                                // 计算等号前的长度（保留空格）
                                int prefix_len = equal_sign - line_buffer + 1;  // 包括等号
                                strncpy(new_line, line_buffer, prefix_len);
                                new_line[prefix_len] = '\0';
                                
                                // 关键修改：保留等号后的空格
                                char *value_start = equal_sign + 1;
                                while (*value_start == ' ' || *value_start == '\t') {
                                    // 保留原空格
                                    strncat(new_line, value_start, 1);
                                    value_start++;
                                }
                                
                                // 添加新值
                                char value_str[32];
                                sprintf(value_str, "%.2f", new_value);
                                strcat(new_line, value_str);
                                
                                // 写入修改后的行
                                f_write(&dst_file, new_line, strlen(new_line), &bytes_written);
                                value_written = 1;
                                
                                // 跳过原始行写入
                                pos = 0;
                                f_write(&dst_file, &c, 1, &bytes_written);  // 写入换行符
                                continue;
                            }
                        }
                    }
                }
                
                // 写入原始行（如果未修改）
                f_write(&dst_file, line_buffer, pos, &bytes_written);
            }
            
            // 写入换行符
            f_write(&dst_file, &c, 1, &bytes_written);
            
            // 重置行状态
            pos = 0;
            is_comment = 0;
            continue;
        }
        
        // 跳过注释行（不处理）
        if (pos == 0 && (c == ';' || c == '#')) {
            is_comment = 1;
        }
        
        // 处理行内容
        if (pos < LINE_BUFFER_SIZE - 1 && !is_comment) {
            line_buffer[pos++] = c;
        }
    }
    
    // 处理最后一行
    if (pos > 0) {
        line_buffer[pos] = '\0';
        f_write(&dst_file, line_buffer, pos, &bytes_written);
    }
    
    // 添加缺失的节和键（只有在未找到时才添加）
    if (!value_written) {
        // 添加换行分隔（如果文件非空）
        FILINFO finfo;
        if (f_stat(filename, &finfo) == FR_OK && finfo.fsize > 0) {
            const char *newline = "\r\n";
            f_write(&dst_file, newline, strlen(newline), &bytes_written);
        }
        
        // 写入节头
        f_write(&dst_file, section_header, section_header_len, &bytes_written);
        const char *newline = "\r\n";
        f_write(&dst_file, newline, strlen(newline), &bytes_written);
        
        // 写入键值对（保留空格格式）
        char value_line[64];
        snprintf(value_line, sizeof(value_line), "%s = %.2f", key, new_value);
        f_write(&dst_file, value_line, strlen(value_line), &bytes_written);
        f_write(&dst_file, newline, strlen(newline), &bytes_written);
    }
    
    // 关闭文件
    f_close(&src_file);
    f_close(&dst_file);
    
    // 删除原始文件
    f_unlink(filename);
    
    // 重命名临时文件
    res = f_rename(temp_filename, filename);
    return res;
}



//输入conf指令寻找"config.ini"文件，存在返回值为1，不存在返回值0
int find_conf()
{
	FIL file;
	FRESULT res = f_open(&file, "config.ini", FA_READ);
	if(res == FR_NO_FILE){
		//printf("config.ini not found.\r\n");
		return 0;
	}else if(res == FR_OK){
		f_close(&file);
//		printf("Ratio:%.2f\r\n", read_config_float("config.ini", "Ratio", "Ch0", 3.14));
//		printf("Limit:%.2f\r\n", read_config_float("config.ini", "Limit", "Ch0", 3.14));
//		printf("config read success\r\n");
		return 1;
	}
}

uint32_t get_total_space_kb() {
    FATFS* fs;
    DWORD fre_clust;
    
    // 获取文件系统对象
    if (f_getfree(0, &fre_clust, &fs) != FR_OK) 
        return 0;

    // 核心计算公式
    DWORD tot_sect = (fs->n_fatent - 2) * fs->csize;  // 总扇区数
    uint32_t total_kb = tot_sect * (_MAX_SS / 1024); // 通用KB转换公式

    return total_kb;
}

void craet_log_file(){
}