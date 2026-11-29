#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include "HSMInterface.h"
#include "CDefineFile.h"
#include "CardCrypto.h"
#include "CCommFuntion.h"
#include "HexUtil.h"

CHSMInterface::CHSMInterface(WRITELOG_PTR writeLog, uint64_t channelHandle, char *errTxt)
    : fnWriteLog_(writeLog), ErrTxt_(errTxt), ChannelHandle_(channelHandle) {
}

bool CHSMInterface::LoadConfig(const char *configPath) {
    Port_ = GetPrivateProfileIntA(CONFIG_SECTION_SERVER, CONFIG_KEY_HSM_PORT, 0, configPath);
    GetPrivateProfileStringA(CONFIG_SECTION_SERVER, CONFIG_KEY_HSM_IP, "127.0.0.1", IP_, sizeof(IP_), configPath);

    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, "Load HSM config succeeded", ErrTxt_);
    return true;
}

int32_t CHSMInterface::dwHsmConnect() {
    char cInfo[MAX_BUF_SIZE];

    sprintf_s(cInfo, MAX_BUF_SIZE, "%s", "dwHsmConnect");
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    uint16_t version = MAKEWORD(1, 1);
    WSADATA wsaData;

    sprintf_s(cInfo, sizeof(cInfo), "Server IP:%s Server Port:%d", IP_, Port_);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    if (WSAStartup(version, &wsaData) != 0) {
        sprintf_s((char *) cInfo, sizeof(cInfo), "%s", "WSAStartup FAIL");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
        return -1;
    }

    Socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); // ? IP

    if (Socket_ == INVALID_SOCKET) {
        sprintf_s((char *) cInfo, sizeof(cInfo), "%s", "socket HANDLE == SOCKET_ERROR");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
        WSACleanup();
        return -2;
    }

    int32_t on = 1;
    if (setsockopt(Socket_, SOL_SOCKET, SO_REUSEADDR, (const char *) &on, sizeof(on)) == -1) {
        sprintf_s((char *) cInfo, sizeof(cInfo), "%s", "setsockopt FAIL");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
        closesocket(Socket_);
        Socket_ = INVALID_SOCKET;
        WSACleanup();
        return -3;
    }

    SOCKADDR_IN serverInfo;
    serverInfo.sin_family = AF_INET;
    serverInfo.sin_addr.s_addr = inet_addr(IP_);
    serverInfo.sin_port = htons(Port_);

    int32_t rVal = connect(Socket_, reinterpret_cast<const sockaddr *>(&serverInfo), sizeof(serverInfo));
    if (rVal == SOCKET_ERROR) {
        closesocket(Socket_);
        Socket_ = INVALID_SOCKET;
        WSACleanup();

        sprintf_s((char *) cInfo, sizeof(cInfo), "%s", "Connect server Fail");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

        return -4;
    }

    sprintf_s((char *) cInfo, sizeof(cInfo), "%s", "Connect server success");
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    return 1;
}

uint32_t CHSMInterface::dwHsmDisconnect() {
    char cInfo[1024]{};

    sprintf_s(cInfo, sizeof(cInfo), "%s", "dwHsmDisconnect");
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    if (Socket_ == INVALID_SOCKET) {
        sprintf_s(cInfo, sizeof(cInfo), "%s", "DisConnect server success");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

        return 0;
    }

    shutdown(Socket_, 0);

    closesocket(Socket_);
    WSACleanup();

    Socket_ = INVALID_SOCKET;

    sprintf_s((char *) cInfo, sizeof(cInfo), "%s", "DisConnect server success");
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    return 0;
}

int32_t CHSMInterface::SendDataToHost(uint8_t *cDataBuff, int32_t iDataLen) {
    char cInfo[1024]{};
    char logdata[2048] = {0};

    HexUtil_BytesToHex(logdata, cDataBuff, iDataLen / 2);

    sprintf_s(cInfo, sizeof(cInfo), "SendDataToHSM: [%s]", logdata);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    if (send(Socket_, (const char *) cDataBuff, iDataLen, 0) != iDataLen) {
        sprintf_s(cInfo, sizeof(cInfo), "SendDataToHSM FAIL", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
        return 0;
    }

    return iDataLen;
}

int32_t CHSMInterface::RecvDataFromHost(uint8_t *cDataBuff, int32_t &iDataLen) {
    char cInfo[1024]{};

    memset(resvbuffer_, 0, sizeof(resvbuffer_));

    if ((iDataLen = recv(Socket_, resvbuffer_, sizeof(resvbuffer_), 0)) < 0) {
        sprintf_s(cInfo, sizeof(cInfo), "RecvDataFromHSM FAIL", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
        return 0;
    }

    char logdata[2048] = {0};
    HexUtil_BytesToHex(logdata, (uint8_t *) resvbuffer_, iDataLen / 2);

    sprintf_s(cInfo, sizeof(cInfo), "RecvDataFromHSM:[%s]", logdata);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    memcpy(cDataBuff, resvbuffer_, iDataLen);

    return iDataLen;
}

int32_t CHSMInterface::iKmc_init(char szKeyType, char *szDiversePAN, char *szKmcCipher) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "58313032";
    char szRespOK[] = "X200";
    char szKeyValue[512] = {0};
    char AppName[512] = {0};
    char szKeyVaultFile[1024] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KeyVaultKMCIndex_);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KMCSUFFIX);
        sprintf_s(cInfo, sizeof(cInfo), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else {
        sprintf_s(cInfo, sizeof(cInfo), "获取制卡库目录失败", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 1;
    }

    if (szKeyType == '0' || szKeyType == '2') {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), ENCRYPTKEY);
        strcpy_s(AppName, sizeof(AppName), "ZEK");
        sprintf_s(cInfo, sizeof(cInfo), "密钥类型为ZEK:%c", szKeyType);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else if (szKeyType == '1') {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), MACKEY);
        strcpy_s(AppName, sizeof(AppName), "ZAK");
        sprintf_s(cInfo, sizeof(cInfo), "密钥类型为ZAK:%c", szKeyType);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else {
        sprintf_s(cInfo, sizeof(cInfo), "iKmc_init中密钥类型设置错误，密钥类型设置为:%c", szKeyType);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 8;
    }

    iRet = GetPrivateProfileStringA(AppName, "Value", "", (char *) pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cInfo, sizeof(cInfo), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", AppName, szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return -1;
    }

    HexUtil_BytesToHex(szKeyValue, pbTemp, iRet);

    HexUtil_BytesToHex(szSendBuf, (const uint8_t *) SysTranCode_, 8);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), KEYLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), DIVLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), szDiversePAN);
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    iSendLen = strlen(szSendBuf) / 2;

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    HexUtil_HexToBytes((uint8_t *) &szRecvBuf[2], szSendBuf, iSendLen * 2);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 122;

    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 123;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }

    memcpy(szKmcCipher, szSendBuf + 14, 32);

    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szKmcCipher);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);

    return 0;
}

int32_t CHSMInterface::iKmc_sk(char szKeyType, char *szKmcCipher, char *szDiverseSk, char *szSkCipher) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "58313031";
    char szRespOK[] = "X200";
    char szKeyValue[512] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    if (szKeyType == '0' || (szKeyType == '2')) {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), ENCRYPTKEY);
    } else {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), MACKEY);
    }

    HexUtil_BytesToHex(szKeyValue, (uint8_t *) szKmcCipher, 32);
    HexUtil_BytesToHex(szSendBuf, (const uint8_t *) SysTranCode_, 8);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), KEYLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), DIVLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), szDiverseSk);
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    strcat_s(szSendBuf, sizeof(szSendBuf), INITVECTOR);

    iSendLen = strlen(szSendBuf) / 2;

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    HexUtil_HexToBytes((uint8_t *) &szRecvBuf[2], szSendBuf, iSendLen * 2);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 124;

    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 125;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }
    memcpy(szSkCipher, szSendBuf + 14, 32);

    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szSkCipher);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);

    return 0;
}

int32_t CHSMInterface::iMac_sk(char szKeyType, char *szSkmCipher, char *szData, char *szMAC) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "MS0111X";
    char szRespOK[] = "MT00";
    char szTemp[2048] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    if (szKeyType == '1') {
        strcpy_s(szSendBuf, sizeof(szSendBuf), SysTranCode_);
        strcat_s(szSendBuf, sizeof(szSendBuf), "E00020X");
        strcat_s(szSendBuf, sizeof(szSendBuf), szSkmCipher);
        strcat_s(szSendBuf, sizeof(szSendBuf), "11180000");
        strcat_s(szSendBuf, sizeof(szSendBuf), "0000000000000000");
        sprintf_s(szRecvBuf, sizeof(szRecvBuf), "%03x%s", strlen(szData) / 2, szData);
        strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);

        strcpy_s(szRespOK, sizeof(szRespOK), "E100");
    } else {
        iSendLen = strlen(szData) / 2;
        iRet = iSendLen;
        iSendLen = 8 - (iSendLen % 8);
        iRet += iSendLen;
        sprintf_s(szRecvBuf, sizeof(szRecvBuf), "%04X%s", iRet, szData);
        memcpy(&szRecvBuf[(iRet - iSendLen) * 2 + 4], "8000000000000000", iSendLen * 2);

        strcpy_s(szSendBuf, sizeof(szSendBuf), SysTranCode_);
        strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
        strcat_s(szSendBuf, sizeof(szSendBuf), szSkmCipher);
        strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    }

    strcpy_s(&szRecvBuf[2], sizeof(szRecvBuf) - 2, szSendBuf);

    iSendLen = strlen(szSendBuf);

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 128;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 129;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }

    if (szKeyType == '1') {
        strcpy_s(szTemp, sizeof(szTemp), "0");
        memcpy(szTemp + 1, szSendBuf + 15, 3);
        HexUtil_HexToBytes(pbTemp, szTemp, 4);
        iSendLen = pbTemp[0] * 256 + pbTemp[1];
        memcpy(szMAC, szSendBuf + 2 + iSendLen * 2, 16);
    } else
        memcpy(szMAC, szSendBuf + 14, 16);

    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szMAC);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    return 0;
}

int32_t CHSMInterface::iKektoKmcSk(char szDataType, int32_t ChipType, char *szCipherSkdek, char *szData, char *szCipherKMC) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "593130304158";
    char szRespOK[] = "Y200";
    char szKeyValue[512] = {0};
    char AppName[512] = {0};
    char szTemp[2048] = {0};
    char szWrite[2048] = {0};

    uint8_t pbTemp[2048] = {0};

    char szKeyVaultFile[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KeyVaultKEKIndex_);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEKSUFFIX);
        sprintf_s(cInfo, sizeof(cInfo), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else {
        sprintf_s(cInfo, sizeof(cInfo), "获取制卡库目录失败", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 7, cInfo, ErrTxt_);
        return 7;
    }

    // GET KEK
    strcpy_s(AppName, sizeof(AppName), "ZEK");
    iRet = GetPrivateProfileStringA(AppName, "Value", "", (char *) pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cInfo, sizeof(cInfo), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", AppName, szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return -1;
    }

    HexUtil_BytesToHex(szKeyValue, pbTemp, iRet);

    HexUtil_BytesToHex(szSendBuf, (const uint8_t *) SysTranCode_, 8);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    if (szDataType == '1')
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB);
    else
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB_LP);

    strcat_s(szSendBuf, sizeof(szSendBuf), ENCRYPTKEY);
    strcat_s(szSendBuf, sizeof(szSendBuf), "58");
    HexUtil_BytesToHex(szTemp, (uint8_t *) szCipherSkdek, 32);
    strcat_s(szSendBuf, sizeof(szSendBuf), szTemp);

    if (ChipType == 0)
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB);
    else
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB_P);
    sprintf_s(szRecvBuf, sizeof(szRecvBuf), "%04d", strlen(szData) / 2);
    HexUtil_BytesToHex(szTemp, (uint8_t *) szRecvBuf, 4);
    sprintf_s(szRecvBuf, sizeof(szRecvBuf), "%s%s", szTemp, szData);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);

    iSendLen = strlen(szSendBuf) / 2;

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    HexUtil_HexToBytes((uint8_t *) &szRecvBuf[2], szSendBuf, iSendLen * 2);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 126;

    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 127;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }

    memset(szTemp, 0, 6);
    memcpy(szTemp, szSendBuf + 14, 4);
    iSendLen = atoi(szTemp);

    HexUtil_BytesToHex(szCipherKMC, (uint8_t *) szSendBuf + 18, iSendLen);

    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szCipherKMC);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);

    return 0;
}

int32_t CHSMInterface::iDecrypt_zek_Manu(char *szDataByZEK, int32_t szDatabyZEKLen, char *szData, int32_t *szDataLen) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szRespOK[] = "E100";
    char szKeyValue[512] = {0};
    char szDataByZEK1[2048] = {0};
    char AppName[512] = {0};
    char szTemp[2048] = {0};
    char szKeyVaultFile[1025] = {0};

    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), "0000001");
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEKSUFFIX);

        sprintf_s(cInfo, sizeof(cInfo), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else {
        sprintf_s(cInfo, sizeof(cInfo), "获取制卡库目录失败", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 7, cInfo, ErrTxt_);
        return 7;
    }

    // GET KEK
    strcpy_s(AppName, sizeof(AppName), "ZEK");
    iRet = GetPrivateProfileStringA(AppName, "Value", "", (char *) pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cInfo, sizeof(cInfo), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", AppName, szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return -1;
    }

    strcpy_s(szSendBuf, sizeof(szSendBuf), SysTranCode_);
    strcat_s(szSendBuf, sizeof(szSendBuf), "E00110X");
    strcat_s(szSendBuf, sizeof(szSendBuf), (char *) pbTemp);
    strcat_s(szSendBuf, sizeof(szSendBuf), "11080000");
    sprintf_s((char *) szRecvBuf, sizeof(szRecvBuf), "%03x%s", szDatabyZEKLen / 2, szDataByZEK);
    strcat_s((char *) szSendBuf, sizeof(szSendBuf), (char *) szRecvBuf);

    strcpy_s(szRespOK, sizeof(szRespOK), "E100");

    strcpy_s(&szRecvBuf[2], sizeof(szRecvBuf) - 2, szSendBuf);

    iSendLen = strlen(szSendBuf);

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 128;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 129;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }

    strcpy_s(szTemp, sizeof(szTemp), "0");
    memcpy(szTemp + 1, szSendBuf + 15, 3);
    HexUtil_HexToBytes(pbTemp, szTemp, 4);
    *szDataLen = pbTemp[0] * 256 + pbTemp[1];

    memcpy(szData, szSendBuf + 18, (pbTemp[0] * 256 + pbTemp[1]) * 2);

    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szData);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);

    return 0;
}

CHSMInterface::~CHSMInterface() {
    if (Socket_ != INVALID_SOCKET) dwHsmDisconnect();
}

int32_t CHSMInterface::iGetKMU(char szKeyType, char *szKmcskCipher, char *szDiverse, char *szKey) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "UKT10";
    char szRespOK[] = "UL00";
    char szKeyValue[512] = {0};
    char AppName[512] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    char szKeyVaultFile[1024] = {0};

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KeyVaultKMUIndex_);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KMUSUFFIX);
        sprintf_s(cInfo, sizeof(cInfo), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else {
        sprintf_s(cInfo, sizeof(cInfo), "获取制卡库目录失败", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 7, cInfo, ErrTxt_);
        return 7;
    }

    strcpy_s(szRecvBuf, sizeof(szRecvBuf), MK_AC);
    strcpy_s(AppName, sizeof(AppName), "MK-AC");

    iRet = GetPrivateProfileStringA(AppName, "Value", "", szKeyValue, sizeof(szKeyValue), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cInfo, sizeof(cInfo), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", AppName, szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return -1;
    }

    strcpy_s(szSendBuf, sizeof(szSendBuf), SysTranCode_);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), "X");
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    strcat_s(szSendBuf, sizeof(szSendBuf), "1");
    strcat_s(szSendBuf, sizeof(szSendBuf), szDiverse);
    strcat_s(szSendBuf, sizeof(szSendBuf), "0");
    strcat_s(szSendBuf, sizeof(szSendBuf), "X");
    strcat_s(szSendBuf, sizeof(szSendBuf), szKmcskCipher);

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    iSendLen = strlen(szSendBuf);
    strcpy_s(&szRecvBuf[2], sizeof(szRecvBuf) - 2, szSendBuf);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 120;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 121;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }

    memcpy(szKey, szSendBuf + 14, 38);

    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szKey);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);

    return 0;
}

int32_t CHSMInterface::iGMDecrypt_zek_Manu(char *szDataByZEK, int32_t szDatabyZEKLen, char *szData, int32_t *szDataLen) {
    char cInfo[1024]{};
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szRespOK[] = "WA00";
    char szKeyValue[100] = {0};
    char szDataByZEK1[2048] = {0};
    char AppName[512] = {0};
    char szTemp[512] = {0};
    char szKeyVaultFile[1025] = {0};

    uint8_t pbTemp[128] = {0}, pbTemp1[128] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), "0000001");
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEKSUFFIX);

        sprintf_s(cInfo, sizeof(cInfo), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
    } else {
        sprintf_s(cInfo, sizeof(cInfo), "获取制卡库目录失败", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 7, cInfo, ErrTxt_);
        return 7;
    }

    // GET KEK
    strcpy_s(AppName, sizeof(AppName), "GMZEK");
    iRet = GetPrivateProfileStringA(AppName, "Value", "", (char *) pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cInfo, sizeof(cInfo), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", AppName, szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return -1;
    }
    iRet = GetPrivateProfileStringA(AppName, "CheckValue", "", (char *) pbTemp1, sizeof(pbTemp1), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cInfo, sizeof(cInfo), "获取密钥校验值失败，请确认路径下是否有对应字段:[%s],CheckValue,%s", AppName,
                  szKeyVaultFile);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return -1;
    }

    strcpy_s(szSendBuf, sizeof(szSendBuf), SysTranCode_);
    strcat_s(szSendBuf, sizeof(szSendBuf), "WA10100A1S");
    strcat_s(szSendBuf, sizeof(szSendBuf), (char *) pbTemp); // 密钥密文

    strcat_s(szSendBuf, sizeof(szSendBuf), (char *) pbTemp1); // 密钥校验值

    sprintf_s((char *) szRecvBuf, sizeof(szRecvBuf), "%04d", szDatabyZEKLen);
    memcpy((uint8_t *) szRecvBuf + 4, szDataByZEK, szDatabyZEKLen);
    memcpy((uint8_t *) szSendBuf + strlen(szSendBuf), szRecvBuf, szDatabyZEKLen + 4);

    strcpy_s(szRespOK, sizeof(szRespOK), "WB00");

    // iSendLen = strlen(szSendBuf);//HEX字符串可能出现00；
    iSendLen = 8 + 10 + 32 + 16 + 4 + szDatabyZEKLen;

    memcpy(szRecvBuf + 2, szSendBuf, iSendLen);

    sprintf_s(cInfo, sizeof(cInfo), "Send data：[%s]", szSendBuf);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, iSendLen, cInfo, ErrTxt_);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *) szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 128;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *) szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 129;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);
        return 2;
    }

    strcpy_s(szTemp, sizeof(szTemp), "0");

    memcpy(szTemp, szSendBuf + 18, szDatabyZEKLen);
    HexUtil_BytesToHex(szData, (uint8_t *) szTemp, szDatabyZEKLen);
    sprintf_s(cInfo, sizeof(cInfo), "Recv data：[%s]", szData);
    fnWriteLog_(ChannelHandle_, IODATA_LEVEL, __FUNCTION__, 1, cInfo, ErrTxt_);

    return 0;
}
