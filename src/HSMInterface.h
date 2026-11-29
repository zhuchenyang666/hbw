#pragma once
#include <cstdint>
#include <winsock2.h>
#include "CDefineFile.h"

#define ZEK "0"

#define ZAK "1"
#define ENCRYPTKEY "303041"
#define MACKEY "303038"
#define KEYLEN "31"
#define DIVLEN "303136"
#define INITVECTOR "30303030303030303030303030303030"

#define DES_ECB "3030"
#define DES_ECB_LP "3031"
#define DES_ECB_P "3032"

#define KEYVAULTNAME "\\KeyVault\\"
#define KMCSUFFIX ".KMC"
#define KEKSUFFIX ".KEK"
#define KMUSUFFIX ".KMU"

#define MK_SMC "309"
#define MK_AC "109"

class CHSMInterface {
public:
    /**
     * @brief 初始化加密机接口的日志回调和调用上下文。
     * @param[in] writeLog 写日志回调函数。
     * @param[in] channelHandle 读写器句柄。
     * @param[out] errTxt 调用方提供的失败原因缓冲区，容量至少为 1024 字节，须在对象使用期间保持有效。
     * @date 修改日期：2026-11-29
     * @author 修改人：pigzhu
     */
    CHSMInterface(WRITELOG_PTR writeLog, uint64_t channelHandle, char *errTxt);
    ~CHSMInterface();
    CHSMInterface(const CHSMInterface &) = delete;
    CHSMInterface &operator=(const CHSMInterface &) = delete;

    /**
     * @brief 从配置文件读取加密机地址和端口。
     * @param[in] configPath 以空字符结尾的 config.ini 完整路径。
     * @return 配置读取完成后返回 true。
     * @date 修改日期：2026-11-29
     * @author 修改人：pigzhu
     */
    bool LoadConfig(const char *configPath);

    int32_t iGetKMU(char szKeyType, char *szKmcskCipher, char *szDiverse, char *szKey);

    int32_t iDecrypt_zek_Manu(char *szDataByZEK, int32_t szDatabyZEKLen, char *szData, int32_t *szDataLen);

    int32_t iKektoKmcSk(char szDataType, int32_t ChipType, char *szCipherSkdek, char *szData, char *szCipherKMC);

    int32_t iMac_sk(char szKeyType, char *szSkmCipher, char *szData, char *szMAC);

    int32_t iKmc_sk(char szKeyType, char *szKmcCipher, char *szDiverseSk, char *szSkCipher);

    int32_t iKmc_init(char szKeyType, char *szDiversePAN, char *szKmcCipher);

    int32_t RecvDataFromHost(uint8_t *cDataBuff, int32_t &iDataLen);

    int32_t SendDataToHost(uint8_t *cDataBuff, int32_t iDataLen);

    int32_t iGMDecrypt_zek_Manu(char *szDataByZEK, int32_t szDatabyZEKLen, char *szData, int32_t *szDataLen);

    uint32_t dwHsmDisconnect();

    int32_t dwHsmConnect();

    WRITELOG_PTR fnWriteLog_{};

    // 回调写入失败原因的缓冲区，由调用方提供。
    char *ErrTxt_{};
    SOCKET Socket_{INVALID_SOCKET};
    char sendbuffer_[2048]{};
    char resvbuffer_[2048]{};
    char IP_[64]{};
    uint32_t Port_{};
    uint64_t ChannelHandle_{}; // 读写器句柄，与 CREADER 保持同宽

private:
    // 固定标识串是编译期常量，用指针指向字面量，不占缓冲区。
    const char *SysTranCode_ = "06HBCo..";
    const char *App_Id_ = "01010000";
    const char *Node_Id_ = "01";
    const char *DP_Id_ = "02";
    const char *KMU_Index_ = "0000001";
    const char *KMC_Index_ = "0000002";
    const char *KEK_Index_ = "0000002";
    const char *MAC_Index_ = "0000001";
    // char szLogFile[512]{};  // 未使用：全项目无读写，后续若需记录日志文件路径再启用
    const char *KeyVaultKEKIndex_ = "0000001";
    const char *KeyVaultKMCIndex_ = "0000002";
    const char *KeyVaultKMUIndex_ = "0000001";
};
