#pragma once

// KHSMInterface.h: interface for the CKHSMInterface class.
//
//////////////////////////////////////////////////////////////////////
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
    CHSMInterface();
    virtual ~CHSMInterface();

  public:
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

    WRITELOGTYPE fnWriteLogType;

    SOCKET m_Socket;
    char m_sendbuffer[2048];
    char m_resvbuffer[2048];
    char m_ip[512];
    int32_t m_Port;
    int32_t m_nChannelHandle;

  private:
    char szSysTranCode[512];
    char szApp_Id[512];
    char szNode_Id[512];
    char szDP_Id[512];
    char szKMU_Index[512];
    char szKMC_Index[512];

    char szKEK_Index[512];
    char szMAC_Index[512];
    char szLogFile[512];
    char strKEK_Index[512];
    char strKMC_Index[512];
    char strKMU_Index[512];

    char cErrInfo[1024];
    char cErrTxt[1024];
    char cModuleName[512];
};
