#include <cstdint>
#include <cstdio>
#include "READER.h"
#include "CardCrypto.h"
#include "HexUtil.h"
#include "CDefineFile.h"
#include "CCommFuntion.h"
#include "symmetry/sm4.h"

CREADER::CREADER(WRITECARD_PTR writeCard, WRITELOG_PTR writeLog, uint64_t channelHandle, char *errTxt)
    : fnWriteLog_(writeLog), fnWriteCard_(writeCard), ErrTxt_(errTxt), ChannelHandle_(channelHandle) {
}

int32_t CREADER::MakeCard_PersonalIC(const char *pData, const char *pDataRFU, char *pDataRecv) {
    if (ConnectType_ != 0 && !Hsm_) {
        sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d HSM interface is not initialized", __FUNCTION__, __LINE__);
        return 3;
    }
    int32_t nDataLen = 0;
    uint32_t dwRet = 0;
    uint8_t bSafeLevel = 1;

    uint8_t pbData[19856]{};
    uint8_t ptempdata_hex[19856]{};
    char ptempdata_asc[19856]{};

    char cInfo[1024]{};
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

    strcpy_s(cInfo, MAX_BUF_SIZE, "MakeCard_Personal");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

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
        strcpy_s(cInfo, MAX_BUF_SIZE, "个人化数据为空或个人化数据长度大于数组上限：9856");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 11, cInfo, ErrTxt_);
        return 11;
    }
    pData = ptempdata_asc;

    // 获取卡片个人化数据
    dwRet = dwGetCardData_JN((char *) pData, nDataLen, pData1, pData2, pData3, pData4, pData5, pData6, pData7);
    if (dwRet != 0)
        return dwRet;

    // 借记应用
    bGetTag_ZY1(pData1, strlen((char *) pData1));

    // 电子现金
    bGetTag_ZY2(pData2, strlen((char *) pData2));

    // 非接应用
    bGetTag_ZY3(pData3, strlen((char *) pData3));

    // 国密借记应用
    bGetTag_ZY4(pData4, strlen((char *) pData4));

    // 国密电子现金
    bGetTag_ZY5(pData5, strlen((char *) pData5));

    // 国密非接触应用
    bGetTag_ZY6(pData6, strlen((char *) pData6));

    // 小额支付扩展应用
    bGetTag_ZY7(pData7, strlen((char *) pData7));

    bGetDGI();

    if (ChipType_ == HD_V3250_CARD) {
        dwRet = dwInstall_HDV3250_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 17;

        dwRet = dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 18;

        dwRet = dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 19;

        dwRet = dwInitDC_HD175_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 20;

        if (ConnectType_ == 2) {
            dwRet = dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 22;
        }
    } else if (ChipType_ == THD89_JAVA_CARD) // THD89-2108
    {
        dwRet = dwInstall_THD89JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 30;

        dwRet = dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 31;

        dwRet = dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 32;

        dwRet = dwInitDC_THD89JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 33;

        if (ConnectType_ == 2) {
            // dwRet = dwSetCPLC(bSafeLevel,"F");
            // if (dwRet != 0x0)	return 34;

            dwRet = dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 35;
        }
    } else if (ChipType_ == DTJAVA_SB_CARD) {
        dwRet = dwInstall_DT_SB(bSafeLevel);
        if (dwRet != 0x0)
            return 17;

        dwRet = dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 18;

        dwRet = dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 19;

        dwRet = dwInitDC_DT(bSafeLevel);
        if (dwRet != 0x0)
            return 20;

        if (ConnectType_ == 2) {
            // dwRet = dwSetCPLC(bSafeLevel, "F");
            // if (dwRet != 0x0)	return 22;

            dwRet = dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 22;
        }
    } else if (ChipType_ == FM_JAVA_CARD) {
        bSafeLevel = 0;
        dwRet = dwInstall_FM1280_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 17;

        dwRet = dwInitEC(bSafeLevel);
        if (dwRet != 0x0)
            return 18;

        dwRet = dwInitQC(bSafeLevel);
        if (dwRet != 0x0)
            return 19;

        dwRet = dwInitDC_FM_JAVA(bSafeLevel);
        if (dwRet != 0x0)
            return 20;

        if (ConnectType_ == 2) {
            dwRet = dwPutKey(bSafeLevel);
            if (dwRet != 0x0)
                return 22;
        }
    }
    /*	if (ChipType_ == HDJAVA_01Plus293_CARD)  //9872B-01Plus293 双算法
     *	{
                    dwRet = dwInstall_HD01Plus293_JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 17;

                    dwRet = dwInitEC(bSafeLevel);
                    if (dwRet != 0x0)	return 18;

                    dwRet = dwInitQC(bSafeLevel);
                    if (dwRet != 0x0)	return 19;

                    dwRet = dwInitDC_HD175_JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 20;

                    dwRet = dwSetCPLC(bSafeLevel,"F");
                    if (dwRet != 0x0)	return 21;

                    if (ConnectType_ == 2)
                    {
                            dwRet = dwPutKey(bSafeLevel);
                            if (dwRet != 0x0)	return 22;
                    }
            }
            else if (ChipType_ == HD01_pro_V33B0_CARD)
            {
                    dwRet = dwInstall_PRO_V33B0(bSafeLevel);
                    if (dwRet != 0x0)	return 17;

                    dwRet = dwInitEC(bSafeLevel);
                    if (dwRet != 0x0)	return 18;

                    dwRet = dwInitQC(bSafeLevel);
                    if (dwRet != 0x0)	return 19;

                    dwRet = dwInitDC_HD175_JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 20;

                    dwRet = dwSetCPLC(bSafeLevel,"F");
                    if (dwRet != 0x0)	return 21;

                    if (ConnectType_ == 2)
                    {
                            dwRet = dwPutKey(bSafeLevel);
                            if (dwRet != 0x0)	return 22;
                    }
            }
            else if (ChipType_ == THD89_E2560135_CARD)//0135
            {
                    dwRet = dwInstall_THDJAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 17;

                    dwRet = dwInitEC(bSafeLevel);
                    if (dwRet != 0x0)	return 18;

                    dwRet = dwInitQC(bSafeLevel);
                    if (dwRet != 0x0)	return 19;

                    dwRet = dwInitDC_THD89JAVA(bSafeLevel);
                    if (dwRet != 0x0)	return 20;

                    dwRet = dwSetCPLC(bSafeLevel,"F");
                    if (dwRet != 0x0)	return 21;

                    if (ConnectType_ == 2)
                    {
                            dwRet = dwPutKey(bSafeLevel);
                            if (dwRet != 0x0)	return 22;
                    }
            }*/
    /*else if (ChipType_ == THD89_E304_CARD)
    {
        dwRet = dwInstall_THD_E304_JAVA(bSafeLevel);
        if (dwRet != 0x0)	return 17;

        dwRet = dwInitEC(bSafeLevel);
        if (dwRet != 0x0)	return 18;

        dwRet = dwInitQC(bSafeLevel);
        if (dwRet != 0x0)	return 19;

        dwRet = dwInitDC_THD89JAVA(bSafeLevel);
        if (dwRet != 0x0)	return 20;

        dwRet = dwSetCPLC(bSafeLevel,"F");
        if (dwRet != 0x0)	return 21;

        if (ConnectType_ == 2)
        {
            dwRet = dwPutKey(bSafeLevel);
            if (dwRet != 0x0)	return 22;
        }
    }*/

    else {
        sprintf_s(cInfo, MAX_BUF_SIZE, "芯片类型设置错误,目前不支持该卡种，设置芯片类型为：%x", ChipType_);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 23, cInfo, ErrTxt_);
        return 23;
    }

    strcpy_s(cInfo, MAX_BUF_SIZE, "MakeCard Succeed!!!");
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    return EXEC_SUCCESS;
}

bool CREADER::LoadConfig(const char *configPath) {
    //空路径
    if (!configPath || !*configPath) {
        sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d config.ini path is empty", __FUNCTION__, __LINE__);
        return false;
    }
    //路径长度>260
    const size_t pathLength = strlen(configPath);
    if (pathLength >= MAX_PATH) {
        sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d config.ini path is too long", __FUNCTION__, __LINE__);
        return false;
    }
    //读取配置文件失败
    if (GetFileAttributesA(configPath) == INVALID_FILE_ATTRIBUTES) {
        sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d Load config.ini failed", __FUNCTION__, __LINE__);
        return false;
    }

    //验证所有的key 满足hex条件
    struct SKeyItem {
        const char *Name;
        uint8_t *Value;
    };
    const SKeyItem items[] = {
        {CONFIG_KEY_MK_ENC, CardKeyEnc_},
        {CONFIG_KEY_MK_MAC, CardKeyMac_},
        {CONFIG_KEY_MK_DEK, CardKeyDek_},
        {CONFIG_KEY_KMC, CardKeyKMC_},
        {CONFIG_KEY_TRAN, TranKey_},
        {CONFIG_KEY_TRAN_GM, TranGMKey_},
    };

    //遍历所有的[keys]所有的key
    for (const SKeyItem &item: items) {
        char keyHex[64];
        // 缺键时接口会把默认值抄进缓冲区，用哨兵值区分“缺键”和“空值”。
        const DWORD n = GetPrivateProfileStringA(CONFIG_SECTION_KEYS, item.Name, "\x01", keyHex, sizeof(keyHex), configPath);
        // 1 字段缺失
        if (n == 0 || keyHex[0] == '\x01') {
            sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d config.ini [keys] %s missing", __FUNCTION__, __LINE__, item.Name);
            return false;
        }
        const size_t nLen = n;
        // 2 接受16 字节  24 字节 的密钥。且是hex DES算法
        if (nLen != 32 && nLen != 48) {
            sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d config.ini [keys] %s length invalid", __FUNCTION__, __LINE__, item.Name);
            return false;
        }
        // 3 非法hex
        for (size_t i = 0; i < nLen; ++i) {
            const char ch = keyHex[i];
            if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F') || (ch >= 'a' && ch <= 'f'))) {
                sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d config.ini [keys] %s content invalid", __FUNCTION__, __LINE__, item.Name);
                return false;
            }
        }
        //hex 转 bytes
        HexUtil_HexToBytes(item.Value, keyHex, nLen);
    }

    // 获取连接类型，0：不连接机密级，1:连接加密机但不更改生命周期及PUTKEY, 2：连接加密机，修改生命周期，putkey 默认不连接加密机
    ConnectType_ = GetPrivateProfileIntA(CONFIG_SECTION_SERVER, CONFIG_KEY_CONNECT_TYPE, 0, configPath);
    // 获取配置文件设置的个人化芯片类型，默认类型为HB java，类型为：3
    ChipType_ = GetPrivateProfileIntA(CONFIG_SECTION_SERVER, CONFIG_KEY_CHIP_TYPE, 3, configPath);
    // 操作成功日志
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, "Load config.ini succeeded", ErrTxt_);

    return true;
}

uint32_t CREADER::CardCommand(const char *pbCmd, char *pbResp, size_t respSize) {
    char cInfo[1024]{};
    char resp[1024]{};

    char cOutData[1024]{};

    int32_t iInLen = 0x00;
    uint32_t iOutLen = 0x00;

    uint32_t iRetCode = 0;

    _snprintf_s(cInfo, sizeof(cInfo), _TRUNCATE, "SendApdu:[%s]", pbCmd);
    fnWriteLog_(ChannelHandle_, APDUCMD_LEVEL, __FUNCTION__, iRetCode, cInfo, ErrTxt_);

    iInLen = strlen(pbCmd);

    iRetCode = fnWriteCard_(WorkData_, ChannelHandle_, iInLen, pbCmd, &iOutLen, cOutData, ErrTxt_);
    cOutData[sizeof(cOutData) - 1] = '\0';
    if (iRetCode != EXEC_SUCCESS) {
        _snprintf_s(cInfo, sizeof(cInfo), _TRUNCATE, "%s", pbCmd);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

        sprintf_s(cInfo, sizeof(cInfo), "%s", cOutData);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
        return iRetCode;
    }
    if (iOutLen < 4 || static_cast<size_t>(iOutLen) >= sizeof(cOutData)) {
        sprintf_s(cInfo, sizeof(cInfo), "APDU command Resp Data Status Exception!", pbCmd);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, iRetCode, cInfo, ErrTxt_);

        _snprintf_s(cInfo, sizeof(cInfo), _TRUNCATE, "Output data is [%s]", cOutData);
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, iRetCode, cInfo, ErrTxt_);

        sprintf_s(cInfo, sizeof(cInfo), "Execute reader [No %03llu] APDU command Exception!",
                  static_cast<unsigned long long>(ChannelHandle_));
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 2, cInfo, ErrTxt_);

        return 2;
    }

    _snprintf_s(cInfo, sizeof(cInfo), _TRUNCATE, "Output data is [%s]", cOutData);
    fnWriteLog_(ChannelHandle_, APDUCMD_LEVEL, __FUNCTION__, iRetCode, cInfo, ErrTxt_);

    if (_strnicmp(pbCmd, "RESET", 5) != 0) {
        char cardStatus[1024]{};
        uint8_t icWrite[1024]{};
        uint32_t status = 0;

        HexUtil_HexToBytes(icWrite, (&cOutData[iOutLen - 4]), 4);

        cardStatus[0] = icWrite[1];
        cardStatus[1] = icWrite[0];
        memcpy(&status, &cardStatus, 2);

        if (status == 0x9000) {
            iRetCode = 0;
        } else if ((status & 0xFF00) == 0X6100) {
            sprintf_s(cInfo, sizeof(cInfo), "APDU command [%s] execute success!", pbCmd);
            fnWriteLog_(ChannelHandle_, APDUCMD_LEVEL, __FUNCTION__, EXEC_SUCCESS, cInfo, ErrTxt_);

            sprintf_s(cardStatus, sizeof(cardStatus), "00C00000%s", &cOutData[iOutLen - 2]);
            iRetCode = CardCommand(cardStatus, pbResp, respSize);
            return iRetCode;
        } else if ((status & 0xFF00) == 0X6C00) {
            sprintf_s(cInfo, sizeof(cInfo), "APDU command [%s] execute success!", pbCmd);
            fnWriteLog_(ChannelHandle_, APDUCMD_LEVEL, __FUNCTION__, EXEC_SUCCESS, cInfo, ErrTxt_);

            sprintf_s(cardStatus, sizeof(cardStatus), "%s", pbCmd, "");
            cardStatus[8] = cOutData[iOutLen - 2];
            cardStatus[9] = cOutData[iOutLen - 1];
            iRetCode = CardCommand(cardStatus, pbResp, respSize);
            return iRetCode;
        } else {
            sprintf_s(cInfo, sizeof(cInfo), "APDU command [%s] status exception!", pbCmd);
            fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
            sprintf_s(cInfo, sizeof(cInfo), "%04X", status);
            fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);
            return status;
        }
    }

    return _snprintf_s(pbResp, respSize, _TRUNCATE, "%s", cOutData) < 0 ? 2 : EXEC_SUCCESS;
}

uint32_t CREADER::dwAPDU(const char *pbCmd, char *pbResp, size_t respSize) {
    uint32_t dwRet = 0;
    uint8_t pbSendBuf[1024]{};
    uint8_t pbRecvBuf[1024]{};
    int32_t bSendBufLen = 0;
    int32_t bLen = 0;
    uint8_t pbTemp[1024]{};
    uint32_t dwTempLen = 0;
    uint8_t pbInit[1024]{};
    char szTemp[1024]{};
    char szTemp1[1024]{};
    char szKeyType = '0';
    int32_t iRet = 0;
    int32_t icmdlen = 0;

    if (IsAuth_) {
        HexUtil_HexToBytes(pbSendBuf, pbCmd, strlen(pbCmd));
        pbSendBuf[0] |= 0x04;
        pbSendBuf[4] += 8;
        bSendBufLen = pbSendBuf[4] + 5;
        bLen = bSendBufLen - 8;
        memcpy(pbTemp, pbSendBuf, bLen);

        iMacCBC(CardKeyMacSk_, AlgSCP_, pbTemp, bLen, pbInit, pbRecvBuf);

        memcpy(InitVec_, pbRecvBuf, 8);
        memcpy(pbSendBuf + bSendBufLen - 8, InitVec_, 8);
    } else {
        if (Safe_ == 0) {
            HexUtil_HexToBytes(pbSendBuf, pbCmd, strlen(pbCmd));
            icmdlen = pbSendBuf[4];
            bSendBufLen = pbSendBuf[4] + 5;
        }

        if ((Safe_ & 0x1) == 1) {
            HexUtil_HexToBytes(pbSendBuf, pbCmd, strlen(pbCmd));
            icmdlen = pbSendBuf[4];
            pbSendBuf[0] |= 0x04;
            pbSendBuf[4] += 8;
            bSendBufLen = pbSendBuf[4] + 5;

            bLen = bSendBufLen - 8;
            memcpy(pbTemp, InitVec_, 8);
            memcpy(pbTemp + 8, pbSendBuf, bLen);

            iMacCBC(CardKeyMacSk_, AlgSCP_, pbTemp, bLen + 8, pbInit, pbRecvBuf);

            memcpy(InitVec_, pbRecvBuf, 8);
            memcpy(pbSendBuf + bSendBufLen - 8, InitVec_, 8);
        }

        if ((Safe_ & 0x3) == 3) {
            dwTempLen = strlen(pbCmd) / 2 - 5;
            if (AlgSCP_ == 1) {
                pbSendBuf[0] = (uint8_t) dwTempLen;

                HexUtil_HexToBytes(pbSendBuf + 1, &pbCmd[10], dwTempLen * 2);

                dwTempLen++;
                if (dwTempLen % 8 != 0) {
                    memcpy(pbSendBuf + dwTempLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8 - (dwTempLen % 8));
                    dwTempLen = dwTempLen + 8 - (dwTempLen % 8);
                }
            } else {
                HexUtil_HexToBytes(pbSendBuf, &pbCmd[10], dwTempLen * 2);
                memcpy(pbSendBuf + dwTempLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8 - (dwTempLen % 8));
                dwTempLen = dwTempLen + 8 - (dwTempLen % 8);
            }
            memset(pbInit, 0, 16);
            TriDesEncryptCBC(CardKeyEncSk_, 16, pbInit, pbSendBuf, dwTempLen, pbRecvBuf);
            memcpy(pbSendBuf, pbCmd, 5);
            pbSendBuf[0] |= 0x04;
            pbSendBuf[4] = (uint8_t) dwTempLen + 8;
            memcpy(pbSendBuf + 5, pbRecvBuf, dwTempLen);
            memcpy(pbSendBuf + 5 + dwTempLen, InitVec_, 8);
            bSendBufLen = 5 + pbSendBuf[4];
        }
    }

    dwTempLen = bSendBufLen;
    uint8_t tempapdu[1024]{};
    HexUtil_BytesToHex((char *) tempapdu, pbSendBuf, dwTempLen);

    dwRet = CardCommand((char *) tempapdu, pbResp, respSize);
    return dwRet;
}

bool CREADER::bGetDGI() {
    char szTemp[1024]{}, szTemp1[1024]{};
    char l_strTemp[1024]{};
    uint8_t pbInit[1024]{};
    uint8_t pbTemp[1024]{};
    uint8_t pbSendBuf[1024]{};
    char szTemp2[1024]{};

    // 	if (strlen(Tag9F12_)<=6)
    // 		strcpy_s(Tag9F12_+4, sizeof(Tag9F12_) - 4, Tag50_+2);

    if (strlen(Tag9F53_) <= 6)
        memset(Tag9F53_, 0x0, sizeof(Tag9F53_));

    if (strlen(Tag9F54_) <= 6)
        memset(Tag9F54_, 0x0, sizeof(Tag9F54_));

    if (strlen(Tag9F58_) <= 6)
        memset(Tag9F58_, 0x0, sizeof(Tag9F58_));

    if (strlen(Tag9F59_) <= 6)
        memset(Tag9F59_, 0x0, sizeof(Tag9F59_));

    if (strlen(Tag9F5C_) <= 6)
        memset(Tag9F5C_, 0x0, sizeof(Tag9F5C_));

    if (strlen(Tag9F67_) <= 6)
        memset(Tag9F67_, 0x0, sizeof(Tag9F67_));

    if (strlen(Tag9F68_) <= 0)
        memset(Tag9F68_, 0x0, sizeof(Tag9F68_));

    if (strlen(Tag9F6B_) <= 6)
        memset(Tag9F6B_, 0x0, sizeof(Tag9F6B_));

    if (strlen(Tag9F6D_) <= 6)
        memset(Tag9F6D_, 0x0, sizeof(Tag9F6D_));

    if (strlen(Tag9F72_) <= 6)
        memset(Tag9F72_, 0x0, sizeof(Tag9F72_));

    if (strlen(Tag9F73_) <= 6)
        memset(Tag9F73_, 0x0, sizeof(Tag9F73_));

    if (strlen(Tag9F75_) <= 6)
        memset(Tag9F75_, 0x0, sizeof(Tag9F75_));

    if (strlen(Tag9F51_) <= 6)
        memset(Tag9F51_, 0x0, sizeof(Tag9F51_));

    if (strlen(Tag9F52_) <= 6)
        memset(Tag9F52_, 0x0, sizeof(Tag9F52_));

    if (strlen(Tag9F56_) <= 6)
        memset(Tag9F56_, 0x0, sizeof(Tag9F56_));

    if (strlen(Tag9F57_) <= 6)
        memset(Tag9F57_, 0x0, sizeof(Tag9F57_));

    if (strlen(Tag9F6C_) <= 6)
        memset(Tag9F6C_, 0x0, sizeof(Tag9F6C_));

    if (strlen(Tag9F76_) <= 6)
        memset(Tag9F76_, 0x0, sizeof(Tag9F76_));

    if (strlen(Tag92_) <= 6)
        memset(Tag92_, 0x0, sizeof(Tag92_));

    strcpy_s(DCTag94_, sizeof(DCTag94_), "940C080102001001030118010400");
    strcpy_s(ECTag94_, sizeof(ECTag94_), "941008010200180104002001030120070700");
    strcpy_s(QTag94_, sizeof(QTag94_), "941018010100180304002801030128070700");

    strcpy_s(DCTagS94_, sizeof(DCTagS94_), "941008010200100406011801020018050500");
    strcpy_s(ECTagS94_, sizeof(ECTagS94_), "941008010200180102001805050020040701");
    strcpy_s(QTagS94_, sizeof(QTagS94_), "940C180101001805050028040701");

    DGI(DGI9200_, sizeof(DGI9200_), "9200", "%s", Tag9F10_);

    DGI(DGI9201_, sizeof(DGI9201_), "9201", "%s", TagS9F10_);

    DGI(DGI9104_, sizeof(DGI9104_), "9104", "%s%s", Tag82_, DCTag94_);

    DGI(DGI9105_, sizeof(DGI9105_), "9105", "%s%s", Tag82_, DCTagS94_);

    DGI(DGI9203_, sizeof(DGI9203_), "9203", "%s%s", ECTag82_, ECTag94_);

    DGI(DGI9207_, sizeof(DGI9207_), "9207", "%s%s%s", QTag82_, QTag94_, QTag9F10_);

    DGI(DGI9303_, sizeof(DGI9303_), "9303", "%s%s", ECTag82_, ECTagS94_);

    DGI(DGI9307_, sizeof(DGI9307_), "9307", "%s%s%s", QTag82_, QTagS94_, QTagS9F10_);

    DGI(DGI9211_, sizeof(DGI9211_), "9211", "%s", QTagS9F10_); // FM 专用

    memset(szTemp, 0, sizeof(szTemp));
    strcpy_s(TagBF0C_, sizeof(TagBF0C_), TLV(0xBF0C, "%s%s", Tag9F4D_, TagDF4D_).c_str());
    strcpy_s(szTemp, sizeof(szTemp), TLV(0xA5, "%s%s%s%s%s", Tag50_, Tag87_, ECTag9F38_, Tag5F2D_, TagBF0C_).c_str());
    DGI(DGI9102_, sizeof(DGI9102_), "9102", "%s", szTemp);

    memset(szTemp, 0, sizeof(szTemp));
    memset(TagBF0C_, 0, sizeof(TagBF0C_));
    strcpy_s(TagBF0C_, sizeof(TagBF0C_), TLV(0xBF0C, "%s", TagDF61_).c_str());
    strcpy_s(szTemp, sizeof(szTemp), TLV(0xA5, "%s%s%s%s%s", Tag50_, Tag87_, qTag9F38_, Tag5F2D_, TagBF0C_).c_str());
    DGI(DGI9103_, sizeof(DGI9103_), "9103", "%s", szTemp);

    memset(szTemp1, 0, sizeof(szTemp1));
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0xA5, "%s%s%s", Tag88_, Tag5F2D_, Tag9F11_).c_str());
    DGI(DGIec9102_, sizeof(DGIec9102_), "9102", "%s", szTemp1);

    memset(szTemp1, 0, sizeof(szTemp1));
    memset(szTemp2, 0, sizeof(szTemp2));
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s%s", Tag4F_, Tag50_, Tag9F12_, Tag87_).c_str());
    strcpy_s(szTemp2, sizeof(szTemp2), TLV(0x70, "%s", szTemp1).c_str());
    DGI(DGIec0101_, sizeof(DGIec0101_), "0101", "%s", szTemp2);

    memset(szTemp1, 0, sizeof(szTemp1));
    memset(szTemp2, 0, sizeof(szTemp2));
    memset(szTemp, 0, sizeof(szTemp));
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s", Tag4F_, Tag50_, Tag87_).c_str());
    strcpy_s(szTemp2, sizeof(szTemp2), TLV(0xBF0C, "%s", szTemp1).c_str());
    strcpy_s(szTemp, sizeof(szTemp), TLV(0xA5, "%s", szTemp2).c_str());
    DGI(DGIq9102_, sizeof(DGIq9102_), "9102", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", Tag57_, Tag9F1F_).c_str());
    DGI(DGI0101_, sizeof(DGI0101_), "0101", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag5F20_).c_str());
    DGI(DGI0102_, sizeof(DGI0102_), "0102", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24_, Tag5F25_, Tag5A_, Tag5F34_, Tag9F07_, Tag8E_, Tag9F0D_,
                                         Tag9F0E_, Tag9F0F_, Tag5F28_, Tag9F08_, Tag9F4A_, Tag8C_, Tag8D_)
             .c_str());
    DGI(DGI0201_, sizeof(DGI0201_), "0201", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63_).c_str());
    DGI(DGI0202_, sizeof(DGI0202_), "0202", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", DCTag9F46_, Tag9F47_, Tag9F48_).c_str());
    DGI(DGI0203_, sizeof(DGI0203_), "0203", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24_, Tag5F25_, Tag5A_, Tag5F34_, Tag9F07_, Tag8E_, Tag9F0D_,
                                         Tag9F0E_, Tag9F0F_, Tag5F28_, Tag9F08_, Tag9F4A_, Tag8C_, Tag8D_)
             .c_str());
    DGI(DGI0204_, sizeof(DGI0204_), "0204", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63_).c_str());
    DGI(DGI0205_, sizeof(DGI0205_), "0205", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", DCTagS9F46_).c_str());
    DGI(DGI0206_, sizeof(DGI0206_), "0206", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", Tag5F30_, Tag9F42_, Tag9F49_).c_str());
    DGI(DGI0301_, sizeof(DGI0301_), "0301", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", Tag9F14_, Tag9F23_).c_str());
    DGI(DGI0302_, sizeof(DGI0302_), "0302", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag90_).c_str());
    DGI(DGI0303_, sizeof(DGI0303_), "0303", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", Tag9F32_, Tag92_, Tag8F_).c_str());
    DGI(DGI0304_, sizeof(DGI0304_), "0304", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", TagS8F_, TagS90_).c_str());
    DGI(DGI0305_, sizeof(DGI0305_), "0305", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24_, Tag5F25_, Tag5A_, Tag5F34_, Tag9F07_, qTag8E_,
                                         qTag9F0D_, qTag9F0E_, qTag9F0F_, Tag5F28_, Tag9F08_, Tag9F4A_, Tag8C_, Tag8D_)
             .c_str());
    DGI(DGI0401_, sizeof(DGI0401_), "0401", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63_).c_str());
    DGI(DGI0402_, sizeof(DGI0402_), "0402", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", ECTag9F46_, Tag9F47_, Tag9F48_).c_str());
    DGI(DGI0403_, sizeof(DGI0403_), "0403", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24_, Tag5F25_, Tag5A_, Tag5F34_, Tag9F07_, qTag8E_,
                                         qTag9F0D_, qTag9F0E_, qTag9F0F_, Tag5F28_, Tag9F08_, Tag9F4A_, Tag8C_, Tag8D_)
             .c_str());
    DGI(DGI0404_, sizeof(DGI0404_), "0404", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63_).c_str());
    DGI(DGI0405_, sizeof(DGI0405_), "0405", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", ECTagS9F46_).c_str());
    DGI(DGI0406_, sizeof(DGI0406_), "0406", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F74_).c_str());
    DGI(DGI0407_, sizeof(DGI0407_), "0407", "%s", szTemp);

    // X003|50|5F24,5F25,5A,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s", Tag5F24_, Tag5F25_, Tag5A_, Tag9F07_, qTag8E_, qTag9F0D_, qTag9F0E_,
                                         qTag9F0F_, Tag5F28_, Tag9F08_, Tag9F4A_)
             .c_str());
    DGI(DGI0501_, sizeof(DGI0501_), "0501", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63_).c_str());
    DGI(DGI0502_, sizeof(DGI0502_), "0502", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", QTag9F46_, Tag9F47_, Tag9F48_).c_str());
    DGI(DGI0503_, sizeof(DGI0503_), "0503", "%s", szTemp);

    // X003|50|5F24,5F25,5A,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s", Tag5F24_, Tag5F25_, Tag5A_, Tag9F07_, qTag8E_, qTag9F0D_, qTag9F0E_,
                                         qTag9F0F_, Tag5F28_, Tag9F08_, Tag9F4A_)
             .c_str());
    DGI(DGI0504_, sizeof(DGI0504_), "0504", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63_).c_str());
    DGI(DGI0505_, sizeof(DGI0505_), "0505", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", QTagS9F46_).c_str());
    DGI(DGI0506_, sizeof(DGI0506_), "0506", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", Tag9F74_, Tag9F69_).c_str());
    DGI(DGI0507_, sizeof(DGI0507_), "0507", "%s", szTemp);

    DGI(DGI0D01_, sizeof(DGI0D01_), "0D01", "%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag9F58_, Tag9F59_, Tag9F53_, Tag9F72_, Tag9F54_, Tag9F75_,
        Tag9F73_, Tag9F5C_, Tag9F77_, Tag9F78_, Tag9F79_, Tag9F5D_, Tag9F6D_, Tag9F68_, Tag9F6B_, Tag9F6C_, TagDF62_, TagDF63_);
    DGI(DGI0E01_, sizeof(DGI0E01_), "0E01", "%s%s%s%s%s%s%s%s%s%s%s%s", Tag9F4F_, Tag9F51_, Tag9F52_, Tag9F56_, Tag9F57_, Tag9F76_, Tag9F36_,
        Tag57_, Tag5F20_, Tag5F34_, TagDF4F_, Tag9F63_);

    // DGI(DGI0D01_, sizeof(DGI0D01_), "0D01",
    // "%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s",Tag9F58_,Tag9F59_,Tag9F53_,Tag9F72_,Tag9F54_,Tag9F75_,Tag9F5C_,Tag9F77_,Tag9F78_,Tag9F79_,Tag9F5D_,Tag9F6D_,Tag9F68_,Tag9F6B_,Tag9F6C_,TagDF62_,TagDF63_);
    // DGI(DGI0E01_, sizeof(DGI0E01_), "0E01",
    // "%s%s%s%s%s%s%s%s%s%s%s%s",Tag9F4F_,Tag9F51_,Tag9F52_,Tag9F56_,Tag9F57_,Tag9F36_,Tag57_,Tag5F20_,Tag5F34_,TagDF4F_,Tag9F13_,Tag9F63_);

    sprintf_s(DGIA001_, sizeof(DGIA001_), "%s%02x%s", "A001", 0x54,
              "13010000FF000014010000FF000015010000FF000016010000FF000017010000FF000018010000FF000019010000FF00001A010000"
              "FF00001B010000FF00001C010000FF00001D010000FF00001E020000800A80");

    DGI(DGI8020_, sizeof(DGI8020_), "8020", "%s%s%s%s%s%s%s%s%s%s%s%s", Tag802013_, Tag802014_, Tag802015_, Tag802016_, Tag802017_, Tag802018_,
        Tag802019_, Tag80201A_, Tag80201B_, Tag80201C_, Tag80201D_, Tag80201E_);
    DGI(DGI9020_, sizeof(DGI9020_), "9020", "%s%s%s%s%s%s%s%s%s%s%s%s", Tag902013_, Tag902014_, Tag902015_, Tag902016_, Tag902017_, Tag902018_,
        Tag902019_, Tag90201A_, Tag90201B_, Tag90201C_, Tag90201D_, Tag90201E_);

    // 	TriDesEncrypt(pbSendBuf, pbInit, 8, pbTemp);
    // 	DGI(DGI9020_, sizeof(DGI9020_), "9020", "%s%s%s%s%s%s%s%s%s%s%s%s",
    // EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_,EMV_CKV_EXApp_);

    memset(DGI8401_, 0, sizeof(DGI8401_));
    memset(pbTemp, 0, 1024);
    memcpy(pbTemp, DCTagS9F46_ + 48, 128);
    sprintf_s(DGI8401_, sizeof(DGI8401_), "%s%s", "840140", pbTemp);

    return true;
}

uint32_t CREADER::dwStroeData(const char *DGI) {
    uint32_t dwRet = 0;
    char pbSendBuf[2048]{};
    char pbRecvBuf[2048]{};
    char Temp_DGI[1024]{};
    uint32_t dwTempLen = 0;
    dwTempLen = strlen(DGI);
    if (Safe_ != 0) {
        if (ChipType_ == DTJAVA_CARD || ChipType_ == DTJAVA_SB_CARD) {
            if (dwTempLen / 2 >= 0xF7) {
                memcpy(Temp_DGI, DGI, 0xF7 * 2);
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xF7%s", P1P2_, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
                else
                    return dwRet;

                memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
                memcpy(Temp_DGI, DGI + 0xF7 * 2, dwTempLen - 0xF7 * 2);
                int32_t data_len = dwTempLen - 0xF7 * 2;
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2_, data_len / 2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
            } else {
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2_, strlen(DGI) / 2, DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
            }
        } else if (ChipType_ == FM_JAVA_CARD || ChipType_ == FM_JAVA_9318_CARD) {
            if (dwTempLen / 2 >= 0xF7) {
                memcpy(Temp_DGI, DGI, 0xF7 * 2);
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xF7%s", P1P2_, Temp_DGI);
                pbSendBuf[15] = 0x43;
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
                else
                    return dwRet;

                memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
                memset(pbSendBuf, 0x0, sizeof(pbSendBuf));

                memcpy(Temp_DGI, DGI, 4);
                memcpy(Temp_DGI + 4, "02", 2);
                memcpy(Temp_DGI + 6, DGI + 0xFF * 2, dwTempLen - 0xFF * 2);

                //		memcpy(Temp_DGI,DGI+0xF7*2,dwTempLen-0xF7*2);
                int32_t data_len = 10;

                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2_, data_len / 2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
            } else {
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2_, strlen(DGI) / 2, DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
            }
        } else // if (ChipType_ == HBJAVA_CARD)
        {
            if (dwTempLen / 2 >= 0xF0) {
                memcpy(Temp_DGI, DGI, 0xF0 * 2);
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xF0%s", P1P2_, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
                else
                    return dwRet;

                memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
                memcpy(Temp_DGI, DGI + 0xF0 * 2, dwTempLen - 0xF0 * 2);
                int32_t data_len = dwTempLen - 0xF0 * 2;
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2_, data_len / 2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
            } else {
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2_, strlen(DGI) / 2, DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2_++;
            }
        }
    } else {
        if (dwTempLen / 2 >= 0xFF) {
            memcpy(Temp_DGI, DGI, 0xFF * 2);
            sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xFF%s", P1P2_, Temp_DGI);
            if (ChipType_ == FM_JAVA_CARD || ChipType_ == FM_JAVA_9318_CARD)
                pbSendBuf[15] = 0x43;

            dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
            if (dwRet == 0x0)
                P1P2_++;
            else
                return dwRet;

            memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
            memset(pbSendBuf, 0x0, sizeof(pbSendBuf));
            if (ChipType_ == FM_JAVA_CARD || ChipType_ == FM_JAVA_9318_CARD) {
                memcpy(Temp_DGI, DGI, 4);
                memcpy(Temp_DGI + 4, "02", 2);
                memcpy(Temp_DGI + 6, DGI + 0xFF * 2, dwTempLen - 0xFF * 2);
            } else
                memcpy(Temp_DGI, DGI + 0xFF * 2, dwTempLen - 0xFF * 2);
            int32_t data_len = 0;
            if (ChipType_ == FM_JAVA_CARD || ChipType_ == FM_JAVA_9318_CARD)
                data_len = 10;
            else
                data_len = dwTempLen - 0xFF * 2;
            sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2_, data_len / 2, Temp_DGI);
            dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
            if (dwRet == 0x0)
                P1P2_++;
        } else {
            sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2_, strlen(DGI) / 2, DGI);
            dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
            if (dwRet == 0x0)
                P1P2_++;
        }
    }
    return dwRet;
}

uint32_t CREADER::dwLastStroeData(const char *DGI) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E280%02x%02llx%s", P1P2_, strlen(DGI) / 2, DGI);

    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2_ = 0;

    return dwRet;
}

bool CREADER::bGetTag(uint8_t *pbDataBuf, uint32_t dwDataLen) {
    uint32_t dwDataBufLen = dwDataLen;
    uint16_t dwLen = 0;
    int32_t a = 0;
    bool bRet;

    do {
        dwLen = pbDataBuf[3] * 256 + pbDataBuf[4] + 5;
        if (pbDataBuf[0] == 0x1) {
            if (memcmp(pbDataBuf + 1, "\xEF\x10", 2) == 0) {
                a = 1;
            }
            if (!bApp01(pbDataBuf, dwLen - 5))
                return false;
        } else if (pbDataBuf[0] == 0x2) {
            if (!bApp02(pbDataBuf, dwLen - 5))
                return false;
        } else if (pbDataBuf[0] == 0x3) {
            bRet = bApp03(pbDataBuf, dwLen - 5);
            if (!bRet)
                return false;
        } else
            break;
        pbDataBuf += dwLen;
    } while (dwDataBufLen > 4 && (dwDataBufLen & 0x80000000) != 0x80000000);

    return true;
}

bool CREADER::bApp01(uint8_t *pbData, uint16_t wLen) {
    uint32_t dwRet = 0;
    char szTag[10]{};
    char pbDataBuf[2048]{}, pbReDataBuf[2048]{};
    uint8_t pbTemp[1024]{}, pbTemp1[1024]{};
    uint8_t pbInitZero[10]{};
    char szWrite[200]{};

    HexUtil_BytesToHex(szTag, pbData + 1, 2);
    ErrLog(szTag, nullptr, 1);

    // B64 decode
    if ((memcmp(szTag, "0090", 4) == 0) || (memcmp(szTag, "0092", 4) == 0) || (memcmp(szTag, "0093", 4) == 0) ||
        (memcmp(szTag, "0057", 4) == 0) || (memcmp(szTag, "9F1F", 4) == 0) || (memcmp(szTag, "9F46", 4) == 0) ||
        (memcmp(szTag, "9F48", 4) == 0) || (memcmp(szTag, "EF02", 4) == 0) || (memcmp(szTag, "EF11", 4) == 0) ||
        (memcmp(szTag, "EF12", 4) == 0) || (memcmp(szTag, "EF13", 4) == 0) || (memcmp(szTag, "EF14", 4) == 0) ||
        (memcmp(szTag, "EF15", 4) == 0) || (memcmp(szTag, "EF16", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        // 解码后解密
        memcpy(pbTemp, pbDataBuf, wLen);
        if ((memcmp(szTag, "EF", 2) == 0) || (memcmp(szTag, "9F1F", 4) == 0) || (memcmp(szTag, "0057", 4) == 0)) {
            if (ConnectType_ == 0) {
                if (wLen > 0) // EF02为空
                {
                    if (memcmp(szTag, "EF02", 4) == 0)
                        TriDesDecrypt(TranKey_, pbTemp, wLen - 4, pbTemp1);
                        // 					else if (memcmp(szTag, "0057", 4) == 0)
                        // 						TriDesDecrypt(pbKey, pbTemp, 80, pbTemp1);
                    else
                        TriDesDecrypt(TranKey_, pbTemp, wLen, pbTemp1);
                    DataLenIn_ = wLen;
                }
            } else {
                if (memcmp(szTag, "EF11", 4) == 0) {
                    return true;
                }

                if ((memcmp(szTag, "EF02", 4) == 0) && (wLen > 0))
                    DataLenIn_ = wLen - 4;
                else
                    DataLenIn_ = wLen;
                if (wLen > 8) {
                    char data1[2048]{};
                    char data2[2048]{};
                    int32_t m_nDataLenOut;

                    HexUtil_BytesToHex(data1, (uint8_t *) pbTemp, wLen);
                    strcpy_s(data2, sizeof(data2), data1);
                    _strupr_s(data2, sizeof(data2));
                    memset(data1, 0, sizeof(data1));

                    memset(pbTemp1, 0, sizeof(pbTemp1));

                    if (!Hsm_) {
                        sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d HSM interface is not initialized", __FUNCTION__, __LINE__);
                        return false;
                    }
                    int32_t dwRet = Hsm_->iDecrypt_zek_Manu(data2, wLen * 2, (char *) data1, &m_nDataLenOut);
                    if (dwRet != 0) {
                        return false;
                    }
                    HexUtil_HexToBytes((uint8_t *) pbTemp1, data1, m_nDataLenOut * 2);
                }
            }
        }
        if ((memcmp(szTag, "EF02", 4) == 0) && (wLen > 0)) {
            DataLenIn_ = pbTemp1[11];
            nDataLenOut = 12;
            if ((DataLenIn_ % 8) != 0) {
                DataLenIn_--;
                nDataLenOut++;
            }
            HexUtil_BytesToHex(ICC_RSA_N_, pbTemp1 + nDataLenOut, DataLenIn_);
            nDataLenOut += (DataLenIn_ + 6);
            DataLenIn_ = pbTemp1[nDataLenOut - 1];
            if ((DataLenIn_ % 8) != 0) {
                DataLenIn_--;
                nDataLenOut++;
            }
            HexUtil_BytesToHex(ICC_RSA_D_, pbTemp1 + nDataLenOut, DataLenIn_);
            ErrLog(const_cast<char *>("ICC_RSA_N_"), nullptr, 0);
            ErrLog(ICC_RSA_N_, nullptr, 0);
        } else if (memcmp(szTag, "EF12", 4) == 0) {
            HexUtil_BytesToHex(ICC_RSA_P_, pbTemp1, wLen);
            ErrLog(ICC_RSA_P_, nullptr, 0);
        } else if (memcmp(szTag, "EF13", 4) == 0) {
            HexUtil_BytesToHex(ICC_RSA_Q_, pbTemp1, wLen);
            ErrLog(ICC_RSA_Q_, nullptr, 0);
        } else if (memcmp(szTag, "EF14", 4) == 0) {
            HexUtil_BytesToHex(ICC_RSA_dp_, pbTemp1, wLen);
            ErrLog(ICC_RSA_dp_, nullptr, 0);
        } else if (memcmp(szTag, "EF15", 4) == 0) {
            HexUtil_BytesToHex(ICC_RSA_dq_, pbTemp1, wLen);
            ErrLog(ICC_RSA_dq_, nullptr, 0);
        } else if (memcmp(szTag, "EF16", 4) == 0) {
            HexUtil_BytesToHex(ICC_RSA_Qinv_, pbTemp1, wLen);
            ErrLog(ICC_RSA_Qinv_, nullptr, 0);
        } else if (memcmp(szTag, "0057", 4) == 0) {
            char szTemp1[600]{};
            int32_t i = 0, nLen = 0;
            for (i = 0; i < wLen; i++) {
                if (pbTemp1[i] == 0x46) {
                    nLen = i + 1;
                    break;
                }
            }
            memcpy(szTemp1, pbTemp1, nLen);
            sprintf_s(Tag57_, sizeof(Tag57_), "%s%02x%s", "57", nLen / 2, szTemp1);
            ErrLog(Tag57_, nullptr, 0);
        } else if (memcmp(szTag, "9F1F", 4) == 0) {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[2], pbTemp1, wLen);
            strcat_s(Tag9F1F_, sizeof(Tag9F1F_), pbDataBuf);
        } else {
            if (wLen >= 0x80) {
                strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
                sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
                HexUtil_BytesToHex(&pbDataBuf[4], pbTemp, wLen);
            } else {
                sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
                HexUtil_BytesToHex(&pbDataBuf[2], pbTemp, wLen);
            }
            if (memcmp(szTag, "0090", 4) == 0) {
                strcpy_s(Tag90_, sizeof(Tag90_), "90");
                strcat_s(Tag90_, sizeof(Tag90_), pbDataBuf);
            } else if (memcmp(szTag, "0092", 4) == 0) {
                strcpy_s(Tag92_, sizeof(Tag92_), "92");
                strcat_s(Tag92_, sizeof(Tag92_), pbDataBuf);
            } else if (memcmp(szTag, "9F46", 4) == 0) {
                strcpy_s(DCTag9F46_, sizeof(DCTag9F46_), "9F46");
                strcat_s(DCTag9F46_, sizeof(DCTag9F46_), pbDataBuf);
            } else if (memcmp(szTag, "9F48", 4) == 0) {
                strcpy_s(Tag9F48_, sizeof(Tag9F48_), "9F48");
                strcat_s(Tag9F48_, sizeof(Tag9F48_), pbDataBuf);
            }
        }
    }
    // decipher
    else if ((memcmp(szTag, "EF04", 4) == 0) || (memcmp(szTag, "EF06", 4) == 0) || (memcmp(szTag, "EF08", 4) == 0) ||
             (memcmp(szTag, "EF10", 4) == 0)) {
        memcpy(pbTemp, pbData + 5, 16);
        if (ConnectType_ == 0) {
            TriDesDecrypt(TranKey_, pbTemp, 16, pbTemp1);
        } else {
            char data1[1024]{};
            char data2[1024]{};
            int32_t m_nDataLenOut;

            HexUtil_BytesToHex(data1, (uint8_t *) pbTemp, wLen);
            strcpy_s(data2, sizeof(data2), data1);
            _strupr_s(data2, sizeof(data2));
            memset(data1, 0, sizeof(data1));

            memset(pbTemp1, 0, sizeof(pbTemp1));

            if (!Hsm_) {
                sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d HSM interface is not initialized", __FUNCTION__, __LINE__);
                return false;
            }
            int32_t dwRet = Hsm_->iDecrypt_zek_Manu(data2, wLen * 2, (char *) data1, &m_nDataLenOut);
            if (dwRet != 0) {
                return false;
            }

            HexUtil_HexToBytes(pbTemp1, data1, m_nDataLenOut * 2);
        }

        if (memcmp(szTag, "EF04", 4) == 0) {
            HexUtil_BytesToHex(EMV_UDK_, pbTemp1, 16);
            ErrLog(EMV_UDK_, nullptr, 0);
        } else if (memcmp(szTag, "EF06", 4) == 0) {
            HexUtil_BytesToHex(EMV_UDK_enc_, pbTemp1, 16);
            ErrLog(EMV_UDK_enc_, nullptr, 0);
        } else if (memcmp(szTag, "EF08", 4) == 0) {
            HexUtil_BytesToHex(EMV_UDK_mac_, pbTemp1, 16);
            ErrLog(EMV_UDK_mac_, nullptr, 0);
        } else if (memcmp(szTag, "EF10", 4) == 0) {
            HexUtil_BytesToHex(CARD_KEY_, pbTemp1, 16);
            ErrLog(CARD_KEY_, nullptr, 0);
        }
    } else {
        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
            HexUtil_BytesToHex(pbDataBuf + 4, pbData + 5, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
            HexUtil_BytesToHex(pbDataBuf + 2, pbData + 5, wLen);
        }

        if (memcmp(szTag, "0002", 4) == 0)
            strcpy_s(EMV_PIN_TryLimit_, sizeof(EMV_PIN_TryLimit_), pbDataBuf);
        else if (memcmp(szTag, "5F20", 4) == 0) {
            strcpy_s(Tag5F20_, sizeof(Tag5F20_), "5F20");
            strcat_s(Tag5F20_, sizeof(Tag5F20_), pbDataBuf);
        } else if (memcmp(szTag, "EF24", 4) == 0) {
            memcpy(EF19_, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF26", 4) == 0) {
            memcpy(EF20_, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF28", 4) == 0) {
            memcpy(EF21_, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "0090", 4) == 0) {
            strcpy_s(Tag90_, sizeof(Tag90_), "90");
            strcat_s(Tag90_, sizeof(Tag90_), pbDataBuf);
        } else if (memcmp(szTag, "9F32", 4) == 0) {
            strcpy_s(Tag9F32_, sizeof(Tag9F32_), "9F32");
            strcat_s(Tag9F32_, sizeof(Tag9F32_), pbDataBuf);
        } else if (memcmp(szTag, "0092", 4) == 0) {
            strcpy_s(Tag92_, sizeof(Tag92_), "92");
            strcat_s(Tag92_, sizeof(Tag92_), pbDataBuf);
        } else if (memcmp(szTag, "008F", 4) == 0) {
            strcpy_s(Tag8F_, sizeof(Tag8F_), "8F");
            strcat_s(Tag8F_, sizeof(Tag8F_), pbDataBuf);
        } else if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(DCTag9F46_, sizeof(DCTag9F46_), "9F46");
            strcat_s(DCTag9F46_, sizeof(DCTag9F46_), pbDataBuf);
        } else if (memcmp(szTag, "9F47", 4) == 0) {
            strcpy_s(Tag9F47_, sizeof(Tag9F47_), "9F47");
            strcat_s(Tag9F47_, sizeof(Tag9F47_), pbDataBuf);
        }
        // 		else if (memcmp(szTag, "9F48", 4) == 0)
        // 		{
        // 			strcpy_s(Tag9F48_, sizeof(Tag9F48_),"9F48");
        // 			strcat_s(Tag9F48_, sizeof(Tag9F48_), pbDataBuf);
        // 		}
        else if (memcmp(szTag, "9F49", 4) == 0) {
            strcpy_s(Tag9F49_, sizeof(Tag9F49_), "9F49");
            strcat_s(Tag9F49_, sizeof(Tag9F49_), pbDataBuf);
        } else if (memcmp(szTag, "005A", 4) == 0) {
            strcpy_s(Tag5A_, sizeof(Tag5A_), "5A");
            strcat_s(Tag5A_, sizeof(Tag5A_), pbDataBuf);
        } else if (memcmp(szTag, "5F34", 4) == 0) {
            strcpy_s(Tag5F34_, sizeof(Tag5F34_), "5F34");
            strcat_s(Tag5F34_, sizeof(Tag5F34_), pbDataBuf);
        } else if (memcmp(szTag, "9F08", 4) == 0) {
            strcpy_s(Tag9F08_, sizeof(Tag9F08_), "9F08");
            strcat_s(Tag9F08_, sizeof(Tag9F08_), pbDataBuf);
        } else if (memcmp(szTag, "008C", 4) == 0) {
            strcpy_s(Tag8C_, sizeof(Tag8C_), "8C");
            strcat_s(Tag8C_, sizeof(Tag8C_), pbDataBuf);
        } else if (memcmp(szTag, "008D", 4) == 0) {
            strcpy_s(Tag8D_, sizeof(Tag8D_), "8D");
            strcat_s(Tag8D_, sizeof(Tag8D_), pbDataBuf);
        } else if (memcmp(szTag, "5F30", 4) == 0) {
            strcpy_s(Tag5F30_, sizeof(Tag5F30_), "5F30");
            strcat_s(Tag5F30_, sizeof(Tag5F30_), pbDataBuf);
        } else if (memcmp(szTag, "9F42", 4) == 0) {
            strcpy_s(Tag9F42_, sizeof(Tag9F42_), "9F42");
            strcat_s(Tag9F42_, sizeof(Tag9F42_), pbDataBuf);
        } else if (memcmp(szTag, "9F4A", 4) == 0) {
            strcpy_s(Tag9F4A_, sizeof(Tag9F4A_), "9F4A");
            strcat_s(Tag9F4A_, sizeof(Tag9F4A_), pbDataBuf);
        } else if (memcmp(szTag, "5F25", 4) == 0) {
            strcpy_s(Tag5F25_, sizeof(Tag5F25_), "5F25");
            strcat_s(Tag5F25_, sizeof(Tag5F25_), pbDataBuf);
        } else if (memcmp(szTag, "008E", 4) == 0) {
            strcpy_s(Tag8E_, sizeof(Tag8E_), "8E");
            strcat_s(Tag8E_, sizeof(Tag8E_), pbDataBuf);
        } else if (memcmp(szTag, "9F4F", 4) == 0) {
            strcpy_s(Tag9F4F_, sizeof(Tag9F4F_), "9F4F");
            strcat_s(Tag9F4F_, sizeof(Tag9F4F_), pbDataBuf);
        } else if (memcmp(szTag, "9F51", 4) == 0) {
            strcpy_s(Tag9F51_, sizeof(Tag9F51_), "9F51");
            strcat_s(Tag9F51_, sizeof(Tag9F51_), pbDataBuf);
        } else if (memcmp(szTag, "9F52", 4) == 0) {
            strcpy_s(Tag9F52_, sizeof(Tag9F52_), "9F52");
            strcat_s(Tag9F52_, sizeof(Tag9F52_), pbDataBuf);
        } else if (memcmp(szTag, "9F53", 4) == 0) {
            strcpy_s(Tag9F53_, sizeof(Tag9F53_), "9F53");
            strcat_s(Tag9F53_, sizeof(Tag9F53_), pbDataBuf);
        } else if (memcmp(szTag, "9F54", 4) == 0) {
            strcpy_s(Tag9F54_, sizeof(Tag9F54_), "9F54");
            strcat_s(Tag9F54_, sizeof(Tag9F54_), pbDataBuf);
        } else if (memcmp(szTag, "9F56", 4) == 0) {
            strcpy_s(Tag9F56_, sizeof(Tag9F56_), "9F56");
            strcat_s(Tag9F56_, sizeof(Tag9F56_), pbDataBuf);
        } else if (memcmp(szTag, "9F57", 4) == 0) {
            strcpy_s(Tag9F57_, sizeof(Tag9F57_), "9F57");
            strcat_s(Tag9F57_, sizeof(Tag9F57_), pbDataBuf);
        } else if (memcmp(szTag, "9F58", 4) == 0) {
            strcpy_s(Tag9F58_, sizeof(Tag9F58_), "9F58");
            strcat_s(Tag9F58_, sizeof(Tag9F58_), pbDataBuf);
        } else if (memcmp(szTag, "9F59", 4) == 0) {
            strcpy_s(Tag9F59_, sizeof(Tag9F59_), "9F59");
            strcat_s(Tag9F59_, sizeof(Tag9F59_), pbDataBuf);
        } else if (memcmp(szTag, "9F72", 4) == 0) {
            strcpy_s(Tag9F72_, sizeof(Tag9F72_), "9F72");
            strcat_s(Tag9F72_, sizeof(Tag9F72_), pbDataBuf);
        } else if (memcmp(szTag, "0087", 4) == 0) {
            strcpy_s(Tag87_, sizeof(Tag87_), "87");
            strcat_s(Tag87_, sizeof(Tag87_), pbDataBuf);
        } else if (memcmp(szTag, "9F5C", 4) == 0) {
            strcpy_s(Tag9F5C_, sizeof(Tag9F5C_), "9F5C");
            strcat_s(Tag9F5C_, sizeof(Tag9F5C_), pbDataBuf);
        } else if (memcmp(szTag, "9F63", 4) == 0) {
            strcpy_s(Tag9F63_, sizeof(Tag9F63_), "9F63");
            strcat_s(Tag9F63_, sizeof(Tag9F63_), pbDataBuf);
        } else if (memcmp(szTag, "5F2D", 4) == 0) {
            strcpy_s(Tag5F2D_, sizeof(Tag5F2D_), "5F2D");
            strcat_s(Tag5F2D_, sizeof(Tag5F2D_), pbDataBuf);
        } else if (memcmp(szTag, "9F4D", 4) == 0) {
            strcpy_s(Tag9F4D_, sizeof(Tag9F4D_), "9F4D");
            strcat_s(Tag9F4D_, sizeof(Tag9F4D_), pbDataBuf);
        } else if (memcmp(szTag, "0094", 4) == 0) {
            strcpy_s(DCTag94_, sizeof(DCTag94_), "94");
            strcat_s(DCTag94_, sizeof(DCTag94_), pbDataBuf);
        } else if (memcmp(szTag, "0082", 4) == 0) {
            strcpy_s(Tag82_, sizeof(Tag82_), "82");
            strcat_s(Tag82_, sizeof(Tag82_), pbDataBuf);
        } else if (memcmp(szTag, "9F10", 4) == 0) {
            strcpy_s(Tag9F10_, sizeof(Tag9F10_), "9F10");
            strcat_s(Tag9F10_, sizeof(Tag9F10_), pbDataBuf);
        } else if (memcmp(szTag, "0050", 4) == 0) {
            strcpy_s(Tag50_, sizeof(Tag50_), "50");
            strcat_s(Tag50_, sizeof(Tag50_), pbDataBuf);
        } else if (memcmp(szTag, "5F24", 4) == 0) {
            strcpy_s(Tag5F24_, sizeof(Tag5F24_), "5F24");
            strcat_s(Tag5F24_, sizeof(Tag5F24_), pbDataBuf);
        } else if (memcmp(szTag, "0088", 4) == 0) {
            strcpy_s(Tag88_, sizeof(Tag88_), "88");
            strcat_s(Tag88_, sizeof(Tag88_), pbDataBuf);
        } else if (memcmp(szTag, "004F", 4) == 0) {
            strcpy_s(Tag4F_, sizeof(Tag4F_), "4F");
            strcat_s(Tag4F_, sizeof(Tag4F_), pbDataBuf);
        } else if (memcmp(szTag, "9F07", 4) == 0) {
            strcpy_s(Tag9F07_, sizeof(Tag9F07_), "9F07");
            strcat_s(Tag9F07_, sizeof(Tag9F07_), pbDataBuf);
        } else if (memcmp(szTag, "9F0D", 4) == 0) {
            strcpy_s(Tag9F0D_, sizeof(Tag9F0D_), "9F0D");
            strcat_s(Tag9F0D_, sizeof(Tag9F0D_), pbDataBuf);
        } else if (memcmp(szTag, "9F0E", 4) == 0) {
            strcpy_s(Tag9F0E_, sizeof(Tag9F0E_), "9F0E");
            strcat_s(Tag9F0E_, sizeof(Tag9F0E_), pbDataBuf);
        } else if (memcmp(szTag, "9F0F", 4) == 0) {
            strcpy_s(Tag9F0F_, sizeof(Tag9F0F_), "9F0F");
            strcat_s(Tag9F0F_, sizeof(Tag9F0F_), pbDataBuf);
        } else if (memcmp(szTag, "5F28", 4) == 0) {
            strcpy_s(Tag5F28_, sizeof(Tag5F28_), "5F28");
            strcat_s(Tag5F28_, sizeof(Tag5F28_), pbDataBuf);
        } else if (memcmp(szTag, "9F14", 4) == 0) {
            strcpy_s(Tag9F14_, sizeof(Tag9F14_), "9F14");
            strcat_s(Tag9F14_, sizeof(Tag9F14_), pbDataBuf);
        } else if (memcmp(szTag, "9F23", 4) == 0) {
            strcpy_s(Tag9F23_, sizeof(Tag9F23_), "9F23");
            strcat_s(Tag9F23_, sizeof(Tag9F23_), pbDataBuf);
        } else if (memcmp(szTag, "9F75", 4) == 0) {
            strcpy_s(Tag9F75_, sizeof(Tag9F75_), "9F75");
            strcat_s(Tag9F75_, sizeof(Tag9F75_), pbDataBuf);
        } else if (memcmp(szTag, "9F13", 4) == 0) {
            strcpy_s(Tag9F13_, sizeof(Tag9F13_), "9F13");
            strcat_s(Tag9F13_, sizeof(Tag9F13_), pbDataBuf);
        } else if (memcmp(szTag, "9F36", 4) == 0) {
            strcpy_s(Tag9F36_, sizeof(Tag9F36_), "9F36");
            strcat_s(Tag9F36_, sizeof(Tag9F36_), pbDataBuf);
        }
    }
    if (memcmp(szTag, "EF", 2) != 0 && memcmp(szTag, "0057", 4) != 0)
        ErrLog(pbDataBuf, nullptr, 0);

    return true;
}

bool CREADER::bApp02(uint8_t *pbData, uint16_t wLen) {
    char szTag[6]{};
    char pbDataBuf[2048]{};
    uint8_t pbTemp[1024]{}, pbTemp1[1024]{};
    uint8_t pbKey[20]{};
    uint8_t pbInitZero[10]{};
    uint32_t dwRet = 0;
    char szTemp[2048]{};

    ErrLog("bApp02", nullptr, 2);
    HexUtil_BytesToHex(szTag, pbData + 1, 2);
    ErrLog(szTag, nullptr, 2);

    // B64 decode
    if ((memcmp(szTag, "9F46", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[4], pbTemp, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[2], pbTemp, wLen);
        }

        if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(ECTag9F46_, sizeof(ECTag9F46_), "9F46");
            strcat_s(ECTag9F46_, sizeof(ECTag9F46_), pbDataBuf);
        }
    } else if ((memcmp(szTag, "9F74", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);
        memset((uint8_t *) szTemp, 0, sizeof(szTemp));
        HexUtil_BytesToHex(szTemp, pbTemp, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen * 2);
            HexUtil_BytesToHex(&pbDataBuf[4], (uint8_t *) szTemp, wLen * 2);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen * 2);
            HexUtil_BytesToHex(&pbDataBuf[2], (uint8_t *) szTemp, wLen * 2);
        }

        if (memcmp(szTag, "9F74", 4) == 0) {
            strcpy_s(Tag9F74_, sizeof(Tag9F74_), "9F74");
            strcat_s(Tag9F74_, sizeof(Tag9F74_), pbDataBuf);
        }
    } else {
        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
            HexUtil_BytesToHex(pbDataBuf + 4, pbData + 5, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
            HexUtil_BytesToHex(pbDataBuf + 2, pbData + 5, wLen);
        }
        if (memcmp(szTag, "9F38", 4) == 0) {
            strcpy_s(ECTag9F38_, sizeof(ECTag9F38_), "9F38");
            strcat_s(ECTag9F38_, sizeof(ECTag9F38_), pbDataBuf);
        }
        // 		if (memcmp(szTag, "9F38", 4) == 0)
        // 		{
        // 			strcpy_s(qTag9F38_, sizeof(qTag9F38_),"9F38");
        // 			strcat_s(qTag9F38_, sizeof(qTag9F38_), pbDataBuf);
        // 		}
        else if (memcmp(szTag, "008E", 4) == 0) {
            strcpy_s(qTag8E_, sizeof(qTag8E_), "8E");
            strcat_s(qTag8E_, sizeof(qTag8E_), pbDataBuf);
        } else if (memcmp(szTag, "9F0E", 4) == 0) {
            strcpy_s(qTag9F0E_, sizeof(qTag9F0E_), "9F0E");
            strcat_s(qTag9F0E_, sizeof(qTag9F0E_), pbDataBuf);
        } else if (memcmp(szTag, "9F0F", 4) == 0) {
            strcpy_s(qTag9F0F_, sizeof(qTag9F0F_), "9F0F");
            strcat_s(qTag9F0F_, sizeof(qTag9F0F_), pbDataBuf);
        } else if (memcmp(szTag, "9F0D", 4) == 0) {
            strcpy_s(qTag9F0D_, sizeof(qTag9F0D_), "9F0D");
            strcat_s(qTag9F0D_, sizeof(qTag9F0D_), pbDataBuf);
        } else if (memcmp(szTag, "9F79", 4) == 0) {
            strcpy_s(Tag9F79_, sizeof(Tag9F79_), "9F79");
            strcat_s(Tag9F79_, sizeof(Tag9F79_), pbDataBuf);
        } else if (memcmp(szTag, "9F77", 4) == 0) {
            strcpy_s(Tag9F77_, sizeof(Tag9F77_), "9F77");
            strcat_s(Tag9F77_, sizeof(Tag9F77_), pbDataBuf);
        } else if (memcmp(szTag, "9F78", 4) == 0) {
            strcpy_s(Tag9F78_, sizeof(Tag9F78_), "9F78");
            strcat_s(Tag9F78_, sizeof(Tag9F78_), pbDataBuf);
        } else if (memcmp(szTag, "9F6D", 4) == 0) {
            strcpy_s(Tag9F6D_, sizeof(Tag9F6D_), "9F6D");
            strcat_s(Tag9F6D_, sizeof(Tag9F6D_), pbDataBuf);
        } else if (memcmp(szTag, "0082", 4) == 0) {
            strcpy_s(ECTag82_, sizeof(ECTag82_), "82");
            strcat_s(ECTag82_, sizeof(ECTag82_), pbDataBuf);
        } else if (memcmp(szTag, "DF4F", 4) == 0) {
            strcpy_s(TagDF4F_, sizeof(TagDF4F_), "DF4F");
            strcat_s(TagDF4F_, sizeof(TagDF4F_), pbDataBuf);
        } else if (memcmp(szTag, "DF4D", 4) == 0) {
            strcpy_s(TagDF4D_, sizeof(TagDF4D_), "DF4D");
            strcat_s(TagDF4D_, sizeof(TagDF4D_), pbDataBuf);
        }
    }
    if (memcmp(szTag, "EF", 2) != 0)
        ErrLog(pbDataBuf, nullptr, 2);
    return true;
}

bool CREADER::bApp03(uint8_t *pbData, uint16_t wLen) {
    char szTag[6]{};
    char pbDataBuf[1024]{};
    uint8_t pbTemp[2048]{};
    uint8_t pbTemp1[2048]{};
    uint8_t pbKey[512]{};
    ErrLog("bApp03", nullptr, 2);
    HexUtil_BytesToHex(szTag, pbData + 1, 2);

    ErrLog(szTag, nullptr, 3);

    if (wLen >= 0x80) {
        strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
        sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
        HexUtil_BytesToHex(pbDataBuf + 4, pbData + 5, wLen);
    } else {
        sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
        HexUtil_BytesToHex(pbDataBuf + 2, pbData + 5, wLen);
    }

    if (memcmp(szTag, "9F38", 4) == 0) {
        strcpy_s(qTag9F38_, sizeof(qTag9F38_), "9F38");
        strcat_s(qTag9F38_, sizeof(qTag9F38_), pbDataBuf);
    } else if (memcmp(szTag, "9F68", 4) == 0) {
        strcpy_s(Tag9F68_, sizeof(Tag9F68_), "9F68");
        strcat_s(Tag9F68_, sizeof(Tag9F68_), pbDataBuf);
    } else if (memcmp(szTag, "9F6C", 4) == 0) {
        strcpy_s(Tag9F6C_, sizeof(Tag9F6C_), "9F6C");
        strcat_s(Tag9F6C_, sizeof(Tag9F6C_), pbDataBuf);
    } else if (memcmp(szTag, "9F10", 4) == 0) {
        strcpy_s(QTag9F10_, sizeof(QTag9F10_), "9F10");
        strcat_s(QTag9F10_, sizeof(QTag9F10_), pbDataBuf);
    } else if (memcmp(szTag, "9F6B", 4) == 0) {
        strcpy_s(Tag9F6B_, sizeof(Tag9F6B_), "9F6B");
        strcat_s(Tag9F6B_, sizeof(Tag9F6B_), pbDataBuf);
    } else if (memcmp(szTag, "9F5D", 4) == 0) {
        strcpy_s(Tag9F5D_, sizeof(Tag9F5D_), "9F5D");
        strcat_s(Tag9F5D_, sizeof(Tag9F5D_), pbDataBuf);
    } else if (memcmp(szTag, "9F63", 4) == 0) {
        strcpy_s(Tag9F63_, sizeof(Tag9F63_), "9F63");
        strcat_s(Tag9F63_, sizeof(Tag9F63_), pbDataBuf);
    } else if (memcmp(szTag, "9F46", 4) == 0) {
        strcpy_s(QTag9F46_, sizeof(QTag9F46_), "9F46");
        strcat_s(QTag9F46_, sizeof(QTag9F46_), pbDataBuf);
    } else if (memcmp(szTag, "9F69", 4) == 0) {
        strcpy_s(Tag9F69_, sizeof(Tag9F69_), "9F69");
        strcat_s(Tag9F69_, sizeof(Tag9F69_), pbDataBuf);
    } else if (memcmp(szTag, "9F47", 4) == 0) {
        strcpy_s(Tag9F47_, sizeof(Tag9F47_), "9F47");
        strcat_s(Tag9F47_, sizeof(Tag9F47_), pbDataBuf);
    } else if (memcmp(szTag, "9F48", 4) == 0) {
        strcpy_s(Tag9F48_, sizeof(Tag9F48_), "9F48");
        strcat_s(Tag9F48_, sizeof(Tag9F48_), pbDataBuf);
    } else if (memcmp(szTag, "0082", 4) == 0) {
        strcpy_s(QTag82_, sizeof(QTag82_), "82");
        strcat_s(QTag82_, sizeof(QTag82_), pbDataBuf);
    }
    if (memcmp(szTag, "EF", 2) != 0)
        ErrLog(pbDataBuf, nullptr, 3);
    return true;
}

bool CREADER::bApp04(uint8_t *pbData, uint16_t wLen) {
    uint32_t dwRet = 0;
    char szTag[10]{};
    char pbDataBuf[2048]{}, pbReDataBuf[2048]{};
    uint8_t pbTemp[1024]{}, pbTemp1[1024]{};
    uint8_t pbInitZero[10]{};
    char szWrite[200]{};

    HexUtil_BytesToHex(szTag, pbData + 1, 2);
    ErrLog(szTag, nullptr, 1);

    // B64 decode
    if ((memcmp(szTag, "0090", 4) == 0) || (memcmp(szTag, "9F46", 4) == 0))
    //	(memcmp(szTag, "EF02", 4) == 0)
    {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[4], pbTemp, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[2], pbTemp, wLen);
        }

        if (memcmp(szTag, "0090", 4) == 0) {
            strcpy_s(TagS90_, sizeof(TagS90_), "90");
            strcat_s(TagS90_, sizeof(TagS90_), pbDataBuf);
        } else if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(DCTagS9F46_, sizeof(DCTagS9F46_), "9F46");
            strcat_s(DCTagS9F46_, sizeof(DCTagS9F46_), pbDataBuf);
        }
    }
    // decipher
    else if ((memcmp(szTag, "EF04", 4) == 0) || (memcmp(szTag, "EF06", 4) == 0) || (memcmp(szTag, "EF08", 4) == 0) ||
             (memcmp(szTag, "EF02", 4) == 0)) {
        if (memcmp(szTag, "EF02", 4) == 0)
            memcpy(pbTemp, pbData + 5, 32);
        else
            memcpy(pbTemp, pbData + 5, 16);

        if (ConnectType_ == 0) {
            if (memcmp(szTag, "EF02", 4) == 0) {
                SM4_MKBlockCrypt(pbTemp1, 1, pbTemp, TranGMKey_); // 国密算法
                SM4_MKBlockCrypt(pbTemp1 + 16, 1, pbTemp + 16, TranGMKey_);
            } else {
                SM4_MKBlockCrypt(pbTemp1, 1, pbTemp, TranGMKey_);
            }
        } else {
            nDataLenOut = 0;
            HexUtil_BytesToHex(pbDataBuf, pbTemp, wLen);
            if (!Hsm_) {
                sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d HSM interface is not initialized", __FUNCTION__, __LINE__);
                return false;
            }
            dwRet = Hsm_->iGMDecrypt_zek_Manu((char *) pbTemp, wLen, pbReDataBuf, &nDataLenOut);

            if (dwRet != 0)
                return 0;
            HexUtil_HexToBytes(pbTemp1, pbReDataBuf, wLen * 2);
        }

        if (memcmp(szTag, "EF04", 4) == 0) {
            HexUtil_BytesToHex(SEF04_, pbTemp1, 16);
            ErrLog(SEF04_, nullptr, 0);
        } else if (memcmp(szTag, "EF06", 4) == 0) {
            HexUtil_BytesToHex(SEF06_, pbTemp1, 16);
            ErrLog(SEF06_, nullptr, 0);
        } else if (memcmp(szTag, "EF08", 4) == 0) {
            HexUtil_BytesToHex(SEF08_, pbTemp1, 16);
            ErrLog(SEF08_, nullptr, 0);
        } else if (memcmp(szTag, "EF02", 4) == 0) {
            HexUtil_BytesToHex(SEF02_, pbTemp1, 32);
            ErrLog(SEF02_, nullptr, 0);
        }
    } else {
        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
            HexUtil_BytesToHex(pbDataBuf + 4, pbData + 5, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
            HexUtil_BytesToHex(pbDataBuf + 2, pbData + 5, wLen);
        }
        if (memcmp(szTag, "9F10", 4) == 0) {
            strcpy_s(TagS9F10_, sizeof(TagS9F10_), "9F10");
            strcat_s(TagS9F10_, sizeof(TagS9F10_), pbDataBuf);
        } else if (memcmp(szTag, "008F", 4) == 0) {
            strcpy_s(TagS8F_, sizeof(TagS8F_), "8F");
            strcat_s(TagS8F_, sizeof(TagS8F_), pbDataBuf);
        } else if (memcmp(szTag, "0090", 4) == 0) {
            strcpy_s(TagS90_, sizeof(TagS90_), "90");
            strcat_s(TagS90_, sizeof(TagS90_), pbDataBuf);
        } else if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(DCTagS9F46_, sizeof(DCTagS9F46_), "9F46");
            strcat_s(DCTagS9F46_, sizeof(DCTagS9F46_), pbDataBuf);
        } else if (memcmp(szTag, "EF24", 4) == 0) {
            memcpy(SEF19_, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF26", 4) == 0) {
            memcpy(SEF20_, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF28", 4) == 0) {
            memcpy(SEF21_, pbDataBuf + 2, 6);
        }
    }
    if (memcmp(szTag, "EF", 2) != 0)
        ErrLog(pbDataBuf, nullptr, 0);

    return true;
}

bool CREADER::bApp05(uint8_t *pbData, uint16_t wLen) {
    char szTag[6]{};
    char pbDataBuf[2048]{};
    uint8_t pbTemp[1024]{}, pbTemp1[1024]{};
    uint8_t pbKey[20]{};
    uint8_t pbInitZero[10]{};
    uint32_t dwRet = 0;

    ErrLog("bApp02", nullptr, 2);
    HexUtil_BytesToHex(szTag, pbData + 1, 2);
    ErrLog(szTag, nullptr, 2);

    // B64 decode
    if ((memcmp(szTag, "9F46", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[4], pbTemp, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            HexUtil_BytesToHex(&pbDataBuf[2], pbTemp, wLen);
        }

        if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(ECTagS9F46_, sizeof(ECTagS9F46_), "9F46");
            strcat_s(ECTagS9F46_, sizeof(ECTagS9F46_), pbDataBuf);
        }
    }

    if (memcmp(szTag, "EF", 2) != 0)
        ErrLog(pbDataBuf, nullptr, 2);
    return true;
}

bool CREADER::bApp06(uint8_t *pbData, uint16_t wLen) {
    char szTag[6]{};
    char pbDataBuf[1024]{};
    uint8_t pbTemp[2048]{};
    uint8_t pbTemp1[2048]{};
    uint8_t pbKey[512]{};
    ErrLog("bApp06", nullptr, 2);
    HexUtil_BytesToHex(szTag, pbData + 1, 2);

    ErrLog(szTag, nullptr, 3);

    if (wLen >= 0x80) {
        strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
        sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
        HexUtil_BytesToHex(pbDataBuf + 4, pbData + 5, wLen);
    } else {
        sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
        HexUtil_BytesToHex(pbDataBuf + 2, pbData + 5, wLen);
    }
    if (memcmp(szTag, "9F10", 4) == 0) {
        strcpy_s(QTagS9F10_, sizeof(QTagS9F10_), "9F10");
        strcat_s(QTagS9F10_, sizeof(QTagS9F10_), pbDataBuf);
    } else if (memcmp(szTag, "9F46", 4) == 0) {
        strcpy_s(QTagS9F46_, sizeof(QTagS9F46_), "9F46");
        strcat_s(QTagS9F46_, sizeof(QTagS9F46_), pbDataBuf);
    }

    if (memcmp(szTag, "EF", 2) != 0)
        ErrLog(pbDataBuf, nullptr, 3);
    return true;
}

bool CREADER::bApp07(uint8_t *pbData, uint16_t wLen) {
    char szTag[10]{};
    char pbDataBuf[1024]{};
    uint8_t pbTemp[2048]{};
    uint8_t pbTemp1[2048]{};
    ErrLog("bApp07", nullptr, 2);
    HexUtil_BytesToHex(szTag, pbData + 1, 2);

    if (memcmp(szTag, "8020", 4) == 0) {
        HexUtil_BytesToHex(szTag, pbData + 1, 3);
    }
    if (memcmp(szTag, "9020", 4) == 0) {
        HexUtil_BytesToHex(szTag, pbData + 1, 3);
    }

    ErrLog(szTag, nullptr, 3);

    if (wLen >= 0x80) {
        strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
        sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
        HexUtil_BytesToHex(pbDataBuf + 4, pbData + 5, wLen);
    } else {
        sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
        HexUtil_BytesToHex(pbDataBuf + 2, pbData + 5, wLen);
    }

    if (memcmp(szTag, "DF61", 4) == 0) {
        strcpy_s(TagDF61_, sizeof(TagDF61_), "DF61");
        strcat_s(TagDF61_, sizeof(TagDF61_), pbDataBuf);
    } else if (memcmp(szTag, "DF62", 4) == 0) {
        strcpy_s(TagDF62_, sizeof(TagDF62_), "DF62");
        strcat_s(TagDF62_, sizeof(TagDF62_), pbDataBuf);
    } else if (memcmp(szTag, "DF63", 4) == 0) {
        strcpy_s(TagDF63_, sizeof(TagDF63_), "DF63");
        strcat_s(TagDF63_, sizeof(TagDF63_), pbDataBuf);
    }

    if (memcmp(szTag, "8020", 4) == 0) {
        memcpy(pbTemp, pbData + 5, 16);
        if (ConnectType_ == 0) {
            TriDesDecrypt(TranKey_, pbTemp, 16, &pbTemp[80]);
        } else {
            char data1[1024]{};
            char data2[1024]{};
            int32_t m_nDataLenOut;

            HexUtil_BytesToHex(data1, (uint8_t *) pbTemp, wLen);
            strcpy_s(data2, sizeof(data2), data1);
            _strupr_s(data2, sizeof(data2));
            memset(data1, 0, sizeof(data1));

            memset(pbTemp1, 0, sizeof(pbTemp1));

            if (!Hsm_) {
                sprintf_s(ErrTxt_, MAX_BUF_SIZE, "%s:%d HSM interface is not initialized", __FUNCTION__, __LINE__);
                return false;
            }
            int32_t dwRet = Hsm_->iDecrypt_zek_Manu(data2, wLen * 2, (char *) data1, &m_nDataLenOut);
            if (dwRet != 0) {
                return false;
            }

            HexUtil_HexToBytes(&pbTemp[80], data1, m_nDataLenOut * 2);
        }

        HexUtil_BytesToHex(CARD_KEY_EXApp_, &pbTemp[80], 16);
        ErrLog(CARD_KEY_EXApp_, nullptr, 3);

        if (wLen > 0) {
            if (memcmp(szTag, "802013", 6) == 0)
                HexUtil_BytesToHex(Tag802013_, &pbTemp[80], 16);
            if (memcmp(szTag, "802014", 6) == 0)
                HexUtil_BytesToHex(Tag802014_, &pbTemp[80], 16);
            if (memcmp(szTag, "802015", 6) == 0)
                HexUtil_BytesToHex(Tag802015_, &pbTemp[80], 16);
            if (memcmp(szTag, "802016", 6) == 0)
                HexUtil_BytesToHex(Tag802016_, &pbTemp[80], 16);
            if (memcmp(szTag, "802017", 6) == 0)
                HexUtil_BytesToHex(Tag802017_, &pbTemp[80], 16);
            if (memcmp(szTag, "802018", 6) == 0)
                HexUtil_BytesToHex(Tag802018_, &pbTemp[80], 16);
            if (memcmp(szTag, "802019", 6) == 0)
                HexUtil_BytesToHex(Tag802019_, &pbTemp[80], 16);
            if (memcmp(szTag, "80201A", 6) == 0)
                HexUtil_BytesToHex(Tag80201A_, &pbTemp[80], 16);
            if (memcmp(szTag, "80201B", 6) == 0)
                HexUtil_BytesToHex(Tag80201B_, &pbTemp[80], 16);
            if (memcmp(szTag, "80201C", 6) == 0)
                HexUtil_BytesToHex(Tag80201C_, &pbTemp[80], 16);
            if (memcmp(szTag, "80201D", 6) == 0)
                HexUtil_BytesToHex(Tag80201D_, &pbTemp[80], 16);
            if (memcmp(szTag, "80201E", 6) == 0)
                HexUtil_BytesToHex(Tag80201E_, &pbTemp[80], 16);
        }
    }

    if (memcmp(szTag, "902013", 6) == 0) {
        memcpy(Tag902013_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902014", 6) == 0) {
        memcpy(Tag902014_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902015", 6) == 0) {
        memcpy(Tag902015_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902016", 6) == 0) {
        memcpy(Tag902016_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902017", 6) == 0) {
        memcpy(Tag902017_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902018", 6) == 0) {
        memcpy(Tag902018_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902019", 6) == 0) {
        memcpy(Tag902019_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201A", 6) == 0) {
        memcpy(Tag90201A_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201B", 6) == 0) {
        memcpy(Tag90201B_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201C", 6) == 0) {
        memcpy(Tag90201C_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201D", 6) == 0) {
        memcpy(Tag90201D_, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201E", 6) == 0) {
        memcpy(Tag90201E_, pbDataBuf + 2, 6);
    }

    // 	if (memcmp(szTag, "EF", 2) != 0)
    // 		ErrLog(pbDataBuf, nullptr, 3);
    return true;
}

uint32_t CREADER::dwGetCardData(int32_t iDatalen, uint8_t *pbData, uint8_t *pBuffer) {
    uint8_t *pData, *pTemp1;
    uint8_t pbTemp[1024]{};
    uint8_t pbOneBlock[2048]{};
    uint8_t bApp[2]{};
    char pbDataBuf[512]{};
    char szCardNo[512]{};
    char szTag[5]{}, szL[5]{}, szValue[512]{};
    int32_t nBlockLen = 0;
    int32_t nFilelength = 0, numread = 0;
    int32_t nBufferLen = 0, i, nOff = 0;
    int32_t nDataLen = 0, nDataType = 0;

    nFilelength = iDatalen;
    pData = pbData;
    pTemp1 = pbData;
    // 处理读入数据流，组织为：长度 + 卡号 + 长度 + 名称 + 后续数据长度 + 01（第1个应用） + TLV流 +
    // 02（第2个应用） + TLV流 + 03（第3个应用） + TLV流
    //[01] --> 01
    // X002/X004 -- > 丢弃

    nBufferLen += 2; // 预留两字节长度空间
    while (nFilelength >= 1) {
        ErrLog(szTag, "", 0);
        if (pData[0] == '[') {
            pData++;
            nFilelength--;
            continue;
        } else if (pData[0] == ']') {
            pData++;
            nFilelength--;
            continue;
        } else if (pData[0] == 0xA) {
            pData++;
            nFilelength--;
            if (pbOneBlock[0] == 'X') {
                memset(pbOneBlock, 0, sizeof(pbOneBlock));
                nBlockLen = 0;
                continue;
            } else if (nBlockLen == 1 || nBlockLen == 2) {
                if (nBlockLen == 2) {
                    nBlockLen = nBlockLen / 2;
                    HexUtil_HexToBytes(bApp, (const char *) pbOneBlock, nBlockLen * 2);
                } else
                    bApp[0] = pbOneBlock[0] & 0xF;
                memset(pbOneBlock, 0, sizeof(pbOneBlock));
                nBlockLen = 0;
                continue;
            } else {
                // phrase block
                numread = 0;
                for (i = 0; i <= nBlockLen; i++) {
                    if (pbOneBlock[i] == '|')
                        break;
                    else
                        szTag[i] = pbOneBlock[i];
                } // for get tag
                if (memcmp(szTag, "EF02", 4) == 0) {
                    memset(szTag, 0, sizeof(szTag));
                    memset(pbOneBlock, 0, sizeof(pbOneBlock));
                    nBlockLen = 0;
                    continue;
                }

                if (memcmp(szTag, "SM", 2) == 0) {
                    //					memset(szTag, 0, sizeof(szTag));
                    memcpy(szTag, "AF", 2);
                }
                if (strlen(szTag) == 2) {
                    memcpy(szTag + 2, szTag, 2);
                    memcpy(szTag, "00", 2);
                }
                nBlockLen -= (i + 1);
                memcpy(pbOneBlock, pbOneBlock + i + 1, nBlockLen);

                numread = 0;
                for (i = 0; i <= nBlockLen; i++) {
                    if (pbOneBlock[i] == '|')
                        break;
                    else
                        szL[i] = pbOneBlock[i];
                } // for get len

                if ((memcmp(szTag, "AF", 2) == 0) || (memcmp(szTag, "EF", 2) == 0)) {
                    numread = atoi(szL) / 2;
                } else
                    numread = atoi(szL);
                nDataLen = numread;
                sprintf_s(szL, sizeof(szL), "%04x", numread);

                nBlockLen -= (i + 1);
                memcpy(pbOneBlock, pbOneBlock + i + 1, nBlockLen);

                numread = 0;
                for (i = 0; i <= nBlockLen; i++) {
                    if (pbOneBlock[i] == '|')
                        break;
                    else
                        szValue[i] = pbOneBlock[i];
                } // for get value

                // Tag90_/92/9F46/93/9F48/EF02/EF11/EF12/EF13/EF14/EF15/EF16 -->Base64 decode(放在动态库中)
                //				if ((memcmp(szTag, "0090", 4) == 0) ||
                //					(memcmp(szTag, "0092", 4) == 0) ||
                //					(memcmp(szTag, "0093", 4) == 0) ||
                //					(memcmp(szTag, "9F46", 4) == 0) ||
                //					(memcmp(szTag, "9F48", 4) == 0) ||
                //					(memcmp(szTag, "EF11", 4) == 0) ||
                //					(memcmp(szTag, "EF12", 4) == 0) ||
                //					(memcmp(szTag, "EF13", 4) == 0) ||
                //					(memcmp(szTag, "EF14", 4) == 0) ||
                //					(memcmp(szTag, "EF15", 4) == 0) ||
                //					(memcmp(szTag, "EF16", 4) == 0) ){
                //				}
            } // else  phrase block
            if (memcmp(szTag, "EF10", 4) == 0)
                i = 0;
            if (memcmp(szTag, "AF10", 4) == 0)
                i = 0;

            memcpy(pBuffer + nBufferLen, bApp, 1);
            nBufferLen++;

            HexUtil_HexToBytes(pBuffer + nBufferLen, szTag, 4);
            nBufferLen += 2;

            if (memcmp(szTag, "005A", 4) == 0) {
                numread = strlen(szValue);
                if ((numread % 2) != 0) {
                    numread++;
                    strcat_s(szValue, sizeof(szValue), "F");
                    memset(szL, 0, sizeof(szL));
                    sprintf_s(szL, sizeof(szL), "%04x", numread / 2);
                }
            }

            HexUtil_HexToBytes(pBuffer + nBufferLen, szL, 4);
            nBufferLen += 2;

            if ((memcmp(szTag, "0050", 4) == 0) ||
                //				(memcmp(szTag, "5F20", 4) == 0) ||
                (memcmp(szTag, "9F0B", 4) == 0) || (memcmp(szTag, "9F74", 4) == 0) ||
                //			(memcmp(szTag, "9F61", 4) == 0) ||
                (memcmp(szTag, "5F2D", 4) == 0)) {
                numread = strlen(szValue);
                memcpy(pBuffer + nBufferLen, szValue, numread);
                nBufferLen += numread;
            } else {
                numread = strlen(szValue) / 2;
                HexUtil_HexToBytes(pBuffer + nBufferLen, szValue, numread * 2);
                nBufferLen += numread;
            }

            memset(pbOneBlock, 0, sizeof(pbOneBlock));
            nBlockLen = 0;
            memset(szTag, 0, sizeof(szTag));
            memset(szL, 0, sizeof(szL));
            memset(szValue, 0, sizeof(szValue));
        } // else if (pData[0] == 0xA)
        else {
            memcpy(pbOneBlock + nBlockLen, pData, 1);
            pData++;
            nBlockLen++;
            nFilelength--;
        }
    }

    sprintf_s(szL, sizeof(szL), "%04x", nBufferLen);
    HexUtil_HexToBytes(pBuffer, szL, 4);

    return 0;
}

bool CREADER::InitTag(uint8_t *pData, uint8_t *pBuffer) {
    uint8_t *pTemp1, *pTemp2;
    uint8_t pbTemp[256]{};
    uint8_t pbOneBlock[2048]{};
    uint8_t bApp[2]{};
    char pbDataBuf[512]{};
    char szCardNo[1024]{};
    char szTag[100]{}, szL[10]{}, szValue[1512]{};
    char Temp_data[1024]{}, szTemp[1024]{};
    int32_t nBlockLen = 0;
    int32_t nFilelength = 0;
    int32_t numread = 0;
    int32_t nBufferLen = 0;
    int32_t i = 0;
    int32_t nDataLen = 0;
    int32_t nOff = 0;

    strcpy_s(szCardNo, sizeof(szCardNo), "6214651005642045");

    nFilelength = strlen((char *) pData);

    pTemp1 = pData;

    pBuffer[0] = 0x0;
    pBuffer[1] = strlen(szCardNo);
    memcpy(pBuffer + 2, szCardNo, pBuffer[1]);
    nBufferLen = 2 + pBuffer[1];

    // name
    pTemp2 = pBuffer;
    memcpy(pBuffer + nBufferLen, "\x0\x8", 2);
    nBufferLen += 2;
    memcpy(pBuffer + nBufferLen, "\x57\x11\x30\x30\x0\x0\x0\x0", 8);
    nBufferLen += 8;
    nOff = nBufferLen;
    // 两字节长度空间
    nBufferLen += 2;

    uint8_t bTag = 0; // 用于标记当前处理的数据是TLV中的T/L/V, 0 -- T , 1 == L , 2 == V
    uint8_t pbApp[2048]{};
    int32_t nApp = 0;
    bool bTag5F34 = false;

    while (nFilelength > 0) {
        if (pData[0] == '[') {
            pData++;
            nFilelength--;
            continue;
        } else if (pData[0] == ']') {
            pData++;
            nFilelength--;
            continue;
        } else if (pData[0] == 0xD) {
            // 针对脱敏数据    正常数据没有0x0D  脱敏有0x0D
            pData++;
            nFilelength--;
            continue;
        } else if (pData[0] == 0xA) {
            pData++;
            nFilelength--;

            bTag = 0;
            if (szTag[0] == 'X') {
                if (memcmp(szTag, "X003", 4) == 0) {
                    for (int32_t m = 0; m < strlen(szValue) - 5; m++) {
                        if (memcmp(szValue + m, "5F34", 4) == 0) {
                            bTag5F34 = true;
                            break;
                        }
                    }
                }
                // wanggang end for 5F34
                memset(szTag, 0, sizeof(szTag));
                memset(szL, 0, sizeof(szL));
                memset(szValue, 0, sizeof(szValue));
                memset(pbApp, 0, sizeof(pbApp));
                nApp = 0;
                continue;
            } else if (nBlockLen == 2) {
                nBlockLen = nBlockLen / 2;
                HexUtil_HexToBytes(bApp, (const char *) pbApp, nApp * 2);
                memset(pbApp, 0, sizeof(pbApp));
                nApp = 0;
                memset(pbOneBlock, 0, sizeof(pbOneBlock));
                nBlockLen = 0;
                continue;
            }

            memcpy(pBuffer + nBufferLen, bApp, 1);
            nBufferLen++;

            HexUtil_HexToBytes(pBuffer + nBufferLen, szTag, strlen(szTag));
            nBufferLen += strlen(szTag) / 2;

            if (memcmp(szTag, "005A", 4) == 0) {
                numread = strlen(szValue);
                if ((numread % 2) != 0) {
                    numread++;
                    strcat_s(szValue, sizeof(szValue), "F");
                    memset(szL, 0, sizeof(szL));
                    sprintf_s(szL, sizeof(szL), "%04x", numread / 2);
                }
            }
            if ((memcmp(szTag, "DF61", 4) == 0)) {
                numread = strlen(szValue) / 2;
                memset(szL, 0, sizeof(szL));
                sprintf_s(szL, sizeof(szL), "%04x", numread);
            }
            HexUtil_HexToBytes(pBuffer + nBufferLen, szL, 4);
            nBufferLen += 2;

            if ((memcmp(szTag, "0050", 4) == 0) ||
                //	(memcmp(szTag, "5F20", 4) == 0) ||
                (memcmp(szTag, "9F0B", 4) == 0) || (memcmp(szTag, "9F74", 4) == 0) ||
                //	(memcmp(szTag, "DF61", 4) == 0) ||
                (memcmp(szTag, "5F2D", 4) == 0)) {
                numread = strlen(szValue);
                memcpy(pBuffer + nBufferLen, szValue, numread);
                nBufferLen += numread;
            } else {
                numread = strlen(szValue) / 2;
                HexUtil_HexToBytes(pBuffer + nBufferLen, szValue, numread * 2);
                nBufferLen += numread;
            }

            memset(pbOneBlock, 0, sizeof(pbOneBlock));
            nBlockLen = 0;
            memset(szTag, 0, sizeof(szTag));
            memset(szL, 0, sizeof(szL));
            memset(szValue, 0, sizeof(szValue));
        } // else if (pData[0] == 0xA)
        else {
            memcpy(pbApp + nApp, pData, 1);
            nApp++;
            memcpy(pbOneBlock + nBlockLen, pData, 1);
            pData++;
            if (pData[0] == 0x0A) {
                continue;
            }
            nBlockLen++;
            nFilelength--;

            if (pData[0] == 0x7C) {
                if (bTag == 0) {
                    // Get T
                    memset(szTag, 0, sizeof(szTag));
                    memcpy(szTag, pbOneBlock, nBlockLen);
                    if (strlen(szTag) == 2) {
                        memcpy(szTag + 2, szTag, 2);
                        memcpy(szTag, "00", 2);
                    }
                    if (strlen(szTag) == 4 && memcmp(szTag, "SM", 2) == 0) {
                        //	memcpy(szTag+2, szTag+1, 2);
                        memcpy(szTag, "0A", 2);
                    }
                    if (strlen(szTag) == 6 && memcmp(szTag, "SM", 2) == 0) {
                        char szTemp[10]{};
                        memcpy(szTemp, szTag + 2, 4);
                        memcpy(szTemp + 1, "A", 1);
                        memset(szTag, 0, sizeof(szTag));
                        memcpy(szTag, szTemp, 4);
                    }
                    memset(pbOneBlock, 0, sizeof(pbOneBlock));
                    nBlockLen = 0;
                    bTag++;
                    pData++;
                    nFilelength--;
                } else if (bTag == 1) {
                    // Get L
                    memset(szL, 0, sizeof(szL));
                    memcpy(szL, pbOneBlock, nBlockLen);
                    numread = atoi(szL);

                    if ((memcmp(szTag, "EF", 2) == 0) || (memcmp(szTag, "EA", 2) == 0)) {
                        numread = numread / 2;
                    }

                    nDataLen = numread;
                    sprintf_s(szL, sizeof(szL), "%04x", numread);
                    memset(pbOneBlock, 0, sizeof(pbOneBlock));
                    nBlockLen = 0;
                    memset(pbApp, 0, sizeof(pbApp));
                    nApp = 0;
                    pData++;
                    nFilelength--;

                    if ((memcmp(szTag, "0090", 4) != 0) && (memcmp(szTag, "0092", 4) != 0) &&
                        (memcmp(szTag, "0093", 4) != 0) && (memcmp(szTag, "9F46", 4) != 0) &&
                        (memcmp(szTag, "9F48", 4) != 0) && (memcmp(szTag, "EF02", 4) != 0) &&
                        (memcmp(szTag, "EF11", 4) != 0) && (memcmp(szTag, "EF12", 4) != 0) &&
                        (memcmp(szTag, "EF13", 4) != 0) && (memcmp(szTag, "EF14", 4) != 0) &&
                        (memcmp(szTag, "EF15", 4) != 0) && (memcmp(szTag, "EF16", 4) != 0) &&
                        (memcmp(szTag, "0A90", 4) != 0) && (memcmp(szTag, "0A93", 4) != 0) &&
                        (memcmp(szTag, "9A46", 4) != 0) && (memcmp(szTag, "EA02", 4) != 0) &&
                        (memcmp(szTag, "EA11", 4) != 0) && (memcmp(szTag, "EA12", 4) != 0) &&
                        (memcmp(szTag, "EA13", 4) != 0) && (memcmp(szTag, "EA14", 4) != 0) &&
                        (memcmp(szTag, "EA15", 4) != 0) && (memcmp(szTag, "EA16", 4) != 0)) {
                        // for get value
                        if (memcmp(szTag, "005A", 4) == 0) {
                            if (numread % 2 != 0)
                                numread = numread * 2 + 1;
                            else
                                numread = numread * 2;
                            memcpy(szValue, pData, numread);
                        }

                        //          if ((memcmp(szTag, "DF61", 4) == 0))
                        // 			{
                        // 				numread = strlen(szValue) / 2;
                        // 				memset(szL, 0, sizeof(szL));
                        // 				sprintf_s(szL, sizeof(szL), "%04x", numread);
                        //
                        // 			}

                        else if ((memcmp(szTag, "0050", 4) == 0) ||
                                 //	(memcmp(szTag, "5F20", 4) == 0) ||
                                 (memcmp(szTag, "9F0B", 4) == 0) || (memcmp(szTag, "DF01", 4) == 0) ||
                                 (memcmp(szTag, "9F74", 4) == 0) ||
                                 //(memcmp(szTag, "DF61", 4) == 0) ||
                                 (memcmp(szTag, "X003", 4) == 0) || (memcmp(szTag, "5F2D", 4) == 0))
                            memcpy(szValue, pData, numread);
                        else {
                            numread = numread * 2;
                            memcpy(szValue, pData, numread);
                        }
                        pData += (numread + 1);
                        nFilelength -= (numread + 1);
                        bTag = 0;
                    } else {
                        memset(pbOneBlock, 0, sizeof(pbOneBlock));
                        nBlockLen = 0;
                        memset(pbApp, 0, sizeof(pbApp));
                        nApp = 0;
                        bTag++;
                    }
                } else if (bTag == 2) {
                    numread = numread * 2;
                    if (memcmp(szTag, "EF02", 4) == 0) {
                        szTag[0] = 'X';
                    } else {
                        memcpy(szValue, pbOneBlock, nBlockLen);
                    }
                    bTag = 0;
                    pData++;
                    nFilelength--;
                    memset(pbOneBlock, 0, sizeof(pbOneBlock));
                    nBlockLen = 0;
                    memset(pbApp, 0, sizeof(pbApp));
                    nApp = 0;
                }
            }
        }
    }
    sprintf_s(szL, sizeof(szL), "%04x", nBufferLen);
    HexUtil_HexToBytes(pBuffer + nOff, szL, 4);
    return true;
}

uint32_t CREADER::dwGetCardData_JN(char *szCard_Data, int32_t nBlockLen, uint8_t pData1[10000], uint8_t pData2[10000],
                                   uint8_t pData3[10000], uint8_t pData4[10000], uint8_t pData5[10000],
                                   uint8_t pData6[10000], uint8_t pData7[10000]) {
    int32_t i, j, k, o, m, p, q, n;
    uint8_t pData8[100];
    // 获取单条数据中IC部分数据内容
    for (i = 0; i < nBlockLen; i++) {
        if (memcmp(szCard_Data + i, "[99]", 4) == 0) {
            memcpy(pData8, szCard_Data + i, nBlockLen - i);
            break;
        }
    }
    // 小额支付扩展应用
    for (j = 0; j < nBlockLen; j++) {
        if (memcmp(szCard_Data + j, "[70]", 4) == 0) {
            memcpy(pData7, szCard_Data + j, i - j);
            break;
        }
    }
    // 国密非接触应用
    for (k = 0; k < nBlockLen; k++) {
        if (memcmp(szCard_Data + k, "[60]", 4) == 0) {
            memcpy(pData6, szCard_Data + k, j - k);
            break;
        }
    }
    // 国密电子现金
    for (o = 0; o < nBlockLen; o++) {
        if (memcmp(szCard_Data + o, "[50]", 4) == 0) {
            memcpy(pData5, szCard_Data + o, k - o);
            break;
        }
    }
    // 国密借记应用
    for (m = 0; m < nBlockLen; m++) {
        if (memcmp(szCard_Data + m, "[40]", 4) == 0) {
            memcpy(pData4, szCard_Data + m, o - m);
            break;
        }
    }
    // 非接触应用
    for (p = 0; p < nBlockLen; p++) {
        if (memcmp(szCard_Data + p, "[30]", 4) == 0) {
            memcpy(pData3, szCard_Data + p, m - p);
            break;
        }
    }
    // 电子现金
    for (q = 0; q < nBlockLen; q++) {
        if (memcmp(szCard_Data + q, "[20]", 4) == 0) {
            memcpy(pData2, szCard_Data + q, p - q);
            break;
        }
    }
    // 借记应用
    for (n = 0; n < nBlockLen; n++) {
        if (memcmp(szCard_Data + n, "[10]", 4) == 0) {
            memcpy(pData1, szCard_Data + n, q - n);
            break;
        }
    }

    return 0;
}

bool CREADER::bGetTag_ZY1(uint8_t *pbDataBuf, uint32_t dwDataLen) // 借贷记
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};

    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }

            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                if (memcmp(pTLVData + 1, "EFXX", 4) == 0) {
                    pTLVData[1] = '8';
                    pTLVData[2] = '3';
                    pTLVData[3] = '0';
                    pTLVData[4] = '2';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }
            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            memcpy(pTLVData + 5, szL, 4);
            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            if (k % 2 != 0) {
                pTemp[k] = 'F';
                k = k + 1;
            }

            char szTemp[100]{};
            // 			memcpy(szTemp,pTLVData+1,4);
            if (memcmp(pTLVData + 1, "0050", 4) == 0) {
                HexUtil_BytesToHex(szTemp, pTemp, k);
                memcpy(pTLVData + 9, (uint8_t *) szTemp, k * 2);
                pbData[0] = 0x01;
                HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen * 2 + 8) * 2);
                bApp01(pbData, dwLen * 2);
            } else if (memcmp(pTLVData + 1, "0057", 4) == 0) {
                memcpy(pTLVData + 9, pTemp, k);
                pbData[0] = 0x01;
                HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, 160);
                bApp01(pbData, 80);
            } else {
                memcpy(pTLVData + 9, pTemp, k);
                pbData[0] = 0x01;
                HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
                bApp01(pbData, dwLen);
            }
        }
    }

    //	pbDataBuf[3]=']';
    return true;
}

bool CREADER::bGetTag_ZY2(uint8_t *pbDataBuf, uint32_t dwDataLen) // 电子现金
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};
    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }
            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "EF", 2) == 0)
                    continue;
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }
            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            memcpy(pTLVData + 5, szL, 4);
            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            memcpy(pTLVData + 9, pTemp, k + 1);
            pbData[0] = 0x01;
            HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
            bApp02(pbData, dwLen);
        }
    }

    // pbDataBuf[3]=']';
    return true;
}

bool CREADER::bGetTag_ZY3(uint8_t *pbDataBuf, uint32_t dwDataLen) // qPBOC
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};

    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }

            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "KF", 2) == 0)
                    pTLVData[1] = 'C';
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }

            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            memcpy(pTLVData + 5, szL, 4);
            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            memcpy(pTLVData + 9, pTemp, k + 1);
            pbData[0] = 0x01;
            HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
            bApp03(pbData, dwLen);
        }
    }

    // pbDataBuf[3]=']';
    return true;
}

bool CREADER::bGetTag_ZY4(uint8_t *pbDataBuf, uint32_t dwDataLen) // 国密借贷记
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};

    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }

            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                if (memcmp(pTLVData + 1, "EFXX", 4) == 0) {
                    pTLVData[1] = '8';
                    pTLVData[2] = '3';
                    pTLVData[3] = '0';
                    pTLVData[4] = '2';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }
            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            memcpy(pTLVData + 5, szL, 4);
            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            if (k % 2 != 0) {
                pTemp[k] = 'F';
                k = k + 1;
            }
            memcpy(pTLVData + 9, pTemp, k);
            pbData[0] = 0x01;
            HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
            bApp04(pbData, dwLen);
        }
    }

    //	pbDataBuf[3]=']';
    return true;
}

bool CREADER::bGetTag_ZY5(uint8_t *pbDataBuf, uint32_t dwDataLen) // 电子现金国密
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};
    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }
            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "EF", 2) == 0)
                    continue;
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }
            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            memcpy(pTLVData + 5, szL, 4);
            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            memcpy(pTLVData + 9, pTemp, k + 1);
            pbData[0] = 0x01;
            HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
            bApp05(pbData, dwLen);
        }
    }

    // pbDataBuf[3]=']';
    return true;
}

bool CREADER::bGetTag_ZY6(uint8_t *pbDataBuf, uint32_t dwDataLen) // 国密qPBOC
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};

    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }

            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "KF", 2) == 0)
                    pTLVData[1] = 'C';
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|')
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }

            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            memcpy(pTLVData + 5, szL, 4);
            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            memcpy(pTLVData + 9, pTemp, k + 1);
            pbData[0] = 0x01;
            HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
            bApp06(pbData, dwLen);
        }
    }

    // pbDataBuf[3]=']';
    return true;
}

bool CREADER::bGetTag_ZY7(uint8_t *pbDataBuf, uint32_t dwDataLen) // 小额支付扩展应用
{
    int32_t i, j, k, nDataLen;
    uint16_t dwLen = 0;
    uint8_t pTLVData[4096]{}, pTemp[4096]{}, pbData[4096]{};
    char szL[5]{};

    // pbDataBuf[3]='@';
    for (i = 0; i < dwDataLen - 5; i++) {
        memset(szL, 0, sizeof(szL));
        memset(pTLVData, 0, sizeof(pTLVData));
        memset(pTemp, 0, sizeof(pTemp));
        pTLVData[0] = 0x01;
        if (pbDataBuf[i] == '@') {
            if (pbDataBuf[i + 1] == 'X' || pbDataBuf[i + 1] == '[' || pbDataBuf[i + 1] == '<') {
                continue;
            }

            if (pbDataBuf[i + 7] == '|' && pbDataBuf[i + 5] != '|' && pbDataBuf[i + 1] != '8' &&
                pbDataBuf[i + 1] != '9') {
                if (pbDataBuf[i + 1] == 'S' && pbDataBuf[i + 2] == 'M') {
                    memcpy(pTLVData + 1, "A", 1);
                    memcpy(pTLVData + 2, pbDataBuf + i + 4, 3);
                    k = 0;
                    j = i + 8;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                } else {
                    memcpy(pTLVData + 1, "00", 2);
                    memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                    k = 0;
                    j = i + 4;
                    while (1) {
                        if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                            break;
                        szL[k] = pbDataBuf[j];
                        k++;
                        j++;
                    }
                }
            } else if (pbDataBuf[i + 3] == '|') {
                memcpy(pTLVData + 1, "00", 2);
                memcpy(pTLVData + 3, pbDataBuf + i + 1, 2);
                k = 0;
                j = i + 4;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 5] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 4);
                if (memcmp(pTLVData + 1, "SM", 2) == 0) {
                    pTLVData[1] = 'A';
                    pTLVData[2] = '0';
                }
                if (memcmp(pTLVData + 1, "EFXX", 4) == 0) {
                    pTLVData[1] = '8';
                    pTLVData[2] = '3';
                    pTLVData[3] = '0';
                    pTLVData[4] = '2';
                }
                k = 0;
                j = i + 6;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            } else if (pbDataBuf[i + 7] == '|') {
                memcpy(pTLVData + 1, pbDataBuf + i + 1, 6);

                k = 0;
                j = i + 8;
                while (1) {
                    if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                        break;
                    szL[k] = pbDataBuf[j];
                    k++;
                    j++;
                }
            }
            nDataLen = atoi(szL);
            dwLen = nDataLen / 2;
            sprintf_s(szL, sizeof(szL), "%04x", nDataLen);
            if (pbDataBuf[i + 1] == '8' || pbDataBuf[i + 1] == '9') {
                memcpy(pTLVData + 7, szL, 4);
            } else {
                memcpy(pTLVData + 5, szL, 4);
            }

            k = 0;
            j = j + 1;
            while (1) {
                if (pbDataBuf[j] == '|' || (pbDataBuf[j] == '@'))
                    break;
                pTemp[k] = pbDataBuf[j];
                k++;
                j++;
            }
            if (k % 2 != 0) {
                pTemp[k] = 'F';
                k = k + 1;
            }
            memcpy(pTLVData + 9, pTemp, k);
            pbData[0] = 0x01;
            HexUtil_HexToBytes(&pbData[1], (const char *) pTLVData + 1, (dwLen + 8) * 2);
            bApp07(pbData, dwLen);
        }
    }

    //	pbDataBuf[3]=']';
    return true;
}

uint32_t CREADER::dwGetSecureDGI() {
    uint8_t pbSendBuf[300]{}, pbRecvBuf[400]{};
    uint8_t bSendBufLen = 0;
    uint8_t pbTemp[100]{};
    uint8_t pbInit[10]{};
    char szTemp[100]{};

    // 国密算法SM
    bSendBufLen = 0x20;
    HexUtil_HexToBytes(pbSendBuf, SEF02_, bSendBufLen * 2);
    memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
    bSendBufLen = bSendBufLen + 8;
    TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
    strcat_s(DGI8100_, sizeof(DGI8100_), "8100");
    sprintf_s(DGI8100_ + 4, sizeof(DGI8100_) - 4, "%02x", bSendBufLen);
    HexUtil_BytesToHex(DGI8100_ + 6, pbRecvBuf, bSendBufLen);

    HexUtil_HexToBytes(pbSendBuf, SEF04_, 32);
    //
    // 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp,(char*)pbSendBuf); //国密算法
    HexUtil_HexToBytes(pbSendBuf + 16, SEF08_, 32);
    //
    // 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+3,(char*)pbSendBuf+16);
    HexUtil_HexToBytes(pbSendBuf + 32, SEF06_, 32);
    //
    // 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+6,(char*)pbSendBuf+32);

    DGI(DGI9001_, sizeof(DGI9001_), "9001", "%s%s%s", SEF19_, SEF21_, SEF20_);

    TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 48, pbRecvBuf);
    strcat_s(DGI8001_, sizeof(DGI8001_), "800130");
    HexUtil_BytesToHex(DGI8001_ + 6, pbRecvBuf, 48);

    if (strlen(DCTag9F46_) > 6) {
        memset(pbTemp, 0, sizeof(pbTemp));
        HexUtil_HexToBytes(pbSendBuf, EMV_UDK_, 32);
        HexUtil_HexToBytes(pbSendBuf + 16, EMV_UDK_mac_, 32);
        HexUtil_HexToBytes(pbSendBuf + 32, EMV_UDK_enc_, 32);

        // 	TriDesEncrypt(pbSendBuf, pbInit, 8, pbTemp);
        // 	memset(pbInit, 0, 10);
        // 	TriDesEncrypt(&pbSendBuf[16], pbInit, 8, &pbTemp[3]);
        // 	memset(pbInit, 0, 10);
        // 	TriDesEncrypt(&pbSendBuf[32], pbInit, 8, &pbTemp[6]);

        // DGI(DGI9000_, sizeof(DGI9000_), "9000",  "%s", EMV_CKV_);
        DGI(DGI9000_, sizeof(DGI9000_), "9000", "%s%s%s", EF19_, EF21_, EF20_);

        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 48, pbRecvBuf);
        strcat_s(DGI8000_, sizeof(DGI8000_), "30");
        HexUtil_BytesToHex(DGI8000_ + 6, pbRecvBuf, 48);

        memset(pbSendBuf, 0, 300);
        memset(pbRecvBuf, 0, 400);

        if (strlen(EMV_PIN_Value_) > 6) {
            HexUtil_HexToBytes(pbSendBuf, EMV_PIN_Value_, 16);
            TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 8, pbRecvBuf);
            strcat_s(DGI8010_, sizeof(DGI8010_), "801008");
            HexUtil_BytesToHex(DGI8010_ + 6, pbRecvBuf, 8);
        }

        if (strlen(DGI8010_) < 8) {
            strcpy_s(EMV_PIN_Value_, sizeof(EMV_PIN_Value_), "26123456FFFFFFFF");
            HexUtil_HexToBytes(pbSendBuf, EMV_PIN_Value_, 16);
            TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 8, pbRecvBuf);
            strcat_s(DGI8010_, sizeof(DGI8010_), "801008");
            HexUtil_BytesToHex(DGI8010_ + 6, pbRecvBuf, 8);
        }

        if (strlen(EMV_PIN_TryLimit_) > 0) {
            strcpy_s(DGI9010_, sizeof(DGI9010_), "901002");
            strcat_s(DGI9010_, sizeof(DGI9010_), EMV_PIN_TryLimit_);
            strcat_s(DGI9010_, sizeof(DGI9010_), EMV_PIN_TryLimit_);
        } else {
            strcpy_s(DGI9010_, sizeof(DGI9010_), "9010020909");
        }

        HexUtil_HexToBytes(pbSendBuf, DGI8020_ + 6, 384);
        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 192, pbRecvBuf);
        strcat_s(DGI8020_, sizeof(DGI8020_), "8020C0");
        HexUtil_BytesToHex(DGI8020_ + 6, pbRecvBuf, 192);

        bSendBufLen = strlen(ICC_RSA_Qinv_) / 2;
        if ((bSendBufLen > 0x40) && (ChipType_ == THD89_E304_CARD)) {
            strcpy_s(QTag94_, sizeof(QTag94_), "94141801010018030400280103012807070030010100");

            DGI(DGI9207_, sizeof(DGI9207_), "9207", "%s%s%s", Tag82_, QTag94_, QTag9F10_);
        } else {
            strcpy_s(QTag94_, sizeof(QTag94_), "941018010100180304002801030128070700");

            DGI(DGI9207_, sizeof(DGI9207_), "9207", "%s%s%s", Tag82_, QTag94_, QTag9F10_);
        }

        bSendBufLen = strlen(ICC_RSA_Qinv_) / 2;
        HexUtil_HexToBytes(pbSendBuf, ICC_RSA_Qinv_, bSendBufLen * 2);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8201_ + 4, sizeof(DGI8201_) - 4, "%02x", bSendBufLen + 8);
        HexUtil_BytesToHex(DGI8201_ + 6, pbRecvBuf, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_dq_) / 2;
        HexUtil_HexToBytes(pbSendBuf, ICC_RSA_dq_, bSendBufLen * 2);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8202_ + 4, sizeof(DGI8202_) - 4, "%02x", bSendBufLen + 8);
        HexUtil_BytesToHex(DGI8202_ + 6, pbRecvBuf, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_dp_) / 2;
        HexUtil_HexToBytes(pbSendBuf, ICC_RSA_dp_, bSendBufLen * 2);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8203_ + 4, sizeof(DGI8203_) - 4, "%02x", bSendBufLen + 8);
        HexUtil_BytesToHex(DGI8203_ + 6, pbRecvBuf, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_Q_) / 2;
        HexUtil_HexToBytes(pbSendBuf, ICC_RSA_Q_, bSendBufLen * 2);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8204_ + 4, sizeof(DGI8204_) - 4, "%02x", bSendBufLen + 8);
        HexUtil_BytesToHex(DGI8204_ + 6, pbRecvBuf, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_P_) / 2;
        HexUtil_HexToBytes(pbSendBuf, ICC_RSA_P_, bSendBufLen * 2);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8205_ + 4, sizeof(DGI8205_) - 4, "%02x", bSendBufLen + 8);
        HexUtil_BytesToHex(DGI8205_ + 6, pbRecvBuf, bSendBufLen + 8);
    }
    return 0;
}

uint32_t CREADER::dwInstall(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cInfo[1024];
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwInstall", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "00A4040008A000000003000000");

    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    // DEL PSE
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E40000104F0E315041592E5359532E4444463031");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DEL PPSE
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E40000104F0E325041592E5359532E4444463031");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DEL AID 01
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E400000A4F08A000000333010101");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DEL AID 02
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E400000A4F08A000000333010102");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DLE AID 03
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E400000A4F08A000000333010103");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DEL AID 06
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E400000A4F08A000000333010106");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DEL DATA AID
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02x%s", strlen(Tag4F_) / 2, Tag4F_);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    strcpy_s(szTemp, sizeof(szTemp), "07D15600002745440AD15600002745445053450E315041592E5359532E4444463031010002c90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    strcpy_s(szTemp, sizeof(szTemp), "07D15600002745440AD15600002745445053450E325041592E5359532E4444463031010002c90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    strcpy_s(szTemp, sizeof(szTemp), "07D156000027454408D156000027454401");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F_ + 4) / 2, Tag4F_ + 4);

    strcat_s(szTemp, sizeof(szTemp), "011006C904000002A200");

    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwAuthention(uint8_t bSafeLevel) {
    uint8_t pbSendBuf[1024]{};
    uint8_t pbRecvBuf[512]{};
    uint8_t pbKeyData[512]{};
    uint8_t pbSequenceCounter[32]{};
    uint8_t pbCardChallenge[32]{};
    uint8_t pbCardCryto[32]{};
    uint8_t pbTermChallenge[32]{};
    uint8_t pbTemp[512]{};
    uint8_t pbInit[512]{};
    char szTemp[512]{};

    char szTemp1[512]{};
    char szTemp2[512]{};
    char szTemp3[512]{};

    //	char    ModuleName_[512]      {};
    char cInfo[512]{};

    char szKeyType = '0';
    uint32_t dwRet = 0;

    memset(InitVec_, 0, 8);
    P1P2_ = 0;

    memcpy(pbTermChallenge, "\x20\x21\x22\x23\x24\x25\x26\x27", 8);
    strcpy_s((char *) pbSendBuf, sizeof(pbSendBuf), "80500100082021222324252627");
    dwRet = CardCommand((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    memset(pbSendBuf, 0, sizeof(pbSendBuf));
    HexUtil_HexToBytes(pbSendBuf, (const char *) pbRecvBuf, strlen((char *) pbRecvBuf));

    memcpy(pbKeyData, pbSendBuf, 10);
    AlgSCP_ = pbSendBuf[11];
    memcpy(pbCardChallenge, &pbSendBuf[12], 8);
    memcpy(pbCardCryto, &pbSendBuf[20], 8);

    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(KeyData_, sizeof(KeyData_), szTemp);
    // enc子密钥和过程密钥

    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(CardKeyKMC_, pbSendBuf, 16, CardKeyEnc_);

    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);

    // mac子密钥

    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(CardKeyKMC_, pbSendBuf, 16, CardKeyMac_);

    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);

    // dek子密钥

    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(CardKeyKMC_, pbSendBuf, 16, CardKeyDek_);

    if (AlgSCP_ == 1) {
        memcpy(pbSendBuf, pbCardChallenge + 4, 4);
        memcpy(pbSendBuf + 4, pbTermChallenge, 4);
        memcpy(pbSendBuf + 8, pbCardChallenge, 4);
        memcpy(pbSendBuf + 12, pbTermChallenge + 4, 4);
        TriDesEncrypt(CardKeyEnc_, pbSendBuf, 16, CardKeyEncSk_);
        TriDesEncrypt(CardKeyMac_, pbSendBuf, 16, CardKeyMacSk_);
        memcpy(CardKeyDekSk_, CardKeyDek_, 16);
    } else if (AlgSCP_ == 2) {
        memset(pbSendBuf, 0, 16);
        memcpy(pbSendBuf, "\x01\x82", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(CardKeyEnc_, 16, pbInit, pbSendBuf, 16, CardKeyEncSk_);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x01", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(CardKeyMac_, 16, pbInit, pbSendBuf, 16, CardKeyMacSk_);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x81", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(CardKeyDek_, 16, pbInit, pbSendBuf, 16, CardKeyDekSk_);
    }

    // verify cardcryto
    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbTermChallenge, 8);
    memcpy(pbSendBuf + 8, pbCardChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);

    TriDesEncryptCBC(CardKeyEncSk_, 16, pbInit, pbSendBuf, 24, pbRecvBuf);
    memcpy(pbRecvBuf, &pbRecvBuf[16], 8);

    if (memcmp(&pbRecvBuf[0], pbCardCryto, 8) != 0) {
        sprintf_s(cInfo, sizeof(cInfo), "Check Card pbCardCryto Erro", "");
        fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 10, cInfo, ErrTxt_);
        return 10;
    }

    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbCardChallenge, 8);
    memcpy(pbSendBuf + 8, pbTermChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);

    // 	if (ConnectType_!=0)
    // 	{
    // 		dwRet = Hsm_->iMac_sk(szKeyType, EncCipher_, szTemp, szTemp1);
    // 		if(dwRet != 0)	return 15;
    // 	}
    // 	else
    // 	{
    TriDesEncryptCBC(CardKeyEncSk_, 16, pbInit, pbSendBuf, 24, pbRecvBuf);
    memcpy(pbRecvBuf, &pbRecvBuf[16], 8);
    //	}

    memset(pbSendBuf, sizeof(pbSendBuf), 0);
    memcpy(pbSendBuf, "\x80\x82\x0\x0\x08", 5);
    pbSendBuf[2] = bSafeLevel;

    memset(szTemp, 0, sizeof(szTemp));

    HexUtil_BytesToHex(szTemp, pbSendBuf, 5);
    HexUtil_BytesToHex(&szTemp[10], pbRecvBuf, 8);
    sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "%s", szTemp);

    Safe_ = bSafeLevel;
    IsAuth_ = true;
    dwRet = dwAPDU((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    IsAuth_ = false;
    return dwRet;
}

uint32_t CREADER::dwInitEC(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};
    char tempdata[1024]{};

    char cInfo[1024]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwInitEC", "");
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "00A404000E315041592E5359532E4444463031");
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGIec9102_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwLastStroeData(DGIec0101_);
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwSecureStroeData(char *DGI) {
    uint32_t dwRet;
    uint8_t pbSendBuf[1024]{}, pbRecvBuf[1024]{};
    uint8_t bSendBufLen = 0, bLen = 0;
    uint8_t pbTemp[1024]{};
    uint32_t dwTempLen = 0;
    uint16_t wTemp = 0;

    wTemp = ((P1P2_ >> 8) & 0x00FF) + ((P1P2_ << 8) & 0xFF00);
    dwTempLen = strlen(DGI) / 2;
    HexUtil_HexToBytes(pbTemp, DGI, dwTempLen * 2);

    memcpy(pbSendBuf, "\x80\xE2\x0\x0\x0", 5);
    memcpy(&pbSendBuf[2], &wTemp, 2);
    pbSendBuf[2] = 0x60;
    pbSendBuf[4] = (uint8_t) dwTempLen;
    memcpy(&pbSendBuf[5], pbTemp, dwTempLen);

    HexUtil_BytesToHex((char *) pbTemp, pbSendBuf, dwTempLen + 5);
    dwRet = dwAPDU((char *) pbTemp, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2_++;

    return dwRet;
}

uint32_t CREADER::dwInitQC(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};
    char tempdata[1024]{};

    char cInfo[1024]{};
    char szTemp1[512]{}, szTemp2[512]{}, szTemp3[512]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwInitQC", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "00A404000E325041592E5359532E4444463031");
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    memset(szTemp1, 0, sizeof(szTemp1));
    memset(szTemp2, 0, sizeof(szTemp2));
    memset(szTemp3, 0, sizeof(szTemp3));
    strcpy_s(szTemp3, sizeof(szTemp3),
             "61194F08A000000632010106500A4D4F545F545F4341534887010261174F08A00000063201010550084D4F545F545F4550870103");

    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s", Tag4F_, Tag50_, Tag87_).c_str());
    strcat_s(szTemp1, sizeof(szTemp1), szTemp3);

    if (ChipType_ == FM_JAVA_CARD || ChipType_ == FM_JAVA_9318_CARD) {
        DGI(DGIq9102_, sizeof(DGIq9102_), "9102", "%s", szTemp1);
    } else {
        strcpy_s(szTemp2, sizeof(szTemp2), TLV(0xBF0C, "%s", szTemp1).c_str());

        memset(szTemp1, 0, sizeof(szTemp1));
        strcpy_s(szTemp1, sizeof(szTemp1), TLV(0xA5, "%s", szTemp2).c_str());
        DGI(DGIq9102_, sizeof(DGIq9102_), "9102", "%s", szTemp1);
    }

    dwRet = dwLastStroeData(DGIq9102_);

    return dwRet;
}

uint32_t CREADER::dwInitDC(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};

    char cInfo[1024]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwInitDC", "");
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02x%s", strlen(Tag4F_) / 2 - 2, Tag4F_ + 4);
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwGetSecureDGI();

    dwRet = dwStroeData(DGI0101_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0102_);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI0201_) > 6) {
        dwRet = dwStroeData(DGI0201_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0202_) > 6) {
        dwRet = dwStroeData(DGI0202_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0203_) > 6) {
        dwRet = dwStroeData(DGI0203_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0204_) > 6) {
        dwRet = dwStroeData(DGI0204_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0205_) > 6) {
        dwRet = dwStroeData(DGI0205_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0206_) > 6) {
        dwRet = dwStroeData(DGI0206_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0208_) > 6) {
        dwRet = dwStroeData(DGI0208_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0301_) > 6) {
        dwRet = dwStroeData(DGI0301_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0302_) > 6) {
        dwRet = dwStroeData(DGI0302_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0303_) > 6) {
        dwRet = dwStroeData(DGI0303_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0304_) > 6) {
        dwRet = dwStroeData(DGI0304_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0305_) > 6) {
        dwRet = dwStroeData(DGI0305_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0306_) > 6) {
        dwRet = dwStroeData(DGI0306_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0307_) > 6) {
        dwRet = dwStroeData(DGI0307_);
        if (dwRet != 0x0)
            return dwRet;
    }
    dwRet = dwStroeData(DGI0401_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0402_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0403_);
    if (dwRet != 0x0)
        return dwRet;

    // dwRet = dwStroeData(DGI0404_);
    // if (dwRet != 0x0)	return dwRet;

    dwRet = dwStroeData(DGI0405_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0406_);
    if (dwRet != 0x0)
        return dwRet;

    // dwRet = dwStroeData(DGI0407_);
    // if (dwRet != 0x0)	return dwRet;

    dwRet = dwStroeData(DGI0408_);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI0501_) > 6) {
        dwRet = dwStroeData(DGI0501_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0502_) > 6) {
        dwRet = dwStroeData(DGI0502_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0503_) > 6) {
        dwRet = dwStroeData(DGI0503_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0504_) > 6) {
        dwRet = dwStroeData(DGI0504_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0505_) > 6) {
        dwRet = dwStroeData(DGI0505_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0506_) > 6) {
        dwRet = dwStroeData(DGI0506_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0507_) > 6) {
        dwRet = dwStroeData(DGI0507_);
        if (dwRet != 0x0)
            return dwRet;
    }

    dwRet = dwStroeData(DGI0D01_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0E01_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103_);
    if (dwRet != 0x0)
        return dwRet;
    dwRet = dwStroeData(DGI9102_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9104_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9200_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8201_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8202_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8203_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8204_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8205_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8000_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9000_);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI8010_) > 16) {
        dwRet = dwSecureStroeData(DGI8010_);
        if (dwRet != 0x0)
            return dwRet;

        dwRet = dwStroeData(DGI9010_);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGIA001_) > 6) {
        dwRet = dwStroeData(DGIA001_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI8020_) > 6) {
        dwRet = dwSecureStroeData(DGI8020_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI9020_) > 6) {
        dwRet = dwStroeData(DGI9020_);
        if (dwRet != 0x0)
            return dwRet;
    }
    dwRet = dwStroeData(DGI9301_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9303_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9307_);
    if (dwRet != 0x0)
        return dwRet;

    DGI8100_[1] = 0x36;
    DGI8100_[2] = 0x30;
    DGI8100_[3] = 0x31;
    dwRet = dwSecureStroeData(DGI8100_);
    if (dwRet != 0x0)
        return dwRet;

    // 	DGI8030[1] = 0x30;
    // 	DGI8030[2] = 0x30;
    // 	DGI8030[3] = 0x33;
    // 	dwRet = dwSecureStroeData(DGI8030);
    // 	if (dwRet != 0x0)	return dwRet;
    //
    // 	DGI9030[1] = 0x30;
    // 	DGI9030[2] = 0x30;
    // 	DGI9030[3] = 0x33;
    // 	dwRet = dwStroeData(DGI9030);
    // 	if (dwRet != 0x0)	return dwRet;

    dwRet = dwLastStroeData(DGI9300_);
    if (dwRet != 0x0)
        return dwRet;
    return dwRet;
}

uint32_t CREADER::dwSetCPLC(uint8_t bSafeLevel, char *bcplc) {
    uint32_t dwRet = 0;
    char pbSendBuf[300]{};
    char pbRecvBuf[400]{};
    char cInfo[512]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwSetCPLC", "");
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "00A4040008A000000003000000");

    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0) {
        sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "00A4040000");
        dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
        if (dwRet != 0x0)
            return dwRet;
    }
    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    memset(pbRecvBuf, 0, sizeof(pbRecvBuf));
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "84F2800008A000000003000000");

    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    if (memcmp(&pbRecvBuf[18], "01", 2) == 0) {
        dwRet = dwAuthention(bSafeLevel);
        if (dwRet != 0x0)
            return dwRet;

        sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "84F0800708");
        dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
        if (dwRet != 0x0)
            return dwRet;

        sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "84F0800F08");
        dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
        if (dwRet != 0x0)
            return dwRet;
    } else if (memcmp(&pbSendBuf[18], "07", 2) == 0) {
        dwRet = dwAuthention(bSafeLevel);
        if (dwRet != 0x0)
            return dwRet;

        // 80F0 800F 08 A000000003000000
        sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "84F0800F08");
        dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
        if (dwRet != 0x0)
            return dwRet;
    }

    return dwRet;
}

uint32_t CREADER::dwAuthention_KMU(uint8_t bSafeLevel) {
    uint32_t dwRet, dwTempLen = 0;
    uint8_t pbSendBuf[1024]{}, pbRecvBuf[1024]{};
    int32_t bSendBufLen = 0;
    uint8_t pbKeyData[24]{}, pbSequenceCounter[24]{};
    uint8_t pbCardChallenge[40]{}, pbCardCryto[48]{};
    uint8_t pbTermChallenge[48]{}, pbTemp[1024]{};
    uint8_t pbInit[40]{};
    uint8_t pbKMUKey[64]{};
    char szTemp[1024]{}, szTemp1[1024]{}, szKeyType = '0';
    uint8_t pbKmcKey[40]{};
    char szResp[1024]{};
    uint8_t tempapdu[1024];

    char cInfo[512]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwAuthention_KMU", "");
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    HexUtil_HexToBytes(pbKmcKey, CARD_KEY_, 32);

    memset(InitVec_, 0, 8);
    P1P2_ = 0;

    memcpy(pbTermChallenge, "\x20\x21\x22\x23\x24\x25\x26\x27", 8);

    memcpy(pbSendBuf, "\x80\x50\x01\x0\x8", 5);
    memcpy(pbSendBuf + 5, pbTermChallenge, 8);
    bSendBufLen = 13;

    dwTempLen = bSendBufLen;
    memset(tempapdu, 0, sizeof(tempapdu));
    HexUtil_BytesToHex((char *) tempapdu, pbSendBuf, dwTempLen);
    dwRet = CardCommand((char *) tempapdu, szResp, sizeof(szResp));
    if (dwRet != 0x0)
        return dwRet;
    HexUtil_HexToBytes(pbSendBuf, szResp, strlen(szResp));

    memcpy(pbKeyData, pbSendBuf, 10);
    AlgSCP_ = pbSendBuf[11];
    memcpy(pbCardChallenge, &pbSendBuf[12], 8);
    memcpy(pbCardCryto, &pbSendBuf[20], 8);

    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(KeyData_, sizeof(KeyData_), szTemp);
    // enc子密钥和过程密钥

    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, CardKeyEnc_);

    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);
    // mac子密钥
    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, CardKeyMac_);

    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);
    // dek子密钥
    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, CardKeyDek_);

    if (AlgSCP_ == 1) {
        memcpy(pbSendBuf, pbCardChallenge + 4, 4);
        memcpy(pbSendBuf + 4, pbTermChallenge, 4);
        memcpy(pbSendBuf + 8, pbCardChallenge, 4);
        memcpy(pbSendBuf + 12, pbTermChallenge + 4, 4);
        TriDesEncrypt(CardKeyEnc_, pbSendBuf, 16, CardKeyEncSk_);
        TriDesEncrypt(CardKeyMac_, pbSendBuf, 16, CardKeyMacSk_);
        memcpy(CardKeyDekSk_, CardKeyDek_, 16);
    } else if (AlgSCP_ == 2) {
        memset(pbSendBuf, 0, 16);
        memcpy(pbSendBuf, "\x01\x82", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(CardKeyEnc_, pbInit, pbSendBuf, 16, CardKeyEncSk_);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x01", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(CardKeyMac_, pbInit, pbSendBuf, 16, CardKeyMacSk_);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x81", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(CardKeyDek_, pbInit, pbSendBuf, 16, CardKeyDekSk_);
    }

    // verify cardcryto
    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbTermChallenge, 8);
    memcpy(pbSendBuf + 8, pbCardChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
    TriDesEncryptCBC(CardKeyEncSk_, pbInit, pbSendBuf, 24, pbRecvBuf);
    if (memcmp(&pbRecvBuf[16], pbCardCryto, 8) != 0)
        return 2;

    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbCardChallenge, 8);
    memcpy(pbSendBuf + 8, pbTermChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
    TriDesEncryptCBC(CardKeyEncSk_, pbInit, pbSendBuf, 24, pbRecvBuf);

    memcpy(pbSendBuf, "\x84\x82\x0\x0\x10", 5);
    pbSendBuf[2] = bSafeLevel;
    memcpy(pbSendBuf + 5, &pbRecvBuf[16], 8);

    memcpy(pbTemp, pbSendBuf, 13);
    memcpy(pbTemp + 13, "\x80\x0\x0", 3);
    iMacCBC(CardKeyMacSk_, AlgSCP_, pbTemp, 13, InitVec_, pbRecvBuf);

    memcpy(InitVec_, pbRecvBuf, 8);

    memcpy(pbSendBuf + 13, InitVec_, 8);

    bSendBufLen = 21;

    dwTempLen = bSendBufLen;
    memset(tempapdu, 0, sizeof(tempapdu));
    HexUtil_BytesToHex((char *) tempapdu, pbSendBuf, dwTempLen);
    dwRet = CardCommand((char *) tempapdu, szResp, sizeof(szResp));

    Safe_ = bSafeLevel;
    return dwRet;
}

uint32_t CREADER::dwChangeKey_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint8_t bSendBufLen = 0;
    char szKeyType = 0;
    uint8_t pbKMUKey[100]{};
    uint8_t pbCardKey[100]{};
    uint8_t pbKeyData[100]{};
    uint8_t pbCkv[40]{};
    uint8_t pbInit[40]{};
    uint8_t pbSendBuf[1024]{};
    uint8_t pbRecvBuf[1024]{};
    char szTempcipher[1024]{};
    char szTempchk[1024]{};
    char szKmuCipher[1024]{};
    char szTemp[1024]{};
    char szPutKeyBuf[1024]{};

    char cInfo[1024]{};
    uint8_t pbTermChallenge[512]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwChangeKey_JAVA", "");
    fnWriteLog_(ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, cInfo, ErrTxt_);

    strcpy_s((char *) pbSendBuf, sizeof(pbSendBuf), "00A4040008A000000003000000");

    dwRet = CardCommand((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0) {
        sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "%s", "00A4040000");
        dwRet = CardCommand((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
        if (dwRet != 0x0)
            return dwRet;
    }
    memcpy(pbTermChallenge, "\x20\x21\x22\x23\x24\x25\x26\x27", 8);
    strcpy_s((char *) pbSendBuf, sizeof(pbSendBuf), "80500000082021222324252627");
    dwRet = CardCommand((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    memset(pbSendBuf, 0, sizeof(pbSendBuf));
    HexUtil_HexToBytes(pbSendBuf, (const char *) pbRecvBuf, strlen((char *) pbRecvBuf));
    memcpy(pbKeyData, pbSendBuf, 10);

    dwRet = dwAuthention_KMU(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    HexUtil_HexToBytes(pbKMUKey, "404142434445464748494A4B4C4D4E4F", 32);
    // enc子密钥
    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(KeyData_, sizeof(KeyData_), szTemp);
    HexUtil_HexToBytes((uint8_t *) pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKMUKey, (uint8_t *) pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbKMUKey, pbInit, 8, pbCkv);
    HexUtil_BytesToHex(szTempchk, pbCkv, 3);

    TriDesEncrypt(CardKeyDekSk_, pbKMUKey, 16, (uint8_t *) pbSendBuf);
    HexUtil_BytesToHex(szKmuCipher, (uint8_t *) pbSendBuf, 16);

    strcpy_s(szPutKeyBuf, sizeof(szPutKeyBuf), "018010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // mac子密钥
    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);
    HexUtil_HexToBytes((uint8_t *) pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKMUKey, (uint8_t *) pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbKMUKey, pbInit, 8, pbCkv);
    HexUtil_BytesToHex(szTempchk, pbCkv, 3);

    TriDesEncrypt(CardKeyDekSk_, pbKMUKey, 16, pbSendBuf);
    HexUtil_BytesToHex(szKmuCipher, pbSendBuf, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // dek子密钥
    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);
    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbKMUKey, pbInit, 8, pbCkv);
    HexUtil_BytesToHex(szTempchk, pbCkv, 3);

    TriDesEncrypt(CardKeyDekSk_, pbKMUKey, 16, pbSendBuf);
    HexUtil_BytesToHex(szKmuCipher, pbSendBuf, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);
    //
    // 	memcpy(pbSendBuf, "\x80\xD8\x1\x81\x43", 5);
    // 	bSendBufLen = strlen(szPutKeyBuf) / 2;
    // 	pbSendBuf[4] = bSendBufLen;


    memset(pbSendBuf, 0, sizeof(pbSendBuf));

    sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "80D80181%02x%s", strlen(szPutKeyBuf) / 2, szPutKeyBuf);

    dwRet = dwAPDU((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2_++;

    return dwRet;
}

uint32_t CREADER::dwPutKey(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint8_t bSendBufLen = 0;
    uint8_t pbCardKey[1024]{};
    uint8_t pbKMUKey[1024]{};
    uint8_t pbCkv[1024]{};
    uint8_t pbInit[1024]{};
    uint8_t pbKeyData[1024]{};

    char szKeyType = 0;

    uint8_t pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};
    char szTempcipher[1024]{};
    char szTempchk[1024]{};
    char szKmuCipher[1024]{};
    char szTemp[1024]{};
    char szPutKeyBuf[1024]{};

    char cInfo[1024]{};
    uint8_t pbTermChallenge[512]{};
    sprintf_s((char *) cInfo, sizeof(cInfo), "dwPutKey", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    strcpy_s((char *) pbSendBuf, sizeof(pbSendBuf), "00A4040008A000000003000000");

    dwRet = CardCommand((char *) pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0) {
        sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "%s", "00A4040000");
        dwRet = CardCommand((char *) pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
        if (dwRet != 0x0)
            return dwRet;
    }

    memcpy(pbTermChallenge, "\x20\x21\x22\x23\x24\x25\x26\x27", 8);
    strcpy_s((char *) pbSendBuf, sizeof(pbSendBuf), "80500100082021222324252627");
    dwRet = CardCommand((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    memset(pbSendBuf, 0, sizeof(pbSendBuf));
    HexUtil_HexToBytes(pbSendBuf, pbRecvBuf, strlen((char *) pbRecvBuf));
    memcpy(pbKeyData, pbSendBuf, 10);

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    HexUtil_HexToBytes(pbKMUKey, CARD_KEY_, 32);

    // enc子密钥
    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(KeyData_, sizeof(KeyData_), szTemp);
    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbCardKey, pbInit, 8, pbCkv);
    HexUtil_BytesToHex(szTempchk, pbCkv, 3);

    TriDesEncrypt(CardKeyDekSk_, pbCardKey, 16, pbSendBuf);
    HexUtil_BytesToHex(szKmuCipher, pbSendBuf, 16);

    strcpy_s(szPutKeyBuf, sizeof(szPutKeyBuf), "018010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // mac子密钥
    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);
    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbCardKey, pbInit, 8, pbCkv);
    HexUtil_BytesToHex(szTempchk, pbCkv, 3);

    TriDesEncrypt(CardKeyDekSk_, pbCardKey, 16, pbSendBuf);
    HexUtil_BytesToHex(szKmuCipher, pbSendBuf, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // dek子密钥
    memset(KeyData_, 0, sizeof(KeyData_));
    HexUtil_BytesToHex(szTemp, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    HexUtil_BytesToHex(szTemp + 16, pbKeyData + 4, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(KeyData_, sizeof(KeyData_), szTemp);
    HexUtil_HexToBytes(pbSendBuf, szTemp, 32);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbCardKey, pbInit, 8, pbCkv);
    HexUtil_BytesToHex(szTempchk, pbCkv, 3);

    TriDesEncrypt(CardKeyDekSk_, pbCardKey, 16, pbSendBuf);
    HexUtil_BytesToHex(szKmuCipher, pbSendBuf, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    memset(pbSendBuf, 0, sizeof(pbSendBuf));

    sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "80D80181%02x%s", strlen(szPutKeyBuf) / 2, szPutKeyBuf);

    dwRet = dwAPDU((char *) pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2_++;

    return dwRet;
}
