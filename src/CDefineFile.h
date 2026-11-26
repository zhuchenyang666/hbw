#pragma once

//**************************************
//
//     预定义数据最大长度
//
//***************************************
#define MAXFILELEN 1024

//**************************************
//
//     芯片COS版本定义
//
//***************************************
#define V15 1
#define V20 2

//**************************************
//
//     芯片类型定义
//
//***************************************
/*
#define		HDNATIVE_CARD	0
#define		HBJAVA_CARD		3
#define  HDJAVA_CARD    1

#define		UNKNOWN_CARD	9

#define  FM_JAVA_9318_CARD   8
#define  DTJAVA_CARD    4
#define  DTJAVA_SB_CARD   6
#define  HDJAVA_V209_CARD 7
#define  THDJAVA_CARD 5
*/
#define HD_V3250_CARD 1
#define FM_JAVA_CARD 2
#define THD89_JAVA_CARD 3 // THD89
#define DTJAVA_CARD 4
#define DTJAVA_SB_CARD 6
#define FM_JAVA_9318_CARD 8
#define THD89_E2560135_CARD 11
#define HDJAVA_01Plus293_CARD 10
#define HDJAVA_V0198_CARD 13
#define THD89_E304_CARD 12
//**************************************
//
//     指令、函数等正常返回状态定义
//
//***************************************
#define EXEC_SUCCESS 0

//**************************************
//
//     LOG输出级别定义
//
//***************************************
#define NORMAL_LEVEL 0x01  // 制卡成功与失败 ，如果失败，把失败指令和错误代码输出
#define APDUCMD_LEVEL 0x02 // 所有指令和返回值输出，指令串口通信日志
#define IODATA_LEVEL 0x03  // 关键数据输出，加密机SOCKET日志
#define IODBSQL_LEVLE 0x05 // 数据库操作
#define MECHINE_LEVLE 0x07 // 设备运行日志，设备SOCKET日志，设备串口通信日志

#define TAG57_ASC 0
#define TAG57_BCD 1