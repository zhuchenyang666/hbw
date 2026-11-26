#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
// KHSMInterface.cpp: implementation of the CKHSMInterface class.
//
//////////////////////////////////////////////////////////////////////

#include "HSMInterface.h"

#include "CDefineFile.h"
#include "CardCrypto.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CHSMInterface::CHSMInterface() {
    memset(m_ip, 0, sizeof(m_ip));
    m_Port = 0;
    m_Socket = INVALID_SOCKET;

    memset(cModuleName, 0, sizeof(cModuleName));
    memset(szLogFile, 0, sizeof(szLogFile));

    memset(szSysTranCode, 0, sizeof(szSysTranCode));
    memset(szApp_Id, 0, sizeof(szApp_Id));
    memset(szNode_Id, 0, sizeof(szNode_Id));
    memset(szDP_Id, 0, sizeof(szDP_Id));
    memset(szKMU_Index, 0, sizeof(szKMU_Index));
    memset(szKMC_Index, 0, sizeof(szKMC_Index));

    memset(szKEK_Index, 0, sizeof(szKEK_Index));
    memset(szMAC_Index, 0, sizeof(szMAC_Index));
    memset(strKEK_Index, 0, sizeof(strKEK_Index));
    memset(strKMC_Index, 0, sizeof(strKMC_Index));
    memset(strKMU_Index, 0, sizeof(strKMU_Index));

    strcpy_s(szSysTranCode, sizeof(szSysTranCode), "06HBCo..");
    strcpy_s(szApp_Id, sizeof(szApp_Id), "01010000");
    strcpy_s(szNode_Id, sizeof(szNode_Id), "01");
    strcpy_s(szDP_Id, sizeof(szDP_Id), "02");
    strcpy_s(szKMU_Index, sizeof(szKMU_Index), "0000001");
    strcpy_s(szKMC_Index, sizeof(szKMC_Index), "0000002");

    strcpy_s(szKEK_Index, sizeof(szKEK_Index), "0000002");
    strcpy_s(szMAC_Index, sizeof(szMAC_Index), "0000001");
    strcpy_s(strKEK_Index, sizeof(strKEK_Index), "0000001");
    strcpy_s(strKMC_Index, sizeof(strKMC_Index), "0000002");
    strcpy_s(strKMU_Index, sizeof(strKMU_Index), "0000001");

    memset(cErrInfo, 0, sizeof(cErrInfo));
    memset(cErrTxt, 0, sizeof(cErrTxt));
}

CHSMInterface::~CHSMInterface() {
}

int32_t CHSMInterface::dwHsmConnect() {
    uint32_t dwRet = 0;

    char szHsmFile[1024] = {0};
    char szHsmName[] = "\\Hsm.ini";
    char szAppName[] = "server";
    char szKeyName[] = "ConnectType";
    char cModuleName[512] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwHsmConnect:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "dwHsmConnect");
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    if (GetModuleFileNameA(GetCurrentModule(), szHsmFile, sizeof(szHsmFile))) {
        *strrchr(szHsmFile, '\\') = '\0';
        strcat_s(szHsmFile, sizeof(szHsmFile), szHsmName);
    } else {
        sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "获取当前制卡库路径失败！");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        return 0;
    }

    m_Port = GetPrivateProfileInt(szAppName, "port", 0, szHsmFile);
    dwRet = GetPrivateProfileString(szAppName, "MAIN", 0, m_ip, sizeof(m_ip), szHsmFile);

    uint16_t version = MAKEWORD(1, 1);
    WSADATA wsaData;

    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "Server IP:%s Server Port:%d", m_ip, m_Port);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    if (WSAStartup(version, &wsaData) != 0) {
        sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "WSAStartup FAIL");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        return -1;
    }

    m_Socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); // ? IP

    if (m_Socket == INVALID_SOCKET) {
        sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "socket HANDLE == SOCKET_ERROR");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        WSACleanup();
        return -2;
    }

    int32_t on = 1;
    if (setsockopt(m_Socket, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof(on)) == -1) {
        sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "setsockopt FAIL");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        closesocket(m_Socket);
        m_Socket = INVALID_SOCKET;
        WSACleanup();
        return -3;
    }

    SOCKADDR_IN serverInfo;
    serverInfo.sin_family = AF_INET;
    serverInfo.sin_addr.s_addr = inet_addr(m_ip);
    serverInfo.sin_port = htons(m_Port);

    int32_t rVal = connect(m_Socket, reinterpret_cast<const sockaddr *>(&serverInfo), sizeof(serverInfo));
    if (rVal == SOCKET_ERROR) {
        closesocket(m_Socket);
        m_Socket = INVALID_SOCKET;
        WSACleanup();

        sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "Connect server Fail");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

        return -4;
    }

    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "Connect server success");
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    return 1;
}

uint32_t CHSMInterface::dwHsmDisconnect() {
    char cModuleName[512] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwHsmDisconnect:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "dwHsmDisconnect");
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    if (m_Socket == INVALID_SOCKET) {
        sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "DisConnect server success");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

        return 0;
    }

    shutdown(m_Socket, 0);

    closesocket(m_Socket);
    WSACleanup();

    m_Socket = INVALID_SOCKET;

    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "%s", "DisConnect server success");
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::SendDataToHost(uint8_t *cDataBuff, int32_t iDataLen) {
    uint8_t logdata[2048] = {0};

    hex_asc_u(cDataBuff, logdata, iDataLen / 2);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "SendDataToHSM: [%s]", logdata);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    if (send(m_Socket, (const char *)cDataBuff, iDataLen, 0) != iDataLen) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "SendDataToHSM FAIL", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        return 0;
    }

    return iDataLen;
}

int32_t CHSMInterface::RecvDataFromHost(uint8_t *cDataBuff, int32_t &iDataLen) {

    memset(m_resvbuffer, 0, sizeof(m_resvbuffer));

    if ((iDataLen = recv(m_Socket, (char *)m_resvbuffer, sizeof(m_resvbuffer), 0)) < 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "RecvDataFromHSM FAIL", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        return 0;
    }

    uint8_t logdata[2048] = {0};
    hex_asc_u((uint8_t *)m_resvbuffer, logdata, iDataLen / 2);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "RecvDataFromHSM:[%s]", logdata);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    memcpy(cDataBuff, m_resvbuffer, iDataLen);

    return iDataLen;
}

int32_t CHSMInterface::iKmc_init(char szKeyType, char *szDiversePAN, char *szKmcCipher) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "58313032";
    char szRespOK[] = "X200";
    char szKeyValue[512] = {0};
    char szAppName[512] = {0};
    char szKeyVaultFile[1024] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "iKmc_init:");

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), strKMC_Index);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KMCSUFFIX);
        sprintf_s(cErrTxt, sizeof(cErrTxt), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取制卡库目录失败", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 1;
    }

    if (szKeyType == '0' || szKeyType == '2') {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), ENCRYPTKEY);
        strcpy_s(szAppName, sizeof(szAppName), "ZEK");
        sprintf_s(cErrTxt, sizeof(cErrTxt), "密钥类型为ZEK:%c", szKeyType);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else if (szKeyType == '1') {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), MACKEY);
        strcpy_s(szAppName, sizeof(szAppName), "ZAK");
        sprintf_s(cErrTxt, sizeof(cErrTxt), "密钥类型为ZAK:%c", szKeyType);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "iKmc_init中密钥类型设置错误，密钥类型设置为:%c", szKeyType);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 8;
    }

    iRet = GetPrivateProfileString(szAppName, "Value", "", (char *)pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", szAppName, szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return -1;
    }

    hex_asc_u(pbTemp, (uint8_t *)szKeyValue, iRet);

    hex_asc_u((uint8_t *)szSysTranCode, (uint8_t *)szSendBuf, 8);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), KEYLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), DIVLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), szDiversePAN);
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    iSendLen = strlen(szSendBuf) / 2;

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    asc_hex_u((uint8_t *)szSendBuf, (uint8_t *)&szRecvBuf[2], iSendLen);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 122;

    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 123;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }

    memcpy(szKmcCipher, szSendBuf + 14, 32);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szKmcCipher);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::iKmc_sk(char szKeyType, char *szKmcCipher, char *szDiverseSk, char *szSkCipher) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "58313031";
    char szRespOK[] = "X200";
    char szKeyValue[512] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "iKmc_sk:");

    if (szKeyType == '0' || (szKeyType == '2')) {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), ENCRYPTKEY);
    } else {
        strcpy_s(szRecvBuf, sizeof(szRecvBuf), MACKEY);
    }

    hex_asc_u((uint8_t *)szKmcCipher, (uint8_t *)szKeyValue, 32);
    hex_asc_u((uint8_t *)szSysTranCode, (uint8_t *)szSendBuf, 8);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), KEYLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), DIVLEN);
    strcat_s(szSendBuf, sizeof(szSendBuf), szDiverseSk);
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    strcat_s(szSendBuf, sizeof(szSendBuf), INITVECTOR);

    iSendLen = strlen(szSendBuf) / 2;

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    asc_hex_u((uint8_t *)szSendBuf, (uint8_t *)&szRecvBuf[2], iSendLen);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 124;

    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 125;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }
    memcpy(szSkCipher, szSendBuf + 14, 32);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szSkCipher);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::iMac_sk(char szKeyType, char *szSkmCipher, char *szData, char *szMAC) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "MS0111X";
    char szRespOK[] = "MT00";
    char szTemp[2048] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "iMac_sk:");

    if (szKeyType == '1') {
        strcpy_s(szSendBuf, sizeof(szSendBuf), szSysTranCode);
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

        strcpy_s(szSendBuf, sizeof(szSendBuf), szSysTranCode);
        strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
        strcat_s(szSendBuf, sizeof(szSendBuf), szSkmCipher);
        strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    }

    strcpy_s(&szRecvBuf[2], sizeof(szRecvBuf) - 2, szSendBuf);

    iSendLen = strlen(szSendBuf);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 128;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 129;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }

    if (szKeyType == '1') {
        strcpy_s(szTemp, sizeof(szTemp), "0");
        memcpy(szTemp + 1, szSendBuf + 15, 3);
        asc_hex_u((uint8_t *)szTemp, pbTemp, 2);
        iSendLen = pbTemp[0] * 256 + pbTemp[1];
        memcpy(szMAC, szSendBuf + 2 + iSendLen * 2, 16);
    } else
        memcpy(szMAC, szSendBuf + 14, 16);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szMAC);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::iKektoKmcSk(char szDataType, int32_t ChipType, char *szCipherSkdek, char *szData,
                                   char *szCipherKMC) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "593130304158";
    char szRespOK[] = "Y200";
    char szKeyValue[512] = {0};
    char szAppName[512] = {0};
    char szTemp[2048] = {0};
    char szWrite[2048] = {0};

    uint8_t pbTemp[2048] = {0};

    char szKeyVaultFile[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "iKektoKmcSk:");

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), strKEK_Index);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEKSUFFIX);
        sprintf_s(cErrTxt, sizeof(cErrTxt), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取制卡库目录失败", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 7, cErrTxt, cErrInfo);
        return 7;
    }

    // GET KEK
    strcpy_s(szAppName, sizeof(szAppName), "ZEK");
    iRet = GetPrivateProfileString(szAppName, "Value", "", (char *)pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", szAppName, szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return -1;
    }

    hex_asc_u(pbTemp, (uint8_t *)szKeyValue, iRet);

    hex_asc_u((uint8_t *)szSysTranCode, (uint8_t *)szSendBuf, 8);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    if (szDataType == '1')
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB);
    else
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB_LP);

    strcat_s(szSendBuf, sizeof(szSendBuf), ENCRYPTKEY);
    strcat_s(szSendBuf, sizeof(szSendBuf), "58");
    hex_asc_u((uint8_t *)szCipherSkdek, (uint8_t *)szTemp, 32);
    strcat_s(szSendBuf, sizeof(szSendBuf), szTemp);

    if (ChipType == 0)
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB);
    else
        strcat_s(szSendBuf, sizeof(szSendBuf), DES_ECB_P);
    sprintf_s(szRecvBuf, sizeof(szRecvBuf), "%04d", strlen(szData) / 2);
    hex_asc_u((uint8_t *)szRecvBuf, (uint8_t *)szTemp, 4);
    sprintf_s(szRecvBuf, sizeof(szRecvBuf), "%s%s", szTemp, szData);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);

    iSendLen = strlen(szSendBuf) / 2;

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    asc_hex_u((uint8_t *)szSendBuf, (uint8_t *)&szRecvBuf[2], iSendLen);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 126;

    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 127;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }

    memset(szTemp, 0, 6);
    memcpy(szTemp, szSendBuf + 14, 4);
    iSendLen = atoi(szTemp);

    hex_asc_u((uint8_t *)szSendBuf + 18, (uint8_t *)szCipherKMC, iSendLen);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szCipherKMC);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::iDecrypt_zek_Manu(char *szDataByZEK, int32_t szDatabyZEKLen, char *szData, int32_t *szDataLen) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szRespOK[] = "E100";
    char szKeyValue[512] = {0};
    char szDataByZEK1[2048] = {0};
    char szAppName[512] = {0};
    char szTemp[2048] = {0};
    char szKeyVaultFile[1025] = {0};

    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "iDecrypt_zek_Manu:");

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), "0000001");
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEKSUFFIX);

        sprintf_s(cErrTxt, sizeof(cErrTxt), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取制卡库目录失败", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 7, cErrTxt, cErrInfo);
        return 7;
    }

    // GET KEK
    strcpy_s(szAppName, sizeof(szAppName), "ZEK");
    iRet = GetPrivateProfileString(szAppName, "Value", "", (char *)pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", szAppName, szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return -1;
    }

    strcpy_s(szSendBuf, sizeof(szSendBuf), szSysTranCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), "E00110X");
    strcat_s(szSendBuf, sizeof(szSendBuf), (char *)pbTemp);
    strcat_s(szSendBuf, sizeof(szSendBuf), "11080000");
    sprintf_s((char *)szRecvBuf, sizeof(szRecvBuf), "%03x%s", szDatabyZEKLen / 2, szDataByZEK);
    strcat_s((char *)szSendBuf, sizeof(szSendBuf), (char *)szRecvBuf);

    strcpy_s(szRespOK, sizeof(szRespOK), "E100");

    strcpy_s(&szRecvBuf[2], sizeof(szRecvBuf) - 2, szSendBuf);

    iSendLen = strlen(szSendBuf);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 128;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 129;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }

    strcpy_s(szTemp, sizeof(szTemp), "0");
    memcpy(szTemp + 1, szSendBuf + 15, 3);
    asc_hex_u((uint8_t *)szTemp, pbTemp, 2);
    *szDataLen = pbTemp[0] * 256 + pbTemp[1];

    memcpy(szData, szSendBuf + 18, (pbTemp[0] * 256 + pbTemp[1]) * 2);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szData);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::iGetKMU(char szKeyType, char *szKmcskCipher, char *szDiverse, char *szKey) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szSvrCode[] = "UKT10";
    char szRespOK[] = "UL00";
    char szKeyValue[512] = {0};
    char szAppName[512] = {0};
    uint8_t pbTemp[2048] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    char szKeyVaultFile[1024] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "iGetKMU:");

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), strKMU_Index);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KMUSUFFIX);
        sprintf_s(cErrTxt, sizeof(cErrTxt), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取制卡库目录失败", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 7, cErrTxt, cErrInfo);
        return 7;
    }

    strcpy_s(szRecvBuf, sizeof(szRecvBuf), MK_AC);
    strcpy_s(szAppName, sizeof(szAppName), "MK-AC");

    iRet = GetPrivateProfileString(szAppName, "Value", "", szKeyValue, sizeof(szKeyValue), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", szAppName, szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return -1;
    }

    strcpy_s(szSendBuf, sizeof(szSendBuf), szSysTranCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szSvrCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), szRecvBuf);
    strcat_s(szSendBuf, sizeof(szSendBuf), "X");
    strcat_s(szSendBuf, sizeof(szSendBuf), szKeyValue);
    strcat_s(szSendBuf, sizeof(szSendBuf), "1");
    strcat_s(szSendBuf, sizeof(szSendBuf), szDiverse);
    strcat_s(szSendBuf, sizeof(szSendBuf), "0");
    strcat_s(szSendBuf, sizeof(szSendBuf), "X");
    strcat_s(szSendBuf, sizeof(szSendBuf), szKmcskCipher);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    iSendLen = strlen(szSendBuf);
    strcpy_s(&szRecvBuf[2], sizeof(szRecvBuf) - 2, szSendBuf);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 120;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 121;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }

    memcpy(szKey, szSendBuf + 14, 38);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szKey);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);

    return 0;
}

int32_t CHSMInterface::iGMDecrypt_zek_Manu(char *szDataByZEK, int32_t szDatabyZEKLen, char *szData,
                                           int32_t *szDataLen) {
    char szSendBuf[2048] = {0};
    char szRecvBuf[2048] = {0};
    char szRespOK[] = "WA00";
    char szKeyValue[100] = {0};
    char szDataByZEK1[2048] = {0};
    char szAppName[512] = {0};
    char szTemp[512] = {0};
    char szKeyVaultFile[1025] = {0};
    // char    cModuleName[512]     = {0};

    uint8_t pbTemp[128] = {0}, pbTemp1[128] = {0};

    int32_t iRet = 0;
    int32_t iSendLen = 0;
    int32_t iRecvLen = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "iGMDecrypt_zek_Manu:");

    if (GetModuleFileNameA(GetCurrentModule(), szKeyVaultFile, sizeof(szKeyVaultFile))) {
        *strrchr(szKeyVaultFile, '\\') = '\0';
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEYVAULTNAME);
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), "0000001");
        strcat_s(szKeyVaultFile, sizeof(szKeyVaultFile), KEKSUFFIX);

        sprintf_s(cErrTxt, sizeof(cErrTxt), "目录配置文件路径为：%s", szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    } else {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取制卡库目录失败", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 7, cErrTxt, cErrInfo);
        return 7;
    }

    // GET KEK
    strcpy_s(szAppName, sizeof(szAppName), "GMZEK");
    iRet = GetPrivateProfileString(szAppName, "Value", "", (char *)pbTemp, sizeof(pbTemp), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取密钥密文失败，请确认路径下是否有对应字段:[%s],Value,%s", szAppName, szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return -1;
    }
    iRet = GetPrivateProfileString(szAppName, "CheckValue", "", (char *)pbTemp1, sizeof(pbTemp1), szKeyVaultFile);
    if (iRet == 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "获取密钥校验值失败，请确认路径下是否有对应字段:[%s],CheckValue,%s", szAppName,
                szKeyVaultFile);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return -1;
    }

    strcpy_s(szSendBuf, sizeof(szSendBuf), szSysTranCode);
    strcat_s(szSendBuf, sizeof(szSendBuf), "WA10100A1S");
    strcat_s(szSendBuf, sizeof(szSendBuf), (char *)pbTemp); // 密钥密文

    strcat_s(szSendBuf, sizeof(szSendBuf), (char *)pbTemp1); // 密钥校验值

    sprintf_s((char *)szRecvBuf, sizeof(szRecvBuf), "%04d", szDatabyZEKLen);
    memcpy((uint8_t *)szRecvBuf + 4, szDataByZEK, szDatabyZEKLen);
    memcpy((uint8_t *)szSendBuf + strlen(szSendBuf), szRecvBuf, szDatabyZEKLen + 4);

    strcpy_s(szRespOK, sizeof(szRespOK), "WB00");

    // iSendLen = strlen(szSendBuf);//HEX字符串可能出现00；
    iSendLen = 8 + 10 + 32 + 16 + 4 + szDatabyZEKLen;

    memcpy(szRecvBuf + 2, szSendBuf, iSendLen);

    sprintf_s(cErrTxt, sizeof(cErrTxt), "Send data：[%s]", szSendBuf);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, iSendLen, cErrTxt, cErrInfo);

    memcpy(pbTemp, &iSendLen, 4);
    szRecvBuf[0] = pbTemp[1];
    szRecvBuf[1] = pbTemp[0];

    iSendLen += 2;

    iRet = SendDataToHost((uint8_t *)szRecvBuf, iSendLen);
    if (iRet <= 0)
        return 128;

    memset(szSendBuf, 0, sizeof(szSendBuf));
    iRet = RecvDataFromHost((uint8_t *)szSendBuf, iRecvLen);
    if (iRet <= 0)
        return 129;

    if (memcmp(szSendBuf + 10, szRespOK, 4) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data:[%s],sucess status:[%s], status erro", &szSendBuf[2], szRespOK);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
        return 2;
    }

    strcpy_s(szTemp, sizeof(szTemp), "0");

    memcpy(szTemp, szSendBuf + 18, szDatabyZEKLen);
    hex_asc_u((uint8_t *)szTemp, (uint8_t *)szData, szDatabyZEKLen);
    sprintf_s(cErrTxt, sizeof(cErrTxt), "Recv data：[%s]", szData);
    fnWriteLogType(m_nChannelHandle, IODATA_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);

    return 0;
}
