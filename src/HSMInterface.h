#pragma once

// KHSMInterface.h: interface for the CKHSMInterface class.
#include <cstdint>
#include <winsock2.h>
#include "CExterFuntion.h"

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
    CHSMInterface() = default;

    ~CHSMInterface() = default;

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

    WRITELOGTYPE fnWriteLogType{};

    SOCKET m_Socket{INVALID_SOCKET};
    char m_sendbuffer[2048]{};
    char m_resvbuffer[2048]{};
    char m_ip[64]{};
    uint32_t m_Port{};
    uint32_t m_nChannelHandle{};

private:
    // 固定标识串是编译期常量，用指针指向字面量，不占缓冲区。
    const char *szSysTranCode = "06HBCo..";
    const char *szApp_Id = "01010000";
    const char *szNode_Id = "01";
    const char *szDP_Id = "02";
    const char *szKMU_Index = "0000001";
    const char *szKMC_Index = "0000002";
    const char *szKEK_Index = "0000002";
    const char *szMAC_Index = "0000001";
    // char szLogFile[512]{};  // 未使用：全项目无读写，后续若需记录日志文件路径再启用
    const char *strKEK_Index = "0000001";
    const char *strKMC_Index = "0000002";
    const char *strKMU_Index = "0000001";

    // 当前操作名。由各入口函数赋值，子函数沿用上层的名字，供日志归属用。
    // 初值必须是空串指针而不是 nullptr，否则未赋值路径会把空指针传给日志回调。
    const char *cModuleName = "";
};
