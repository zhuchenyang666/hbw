#pragma once
#include <cstdint>

//**************************************
//
//     回调函数声明
//
//***************************************

/**
 * @brief 回调名称：WRITECARD_PTR。由宿主执行读写卡命令并返回响应。
 * @param[in] iWorkData 保留的工作参数，当前传入空字符串。
 * @param[in] iReader 读写器句柄，固定为 64 位，取自 MakeCard_Run 的 nChannelID。
 * @param[in] iInLen 命令字符数，不含结尾空字符。
 * @param[in] iInData 以空字符结尾的 APDU 十六进制文本，复位命令使用文本 RESET。
 * @param[out] ioOutLen 响应字符数，不含结尾空字符。成功时填写 4～1023，RESET 也须满足此范围。
 * @param[out] oOutData 响应缓冲区，容量为 1024 字节。写入以空字符结尾的响应文本，APDU 响应末尾四个字符为 SW1/SW2。
 * @param[out] oErrTxt 宿主提供的失败原因缓冲区，容量至少为 1024 字节。回调失败时可写入以空字符结尾的原因。
 * @return 0 表示读写卡操作成功，非 0 表示回调执行失败。APDU 状态字随 cOutData 返回。
 * @date 修改日期：2026-11-29
 * @author 修改人：pigzhu
 */
typedef int32_t (*WRITECARD_PTR)(
    const char *iWorkData, uint64_t iReader,
    uint32_t iInLen, const char *iInData,
    uint32_t *ioOutLen, char *oOutData,
    char *oErrTxt
);

/**
 * @brief 回调名称：WRITELOG_PTR。由宿主记录 DLL 的运行日志。
 * @param[in] iReader 读写器句柄，固定为 64 位，取自 MakeCard_Run 的 nChannelID。
 * @param[in] iOutLevel 日志级别，取值见本头文件的日志级别定义。
 * @param[in] iModuleName 日志来源的函数名，通常为 __FUNCTION__ 的值。
 * @param[in] iWriteCode 与本条日志关联的业务状态码或错误码，取值由日志来源决定。
 * @param[in] iInfo 以空字符结尾的日志文本，可记录运行过程或错误详情。
 * @param[out] oErrTxt 宿主提供的失败原因缓冲区，容量至少为 1024 字节。回调失败时可写入以空字符结尾的原因。
 * @return 0 表示日志记录成功，非 0 表示日志回调执行失败。
 * @date 修改日期：2026-11-29
 * @author 修改人：pigzhu
 */
typedef int32_t (*WRITELOG_PTR)(
    uint64_t iReader, uint32_t iOutLevel,
    const char *iModuleName, uint32_t iWriteCode,
    const char *iInfo, char *oErrTxt
);

//**************************************
//
//     配置文件定义（config.ini，与 HBW0001.dll 同目录）
//     项目固定使用多字节字符集，配置内容只含 ASCII，因此这里固定用 const char *，
//     对应的 Win32 API 也固定调用 ...A 版本，不受 UNICODE 宏影响。
//
//***************************************
// 可以带路径分隔符前缀（\\ 或 /），也可以只写文件名。
constexpr const char *CONFIG_FILE_NAME = "config.ini";
constexpr const char *CONFIG_SECTION_SERVER = "server";
constexpr const char *CONFIG_SECTION_KEYS = "keys";
constexpr const char *CONFIG_KEY_CONNECT_TYPE = "ConnectType";
constexpr const char *CONFIG_KEY_CHIP_TYPE = "ChipType";
constexpr const char *CONFIG_KEY_HSM_IP = "ip";
constexpr const char *CONFIG_KEY_HSM_PORT = "port";
constexpr const char *CONFIG_KEY_IS_LOG = "123";

// [keys]
constexpr const char *CONFIG_KEY_MK_ENC = "MKEnc";
constexpr const char *CONFIG_KEY_MK_MAC = "MKMac";
constexpr const char *CONFIG_KEY_MK_DEK = "MKDek";
constexpr const char *CONFIG_KEY_KMC = "KMC";
constexpr const char *CONFIG_KEY_TRAN = "TranKey";
constexpr const char *CONFIG_KEY_TRAN_GM = "TranGMKey";

//**************************************
//
//     预定义数据最大长度
//
//***************************************
constexpr size_t MAX_BUF_SIZE = 1024;
//**************************************
//
//     芯片COS版本定义
//
//***************************************
enum ChipCOS {
    V15 = 1,
    V20 = 2,
};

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
enum ChipType {
    HD_V3250_CARD = 1,
    FM_JAVA_CARD = 2,
    THD89_JAVA_CARD = 3,
    DTJAVA_CARD = 4,
    DTJAVA_SB_CARD = 6,
    FM_JAVA_9318_CARD = 8,
    THD89_E2560135_CARD = 11,
    HDJAVA_01Plus293_CARD = 10,
    THD89_E304_CARD = 12,
    HDJAVA_V0198_CARD = 13,
};

#define EXEC_SUCCESS 0
//**************************************
//
//     LOG输出级别定义
//
//***************************************


enum LogLevel {
    NORMAL_LEVEL = 0x01, // 制卡成功与失败 ，如果失败，把失败指令和错误代码输出
    APDUCMD_LEVEL = 0x02, // 所有指令和返回值输出，指令串口通信日志
    IODATA_LEVEL = 0x03, // 关键数据输出，加密机SOCKET日志
    IODBSQL_LEVLE = 0x05, // 数据库操作
    MECHINE_LEVLE = 0x07, // 设备运行日志，设备SOCKET日志，设备串口通信日志
};


#define TAG57_ASC 0
#define TAG57_BCD 1
