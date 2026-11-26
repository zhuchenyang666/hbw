#include "HBW0001.h"
#include <cstdint>
#include <cstdio>
#include "CCommFuntion.h"
#include "CDefineFile.h"
#include "CExterFuntion.h"
#include "CardCrypto.h"
#include "READER.h"

#if defined(_MSC_VER) && defined(_M_IX86)
// Preserve the public name while retaining the x86 __stdcall ABI.
#pragma comment(linker, "/EXPORT:MakeCard_Run=_MakeCard_Run@32")
#endif

static constexpr size_t outputBufferSize = 1024;

static int32_t __stdcall MakeCard_PersonalIC(CREADER &Card, uint8_t *pData, uint8_t *pDataRFU, uint8_t *pDataRecv, char *cErrTxt) {
    int32_t nDataLen = 0;
    uint32_t dwRet = 0;
    uint8_t bSafeLevel = 1;

    uint8_t pbData[19856]{};
    uint8_t ptempdata_hex[19856]{};
    char ptempdata_asc[19856]{};
    char cModuleName[512]{};
    char cErrInfo[1024]{};
    uint8_t IC_Data[19856]{};
    uint32_t dwLen = 0;
    uint8_t pbDataName[40]{}, pbCardNo[20]{};

    uint8_t pData1[10000]{};
    uint8_t pData2[10000]{};
    uint8_t pData3[10000]{};
    uint8_t pData4[10000]{};
    uint8_t pData5[10000]{};
    uint8_t pData6[10000]{};
    uint8_t pData7[10000]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "MakeCard_Personal");
    strcpy_s(cErrTxt, outputBufferSize, "MakeCard_Personal");
    Card.fnWriteLogType(Card.m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    // 获取个人化数据ASCII及其数据长度
    const char *start = strstr(reinterpret_cast<const char *>(pData), "<CARDDATA>");
    if (start) {
        start += sizeof("<CARDDATA>") - 1;
        const char *end = strstr(start, "</CARDDATA>");
        if (end && end - start < sizeof(ptempdata_asc)) {
            nDataLen = static_cast<int32_t>(end - start);
            memcpy(ptempdata_asc, start, nDataLen);
        }
    }

    if (nDataLen <= 0 || nDataLen > 19856) {
        strcpy_s(cErrTxt, outputBufferSize, "个人化数据为空或个人化数据长度大于数组上限：9856");
        Card.fnWriteLogType(Card.m_nChannelHandle, NORMAL_LEVEL, cModuleName, 11, cErrTxt, cErrInfo);
        return 11;
    }
    pData = (uint8_t *)ptempdata_asc;

    // 获取卡片个人化数据
    dwRet = Card.dwGetCardData_JN((char *)pData, nDataLen, pData1, pData2, pData3, pData4, pData5, pData6, pData7);
    if (dwRet != 0)
        return dwRet;

    // 借记应用
    Card.bGetTag_ZY1(pData1, strlen((char *)pData1));

    // 电子现金
    Card.bGetTag_ZY2(pData2, strlen((char *)pData2));

    // 非接应用
    Card.bGetTag_ZY3(pData3, strlen((char *)pData3));

    // 国密借记应用
    Card.bGetTag_ZY4(pData4, strlen((char *)pData4));

    // 国密电子现金
    Card.bGetTag_ZY5(pData5, strlen((char *)pData5));

    // 国密非接触应用
    Card.bGetTag_ZY6(pData6, strlen((char *)pData6));

    // 小额支付扩展应用
    Card.bGetTag_ZY7(pData7, strlen((char *)pData7));

    Card.bGetDGI();

    if (Card.iChipType == HD_V3250_CARD) {
        dwRet = Card.dwInstall_HDV3250_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 17;

        dwRet = Card.dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 18;

        dwRet = Card.dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 19;

        dwRet = Card.dwInitDC_HD175_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 20;

        if (Card.iConnectType == 2) {
            dwRet = Card.dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 22;
        }
    } else if (Card.iChipType == THD89_JAVA_CARD) // THD89-2108
    {
        dwRet = Card.dwInstall_THD89JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 30;

        dwRet = Card.dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 31;

        dwRet = Card.dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 32;

        dwRet = Card.dwInitDC_THD89JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 33;

        if (Card.iConnectType == 2) {
            // dwRet = Card.dwSetCPLC(bSafeLevel,"F");
            // if (dwRet != 0x0)	return 34;

            dwRet = Card.dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 35;
        }
    } else if (Card.iChipType == DTJAVA_SB_CARD) {
        dwRet = Card.dwInstall_DT_SB(bSafeLevel);
        if (dwRet != 0x0)
            return 17;

        dwRet = Card.dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 18;

        dwRet = Card.dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 19;

        dwRet = Card.dwInitDC_DT(bSafeLevel);
        if (dwRet != 0x0)
            return 20;

        if (Card.iConnectType == 2) {
            // dwRet = Card.dwSetCPLC(bSafeLevel, "F");
            // if (dwRet != 0x0)	return 22;

            dwRet = Card.dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 22;
        }
    } else if (Card.iChipType == FM_JAVA_CARD) {
        bSafeLevel = 0;
        dwRet = Card.dwInstall_FM1280_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 17;

        dwRet = Card.dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 18;

        dwRet = Card.dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 19;

        dwRet = Card.dwInitDC_FM_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 20;

        if (Card.iConnectType == 2) {
            dwRet = Card.dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 22;
        }
    }
    /*	if (Card.iChipType == HDJAVA_01Plus293_CARD)  //9872B-01Plus293 双算法
            {
                    dwRet = Card.dwInstall_HD01Plus293_JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 17;

                    dwRet = Card.dwInitEC(bSafeLevel);
                    if (dwRet != 0x0)	return 18;

                    dwRet = Card.dwInitQC(bSafeLevel);
                    if (dwRet != 0x0)	return 19;

                    dwRet = Card.dwInitDC_HD175_JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 20;

                    dwRet = Card.dwSetCPLC(bSafeLevel,"F");
                    if (dwRet != 0x0)	return 21;

                    if (Card.iConnectType == 2)
                    {
                            dwRet = Card.dwPutKey(bSafeLevel);
                            if (dwRet != 0x0)	return 22;
                    }
            }
            else if (Card.iChipType == HD01_pro_V33B0_CARD)
            {
                    dwRet = Card.dwInstall_PRO_V33B0(bSafeLevel);
                    if (dwRet != 0x0)	return 17;

                    dwRet = Card.dwInitEC(bSafeLevel);
                    if (dwRet != 0x0)	return 18;

                    dwRet = Card.dwInitQC(bSafeLevel);
                    if (dwRet != 0x0)	return 19;

                    dwRet = Card.dwInitDC_HD175_JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 20;

                    dwRet = Card.dwSetCPLC(bSafeLevel,"F");
                    if (dwRet != 0x0)	return 21;

                    if (Card.iConnectType == 2)
                    {
                            dwRet = Card.dwPutKey(bSafeLevel);
                            if (dwRet != 0x0)	return 22;
                    }
            }
            else if (Card.iChipType == THD89_E2560135_CARD)//0135
            {
                    dwRet = Card.dwInstall_THDJAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 17;

                    dwRet = Card.dwInitEC(bSafeLevel);
                    if (dwRet != 0x0)	return 18;

                    dwRet = Card.dwInitQC(bSafeLevel);
                    if (dwRet != 0x0)	return 19;

                    dwRet = Card.dwInitDC_THD89JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 20;

                    dwRet = Card.dwSetCPLC(bSafeLevel,"F");
                    if (dwRet != 0x0)	return 21;

                    if (Card.iConnectType == 2)
                    {
                            dwRet = Card.dwPutKey(bSafeLevel);
                            if (dwRet != 0x0)	return 22;
                    }
            }*/
    // 	else if (Card.iChipType == THD89_E304_CARD)
    // 	{
    // 		dwRet = Card.dwInstall_THD_E304_JAVA(bSafeLevel);
    // 		if (dwRet != 0x0)	return 17;
    //
    // 		dwRet = Card.dwInitEC(bSafeLevel);
    // 		if (dwRet != 0x0)	return 18;
    //
    // 		dwRet = Card.dwInitQC(bSafeLevel);
    // 		if (dwRet != 0x0)	return 19;
    //
    // 		dwRet = Card.dwInitDC_THD89JAVA(bSafeLevel);
    // 		if (dwRet != 0x0)	return 20;
    //
    // 		dwRet = Card.dwSetCPLC(bSafeLevel,"F");
    // 		if (dwRet != 0x0)	return 21;
    //
    // 		if (Card.iConnectType == 2)
    // 		{
    // 			dwRet = Card.dwPutKey(bSafeLevel);
    // 			if (dwRet != 0x0)	return 22;
    // 		}
    // 	}

    else {
        sprintf_s(cErrTxt, outputBufferSize, "芯片类型设置错误,目前不支持该卡种，设置芯片类型为：%x", Card.iChipType);
        Card.fnWriteLogType(Card.m_nChannelHandle, NORMAL_LEVEL, cModuleName, 23, cErrTxt, cErrInfo);
        return 23;
    }

    strcpy_s(cErrTxt, outputBufferSize, "MakeCard Succeed!!!");
    Card.fnWriteLogType(Card.m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    return EXEC_SUCCESS;
}

extern "C" MAKECARD_EXPORT int32_t __stdcall MakeCard_Run(char *cWorkData, int32_t nChannelID,
                                                          WRITECARDTYPE pWriteCard, WRITELOGTYPE pWriteLog,
                                                          uint8_t *pData, uint8_t *pDataRFU,
                                                          uint8_t *pDataRecv, char *cErrTxt) {
    // 输出函数模块变量名称
    char cModuleName[512]{};

    // 输出错误信息描述变量
    char cErrInfo[1024]{};

    // 函数执行状态接收变量
    int32_t dwRet = 0;

    // 创建Reader的一个实例，并在该实例中创建加密机的一个实例
    CREADER Card;

    // 执行读卡器指令的回调函数接口指针
    Card.fnCardCommand = pWriteCard;

    // 写日志回调函数接口指针
    Card.fnWriteLogType = pWriteLog;
    Card.m_hsm.fnWriteLogType = pWriteLog;

    // 回调函数句柄或读卡器端口
    Card.m_nChannelHandle = nChannelID;
    Card.m_hsm.m_nChannelHandle = nChannelID;

    // 赋值函数名称
    strcpy_s(cModuleName, sizeof(cModuleName), "MakeCard_Run:");
    strcpy_s(cErrTxt, outputBufferSize, "MakeCard_Run");
    Card.fnWriteLogType(Card.m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    // 获取连接类型，0：不连接机密级，1:连接加密机但不更改生命周期及PUTKEY, 2：连接加密机，修改生命周期，putkey
    Card.iConnectType = GetPrivateProfileInt(Card.szAppName, Card.szKeyName, 1, Card.szHsmFile);

    // 获取配置文件设置的个人化芯片类型，默认类型为HBjava，类型为：3
    Card.iChipType = GetPrivateProfileInt(Card.szAppName, "ChipType", 3, Card.szHsmFile);

    // 如连接加密机，在个人化接口调用前，连接加密机
    if (Card.iConnectType != 0) {
        Card.iSockId = Card.m_hsm.dwHsmConnect();
        if (Card.iSockId <= 0) {
            if (pDataRecv)
                sprintf_s(reinterpret_cast<char *>(pDataRecv), outputBufferSize, "HSMIP:%s HSMPORT: %d",
                          Card.m_hsm.m_ip, Card.m_hsm.m_Port);
            sprintf_s(cErrTxt, outputBufferSize, "连接加密机失败,错误代码：%x,HSMIP:%s HSMPORT: %d",
                      Card.iSockId, Card.m_hsm.m_ip, Card.m_hsm.m_Port);
            Card.fnWriteLogType(nChannelID, NORMAL_LEVEL, cModuleName, 2, cErrTxt, cErrInfo);
            return 2;
        }
    }

    // 卡片数据处理及个人化接口
    dwRet = MakeCard_PersonalIC(Card, pData, pDataRFU, pDataRecv, cErrTxt);

    // 如连接加密机，在个人化接口调返回后，断开加密机
    if (Card.iConnectType != 0) {
        if (Card.iSockId > 0)
            Card.m_hsm.dwHsmDisconnect();

        Card.iSockId = 0;
    }

    return dwRet;
}

int32_t __stdcall MakeCard_Run_New(WRITECARDTYPE pWriteCard, WRITELOGTYPE pWriteLog, uint8_t *pData, char *cErrTxt) {
    return MakeCard_Run(nullptr, 0, pWriteCard, pWriteLog, pData, nullptr, nullptr, cErrTxt);
}
