#include <cstdint>
#include <cstdio>
// READER.cpp: implementation of the CREADER class.
#include "READER.h"
#include "CardCrypto.h"
#include "CDefineFile.h"
#include "CCommFuntion.h"
#include "symmetry/sm4.h"
// Construction/Destruction

CREADER::CREADER() {
    asc_hex_u(pbMkenc, pbCardKeyEnc, 16);
    asc_hex_u(pbMkmac, pbCardKeyMac, 16);
    asc_hex_u(pbMkdek, pbCardKeyDek, 16);

    if (GetModuleFileNameA(GetCurrentModule(), szHsmFile, sizeof(szHsmFile))) {
        *strrchr(szHsmFile, '\\') = '\0';
        strcat_s(szHsmFile, sizeof(szHsmFile), szHsmName);
    } else {
        char cErrTxt[64]{"获取当前制卡库路径失败！"};
        char cModuleName[32]{"CREADER::CREADER():"};
        char cErrInfo[512]{};
        if (fnWriteLogType) fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 1, cErrTxt, cErrInfo);
    }
}

CREADER &CREADER::Instance() {
    //静态全局
    static CREADER instance;
    static bool firstCall = true;
    //第1次实例 构造CREADER 非第1次 清空+原地构造
    if (firstCall) firstCall = false;
    else instance.ResetData();
    return instance;
}

void CREADER::ResetData() {
    // 先析构清理资源，再在原地址重新构造，不分配或释放对象内存。
    this->~CREADER();
    // C++ 的 定位 new（placement new）：在指定地址构造对象，不分配新的内存。
    ::new(static_cast<void *>(this)) CREADER();
}

CREADER::~CREADER() {
    if (iConnectType != 0) {
        if (iSockId > 0) m_hsm.dwHsmDisconnect();
        iSockId = 0;
    }
}

uint32_t CREADER::CardCommand(const char *pbCmd, char *pbResp, size_t respSize) {
    char cErrInfo[1024]{};
    char cErrTxt[1024]{};
    char resp[1024]{};

    char cOutData[1024]{};

    int32_t iInLen = 0x00;
    int32_t iOutLen = 0x00;

    uint32_t iRetCode = 0;

    _snprintf_s(cErrTxt, sizeof(cErrTxt), _TRUNCATE, "SendApdu:[%s]", pbCmd);
    fnWriteLogType(m_nChannelHandle, APDUCMD_LEVEL, cModuleName, iRetCode, cErrTxt, cErrInfo);

    iInLen = strlen(pbCmd);

    iRetCode = fnCardCommand(cWorkData, m_nChannelHandle, iInLen, pbCmd, &iOutLen, cOutData, cErrTxt);
    cOutData[sizeof(cOutData) - 1] = '\0';
    if (iRetCode != EXEC_SUCCESS) {
        _snprintf_s(cErrTxt, sizeof(cErrTxt), _TRUNCATE, "%s", pbCmd);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

        sprintf_s(cErrTxt, sizeof(cErrTxt), "%s", cOutData);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
        return iRetCode;
    }
    if (iOutLen < 4 || static_cast<size_t>(iOutLen) >= sizeof(cOutData)) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "APDU command Resp Data Status Exception!", pbCmd);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, iRetCode, cErrTxt, cErrInfo);

        _snprintf_s(cErrTxt, sizeof(cErrTxt), _TRUNCATE, "Output data is [%s]", cOutData);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, iRetCode, cErrTxt, cErrInfo);

        sprintf_s(cErrTxt, sizeof(cErrTxt), "Execute reader [No %03d] APDU command Exception!", m_nChannelHandle);
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 2, cErrTxt, cErrInfo);

        return 2;
    }

    _snprintf_s(cErrTxt, sizeof(cErrTxt), _TRUNCATE, "Output data is [%s]", cOutData);
    fnWriteLogType(m_nChannelHandle, APDUCMD_LEVEL, cModuleName, iRetCode, cErrTxt, cErrInfo);

    if (_strnicmp(pbCmd, "RESET", 5) != 0) {
        char cardStatus[1024]{};
        uint8_t icWrite[1024]{};
        uint32_t status = 0;

        asc_hex_u(reinterpret_cast<const uint8_t *>(&cOutData[iOutLen - 4]), icWrite, 2);

        cardStatus[0] = icWrite[1];
        cardStatus[1] = icWrite[0];
        memcpy(&status, &cardStatus, 2);

        if (status == 0x9000) {
            iRetCode = 0;
        } else if ((status & 0xFF00) == 0X6100) {
            sprintf_s(cErrTxt, sizeof(cErrTxt), "APDU command [%s] execute success!", pbCmd);
            fnWriteLogType(m_nChannelHandle, APDUCMD_LEVEL, cModuleName, EXEC_SUCCESS, cErrTxt, cErrInfo);

            sprintf_s(cardStatus, sizeof(cardStatus), "00C00000%s", &cOutData[iOutLen - 2]);
            iRetCode = CardCommand(cardStatus, pbResp, respSize);
            return iRetCode;
        } else if ((status & 0xFF00) == 0X6C00) {
            sprintf_s(cErrTxt, sizeof(cErrTxt), "APDU command [%s] execute success!", pbCmd);
            fnWriteLogType(m_nChannelHandle, APDUCMD_LEVEL, cModuleName, EXEC_SUCCESS, cErrTxt, cErrInfo);

            sprintf_s(cardStatus, sizeof(cardStatus), "%s", pbCmd, "");
            cardStatus[8] = cOutData[iOutLen - 2];
            cardStatus[9] = cOutData[iOutLen - 1];
            iRetCode = CardCommand(cardStatus, pbResp, respSize);
            return iRetCode;
        } else {
            sprintf_s(cErrTxt, sizeof(cErrTxt), "APDU command [%s] status exception!", pbCmd);
            fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
            sprintf_s(cErrTxt, sizeof(cErrTxt), "%04X", status);
            fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);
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

    if (bIsAuth) {
        asc_hex_u((uint8_t *) pbCmd, pbSendBuf, strlen(pbCmd) / 2);
        pbSendBuf[0] |= 0x04;
        pbSendBuf[4] += 8;
        bSendBufLen = pbSendBuf[4] + 5;
        bLen = bSendBufLen - 8;
        memcpy(pbTemp, pbSendBuf, bLen);

        iMacCBC(pbCardKeyMacSk, bAlgSCP, pbTemp, bLen, pbInit, pbRecvBuf);

        memcpy(pbInitVec, pbRecvBuf, 8);
        memcpy(pbSendBuf + bSendBufLen - 8, pbInitVec, 8);
    } else {
        if (bSafe == 0) {
            asc_hex_u((uint8_t *) pbCmd, pbSendBuf, strlen(pbCmd) / 2);
            icmdlen = pbSendBuf[4];
            bSendBufLen = pbSendBuf[4] + 5;
        }

        if ((bSafe & 0x1) == 1) {
            asc_hex_u((uint8_t *) pbCmd, pbSendBuf, strlen(pbCmd) / 2);
            icmdlen = pbSendBuf[4];
            pbSendBuf[0] |= 0x04;
            pbSendBuf[4] += 8;
            bSendBufLen = pbSendBuf[4] + 5;

            bLen = bSendBufLen - 8;
            memcpy(pbTemp, pbInitVec, 8);
            memcpy(pbTemp + 8, pbSendBuf, bLen);

            iMacCBC(pbCardKeyMacSk, bAlgSCP, pbTemp, bLen + 8, pbInit, pbRecvBuf);

            memcpy(pbInitVec, pbRecvBuf, 8);
            memcpy(pbSendBuf + bSendBufLen - 8, pbInitVec, 8);
        }

        if ((bSafe & 0x3) == 3) {
            dwTempLen = strlen(pbCmd) / 2 - 5;
            if (bAlgSCP == 1) {
                pbSendBuf[0] = (uint8_t) dwTempLen;

                asc_hex_u((uint8_t *) &pbCmd[10], pbSendBuf + 1, dwTempLen);

                dwTempLen++;
                if (dwTempLen % 8 != 0) {
                    memcpy(pbSendBuf + dwTempLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8 - (dwTempLen % 8));
                    dwTempLen = dwTempLen + 8 - (dwTempLen % 8);
                }
            } else {
                asc_hex_u((uint8_t *) &pbCmd[10], pbSendBuf, dwTempLen);
                memcpy(pbSendBuf + dwTempLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8 - (dwTempLen % 8));
                dwTempLen = dwTempLen + 8 - (dwTempLen % 8);
            }
            memset(pbInit, 0, 16);
            TriDesEncryptCBC(pbCardKeyEncSk, 16, pbInit, pbSendBuf, dwTempLen, pbRecvBuf);
            memcpy(pbSendBuf, pbCmd, 5);
            pbSendBuf[0] |= 0x04;
            pbSendBuf[4] = (uint8_t) dwTempLen + 8;
            memcpy(pbSendBuf + 5, pbRecvBuf, dwTempLen);
            memcpy(pbSendBuf + 5 + dwTempLen, pbInitVec, 8);
            bSendBufLen = 5 + pbSendBuf[4];
        }
    }

    dwTempLen = bSendBufLen;
    uint8_t tempapdu[1024]{};
    hex_asc_u(pbSendBuf, tempapdu, dwTempLen);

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

    // 	if (strlen(Tag9F12)<=6)
    // 		strcpy_s(Tag9F12+4, sizeof(Tag9F12) - 4, Tag50+2);

    if (strlen(Tag9F53) <= 6)
        memset(Tag9F53, 0x0, sizeof(Tag9F53));

    if (strlen(Tag9F54) <= 6)
        memset(Tag9F54, 0x0, sizeof(Tag9F54));

    if (strlen(Tag9F58) <= 6)
        memset(Tag9F58, 0x0, sizeof(Tag9F58));

    if (strlen(Tag9F59) <= 6)
        memset(Tag9F59, 0x0, sizeof(Tag9F59));

    if (strlen(Tag9F5C) <= 6)
        memset(Tag9F5C, 0x0, sizeof(Tag9F5C));

    if (strlen(Tag9F67) <= 6)
        memset(Tag9F67, 0x0, sizeof(Tag9F67));

    if (strlen(Tag9F68) <= 0)
        memset(Tag9F68, 0x0, sizeof(Tag9F68));

    if (strlen(Tag9F6B) <= 6)
        memset(Tag9F6B, 0x0, sizeof(Tag9F6B));

    if (strlen(Tag9F6D) <= 6)
        memset(Tag9F6D, 0x0, sizeof(Tag9F6D));

    if (strlen(Tag9F72) <= 6)
        memset(Tag9F72, 0x0, sizeof(Tag9F72));

    if (strlen(Tag9F73) <= 6)
        memset(Tag9F73, 0x0, sizeof(Tag9F73));

    if (strlen(Tag9F75) <= 6)
        memset(Tag9F75, 0x0, sizeof(Tag9F75));

    if (strlen(Tag9F51) <= 6)
        memset(Tag9F51, 0x0, sizeof(Tag9F51));

    if (strlen(Tag9F52) <= 6)
        memset(Tag9F52, 0x0, sizeof(Tag9F52));

    if (strlen(Tag9F56) <= 6)
        memset(Tag9F56, 0x0, sizeof(Tag9F56));

    if (strlen(Tag9F57) <= 6)
        memset(Tag9F57, 0x0, sizeof(Tag9F57));

    if (strlen(Tag9F6C) <= 6)
        memset(Tag9F6C, 0x0, sizeof(Tag9F6C));

    if (strlen(Tag9F76) <= 6)
        memset(Tag9F76, 0x0, sizeof(Tag9F76));

    if (strlen(Tag92) <= 6)
        memset(Tag92, 0x0, sizeof(Tag92));

    strcpy_s(DCTag94, sizeof(DCTag94), "940C080102001001030118010400");
    strcpy_s(ECTag94, sizeof(ECTag94), "941008010200180104002001030120070700");
    strcpy_s(QTag94, sizeof(QTag94), "941018010100180304002801030128070700");

    strcpy_s(DCTagS94, sizeof(DCTagS94), "941008010200100406011801020018050500");
    strcpy_s(ECTagS94, sizeof(ECTagS94), "941008010200180102001805050020040701");
    strcpy_s(QTagS94, sizeof(QTagS94), "940C180101001805050028040701");

    DGI(DGI9200, sizeof(DGI9200), "9200", "%s", Tag9F10);

    DGI(DGI9201, sizeof(DGI9201), "9201", "%s", TagS9F10);

    DGI(DGI9104, sizeof(DGI9104), "9104", "%s%s", Tag82, DCTag94);

    DGI(DGI9105, sizeof(DGI9105), "9105", "%s%s", Tag82, DCTagS94);

    DGI(DGI9203, sizeof(DGI9203), "9203", "%s%s", ECTag82, ECTag94);

    DGI(DGI9207, sizeof(DGI9207), "9207", "%s%s%s", QTag82, QTag94, QTag9F10);

    DGI(DGI9303, sizeof(DGI9303), "9303", "%s%s", ECTag82, ECTagS94);

    DGI(DGI9307, sizeof(DGI9307), "9307", "%s%s%s", QTag82, QTagS94, QTagS9F10);

    DGI(DGI9211, sizeof(DGI9211), "9211", "%s", QTagS9F10); // FM 专用

    memset(szTemp, 0, sizeof(szTemp));
    strcpy_s(TagBF0C, sizeof(TagBF0C), TLV(0xBF0C, "%s%s", Tag9F4D, TagDF4D).c_str());
    strcpy_s(szTemp, sizeof(szTemp), TLV(0xA5, "%s%s%s%s%s", Tag50, Tag87, ECTag9F38, Tag5F2D, TagBF0C).c_str());
    DGI(DGI9102, sizeof(DGI9102), "9102", "%s", szTemp);

    memset(szTemp, 0, sizeof(szTemp));
    memset(TagBF0C, 0, sizeof(TagBF0C));
    strcpy_s(TagBF0C, sizeof(TagBF0C), TLV(0xBF0C, "%s", TagDF61).c_str());
    strcpy_s(szTemp, sizeof(szTemp), TLV(0xA5, "%s%s%s%s%s", Tag50, Tag87, qTag9F38, Tag5F2D, TagBF0C).c_str());
    DGI(DGI9103, sizeof(DGI9103), "9103", "%s", szTemp);

    memset(szTemp1, 0, sizeof(szTemp1));
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0xA5, "%s%s%s", Tag88, Tag5F2D, Tag9F11).c_str());
    DGI(DGIec9102, sizeof(DGIec9102), "9102", "%s", szTemp1);

    memset(szTemp1, 0, sizeof(szTemp1));
    memset(szTemp2, 0, sizeof(szTemp2));
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s%s", Tag4F, Tag50, Tag9F12, Tag87).c_str());
    strcpy_s(szTemp2, sizeof(szTemp2), TLV(0x70, "%s", szTemp1).c_str());
    DGI(DGIec0101, sizeof(DGIec0101), "0101", "%s", szTemp2);

    memset(szTemp1, 0, sizeof(szTemp1));
    memset(szTemp2, 0, sizeof(szTemp2));
    memset(szTemp, 0, sizeof(szTemp));
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s", Tag4F, Tag50, Tag87).c_str());
    strcpy_s(szTemp2, sizeof(szTemp2), TLV(0xBF0C, "%s", szTemp1).c_str());
    strcpy_s(szTemp, sizeof(szTemp), TLV(0xA5, "%s", szTemp2).c_str());
    DGI(DGIq9102, sizeof(DGIq9102), "9102", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", Tag57, Tag9F1F).c_str());
    DGI(DGI0101, sizeof(DGI0101), "0101", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag5F20).c_str());
    DGI(DGI0102, sizeof(DGI0102), "0102", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24, Tag5F25, Tag5A, Tag5F34, Tag9F07, Tag8E, Tag9F0D,
                                         Tag9F0E, Tag9F0F, Tag5F28, Tag9F08, Tag9F4A, Tag8C, Tag8D)
             .c_str());
    DGI(DGI0201, sizeof(DGI0201), "0201", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63).c_str());
    DGI(DGI0202, sizeof(DGI0202), "0202", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", DCTag9F46, Tag9F47, Tag9F48).c_str());
    DGI(DGI0203, sizeof(DGI0203), "0203", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24, Tag5F25, Tag5A, Tag5F34, Tag9F07, Tag8E, Tag9F0D,
                                         Tag9F0E, Tag9F0F, Tag5F28, Tag9F08, Tag9F4A, Tag8C, Tag8D)
             .c_str());
    DGI(DGI0204, sizeof(DGI0204), "0204", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63).c_str());
    DGI(DGI0205, sizeof(DGI0205), "0205", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", DCTagS9F46).c_str());
    DGI(DGI0206, sizeof(DGI0206), "0206", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", Tag5F30, Tag9F42, Tag9F49).c_str());
    DGI(DGI0301, sizeof(DGI0301), "0301", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", Tag9F14, Tag9F23).c_str());
    DGI(DGI0302, sizeof(DGI0302), "0302", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag90).c_str());
    DGI(DGI0303, sizeof(DGI0303), "0303", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", Tag9F32, Tag92, Tag8F).c_str());
    DGI(DGI0304, sizeof(DGI0304), "0304", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", TagS8F, TagS90).c_str());
    DGI(DGI0305, sizeof(DGI0305), "0305", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24, Tag5F25, Tag5A, Tag5F34, Tag9F07, qTag8E,
                                         qTag9F0D, qTag9F0E, qTag9F0F, Tag5F28, Tag9F08, Tag9F4A, Tag8C, Tag8D)
             .c_str());
    DGI(DGI0401, sizeof(DGI0401), "0401", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63).c_str());
    DGI(DGI0402, sizeof(DGI0402), "0402", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", ECTag9F46, Tag9F47, Tag9F48).c_str());
    DGI(DGI0403, sizeof(DGI0403), "0403", "%s", szTemp);

    // X003|61|5F24,5F25,5A,5F34,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A,8C,8D
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag5F24, Tag5F25, Tag5A, Tag5F34, Tag9F07, qTag8E,
                                         qTag9F0D, qTag9F0E, qTag9F0F, Tag5F28, Tag9F08, Tag9F4A, Tag8C, Tag8D)
             .c_str());
    DGI(DGI0404, sizeof(DGI0404), "0404", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63).c_str());
    DGI(DGI0405, sizeof(DGI0405), "0405", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", ECTagS9F46).c_str());
    DGI(DGI0406, sizeof(DGI0406), "0406", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F74).c_str());
    DGI(DGI0407, sizeof(DGI0407), "0407", "%s", szTemp);

    // X003|50|5F24,5F25,5A,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s", Tag5F24, Tag5F25, Tag5A, Tag9F07, qTag8E, qTag9F0D, qTag9F0E,
                                         qTag9F0F, Tag5F28, Tag9F08, Tag9F4A)
             .c_str());
    DGI(DGI0501, sizeof(DGI0501), "0501", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63).c_str());
    DGI(DGI0502, sizeof(DGI0502), "0502", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s", QTag9F46, Tag9F47, Tag9F48).c_str());
    DGI(DGI0503, sizeof(DGI0503), "0503", "%s", szTemp);

    // X003|50|5F24,5F25,5A,9F07,8E,9F0D,9F0E,9F0F,5F28,9F08,9F4A
    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s%s%s%s%s%s%s%s%s%s", Tag5F24, Tag5F25, Tag5A, Tag9F07, qTag8E, qTag9F0D, qTag9F0E,
                                         qTag9F0F, Tag5F28, Tag9F08, Tag9F4A)
             .c_str());
    DGI(DGI0504, sizeof(DGI0504), "0504", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", Tag9F63).c_str());
    DGI(DGI0505, sizeof(DGI0505), "0505", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s", QTagS9F46).c_str());
    DGI(DGI0506, sizeof(DGI0506), "0506", "%s", szTemp);

    strcpy_s(szTemp, sizeof(szTemp), TLV(0x70, "%s%s", Tag9F74, Tag9F69).c_str());
    DGI(DGI0507, sizeof(DGI0507), "0507", "%s", szTemp);

    DGI(DGI0D01, sizeof(DGI0D01), "0D01", "%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s", Tag9F58, Tag9F59, Tag9F53, Tag9F72, Tag9F54, Tag9F75,
        Tag9F73, Tag9F5C, Tag9F77, Tag9F78, Tag9F79, Tag9F5D, Tag9F6D, Tag9F68, Tag9F6B, Tag9F6C, TagDF62, TagDF63);
    DGI(DGI0E01, sizeof(DGI0E01), "0E01", "%s%s%s%s%s%s%s%s%s%s%s%s", Tag9F4F, Tag9F51, Tag9F52, Tag9F56, Tag9F57, Tag9F76, Tag9F36,
        Tag57, Tag5F20, Tag5F34, TagDF4F, Tag9F63);

    // DGI(DGI0D01, sizeof(DGI0D01), "0D01",
    // "%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s",Tag9F58,Tag9F59,Tag9F53,Tag9F72,Tag9F54,Tag9F75,Tag9F5C,Tag9F77,Tag9F78,Tag9F79,Tag9F5D,Tag9F6D,Tag9F68,Tag9F6B,Tag9F6C,TagDF62,TagDF63);
    // DGI(DGI0E01, sizeof(DGI0E01), "0E01",
    // "%s%s%s%s%s%s%s%s%s%s%s%s",Tag9F4F,Tag9F51,Tag9F52,Tag9F56,Tag9F57,Tag9F36,Tag57,Tag5F20,Tag5F34,TagDF4F,Tag9F13,Tag9F63);

    sprintf_s(DGIA001, sizeof(DGIA001), "%s%02x%s", "A001", 0x54,
              "13010000FF000014010000FF000015010000FF000016010000FF000017010000FF000018010000FF000019010000FF00001A010000"
              "FF00001B010000FF00001C010000FF00001D010000FF00001E020000800A80");

    DGI(DGI8020, sizeof(DGI8020), "8020", "%s%s%s%s%s%s%s%s%s%s%s%s", Tag802013, Tag802014, Tag802015, Tag802016, Tag802017, Tag802018,
        Tag802019, Tag80201A, Tag80201B, Tag80201C, Tag80201D, Tag80201E);
    DGI(DGI9020, sizeof(DGI9020), "9020", "%s%s%s%s%s%s%s%s%s%s%s%s", Tag902013, Tag902014, Tag902015, Tag902016, Tag902017, Tag902018,
        Tag902019, Tag90201A, Tag90201B, Tag90201C, Tag90201D, Tag90201E);

    // 	asc_hex_u((uint8_t*)CARD_KEY_EXApp, pbSendBuf, 16);
    // 	TriDesEncrypt(pbSendBuf, pbInit, 8, pbTemp);
    // 	hex_asc_u(pbTemp, (uint8_t*)EMV_CKV_EXApp, 3);
    // 	DGI(DGI9020, sizeof(DGI9020), "9020", "%s%s%s%s%s%s%s%s%s%s%s%s",
    // EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp,EMV_CKV_EXApp);

    memset(DGI8401, 0, sizeof(DGI8401));
    memset(pbTemp, 0, 1024);
    memcpy(pbTemp, DCTagS9F46 + 48, 128);
    sprintf_s(DGI8401, sizeof(DGI8401), "%s%s", "840140", pbTemp);

    return true;
}

uint32_t CREADER::dwStroeData(const char *DGI) {
    uint32_t dwRet = 0;
    char pbSendBuf[2048]{};
    char pbRecvBuf[2048]{};
    char Temp_DGI[1024]{};
    uint32_t dwTempLen = 0;
    dwTempLen = strlen(DGI);
    if (bSafe != 0) {
        if (iChipType == DTJAVA_CARD || iChipType == DTJAVA_SB_CARD) {
            if (dwTempLen / 2 >= 0xF7) {
                memcpy(Temp_DGI, DGI, 0xF7 * 2);
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xF7%s", P1P2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
                else
                    return dwRet;

                memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
                memcpy(Temp_DGI, DGI + 0xF7 * 2, dwTempLen - 0xF7 * 2);
                int32_t data_len = dwTempLen - 0xF7 * 2;
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2, data_len / 2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
            } else {
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2, strlen(DGI) / 2, DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
            }
        } else if (iChipType == FM_JAVA_CARD || iChipType == FM_JAVA_9318_CARD) {
            if (dwTempLen / 2 >= 0xF7) {
                memcpy(Temp_DGI, DGI, 0xF7 * 2);
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xF7%s", P1P2, Temp_DGI);
                pbSendBuf[15] = 0x43;
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
                else
                    return dwRet;

                memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
                memset(pbSendBuf, 0x0, sizeof(pbSendBuf));

                memcpy(Temp_DGI, DGI, 4);
                memcpy(Temp_DGI + 4, "02", 2);
                memcpy(Temp_DGI + 6, DGI + 0xFF * 2, dwTempLen - 0xFF * 2);

                //		memcpy(Temp_DGI,DGI+0xF7*2,dwTempLen-0xF7*2);
                int32_t data_len = 10;

                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2, data_len / 2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
            } else {
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2, strlen(DGI) / 2, DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
            }
        } else // if (iChipType == HBJAVA_CARD)
        {
            if (dwTempLen / 2 >= 0xF0) {
                memcpy(Temp_DGI, DGI, 0xF0 * 2);
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xF0%s", P1P2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
                else
                    return dwRet;

                memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
                memcpy(Temp_DGI, DGI + 0xF0 * 2, dwTempLen - 0xF0 * 2);
                int32_t data_len = dwTempLen - 0xF0 * 2;
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2, data_len / 2, Temp_DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
            } else {
                sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2, strlen(DGI) / 2, DGI);
                dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
                if (dwRet == 0x0)
                    P1P2++;
            }
        }
    } else {
        if (dwTempLen / 2 >= 0xFF) {
            memcpy(Temp_DGI, DGI, 0xFF * 2);
            sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02xFF%s", P1P2, Temp_DGI);
            if (iChipType == FM_JAVA_CARD || iChipType == FM_JAVA_9318_CARD)
                pbSendBuf[15] = 0x43;

            dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
            if (dwRet == 0x0)
                P1P2++;
            else
                return dwRet;

            memset(Temp_DGI, 0x0, sizeof(Temp_DGI));
            memset(pbSendBuf, 0x0, sizeof(pbSendBuf));
            if (iChipType == FM_JAVA_CARD || iChipType == FM_JAVA_9318_CARD) {
                memcpy(Temp_DGI, DGI, 4);
                memcpy(Temp_DGI + 4, "02", 2);
                memcpy(Temp_DGI + 6, DGI + 0xFF * 2, dwTempLen - 0xFF * 2);
            } else
                memcpy(Temp_DGI, DGI + 0xFF * 2, dwTempLen - 0xFF * 2);
            int32_t data_len = 0;
            if (iChipType == FM_JAVA_CARD || iChipType == FM_JAVA_9318_CARD)
                data_len = 10;
            else
                data_len = dwTempLen - 0xFF * 2;
            sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02x%s", P1P2, data_len / 2, Temp_DGI);
            dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
            if (dwRet == 0x0)
                P1P2++;
        } else {
            sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E200%02x%02llx%s", P1P2, strlen(DGI) / 2, DGI);
            dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
            if (dwRet == 0x0)
                P1P2++;
        }
    }
    return dwRet;
}

uint32_t CREADER::dwLastStroeData(const char *DGI) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E280%02x%02llx%s", P1P2, strlen(DGI) / 2, DGI);

    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2 = 0;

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

int32_t CREADER::bApp01(uint8_t *pbData, uint16_t wLen) {
    uint32_t dwRet = 0;
    char szTag[10]{};
    char pbDataBuf[2048]{}, pbReDataBuf[2048]{};
    uint8_t pbTemp[1024]{}, pbTemp1[1024]{};
    uint8_t pbKey[20]{};
    uint8_t pbInitZero[10]{};
    char szWrite[200]{};

    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);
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
            if (iConnectType == 0) {
                asc_hex_u((uint8_t *) szTranKey, pbKey, 16);

                if (wLen > 0) // EF02为空
                {
                    if (memcmp(szTag, "EF02", 4) == 0)
                        TriDesDecrypt(pbKey, pbTemp, wLen - 4, pbTemp1);
                        // 					else if (memcmp(szTag, "0057", 4) == 0)
                        // 						TriDesDecrypt(pbKey, pbTemp, 80, pbTemp1);
                    else
                        TriDesDecrypt(pbKey, pbTemp, wLen, pbTemp1);
                    nDataLenIn = wLen;
                }
            } else {
                if (memcmp(szTag, "EF11", 4) == 0) {
                    return true;
                }

                if ((memcmp(szTag, "EF02", 4) == 0) && (wLen > 0))
                    nDataLenIn = wLen - 4;
                else
                    nDataLenIn = wLen;
                if (wLen > 8) {
                    char data1[2048]{};
                    char data2[2048]{};
                    int32_t m_nDataLenOut;

                    hex_asc_u((uint8_t *) pbTemp, (uint8_t *) data1, wLen);
                    strcpy_s(data2, sizeof(data2), data1);
                    _strupr_s(data2, sizeof(data2));
                    memset(data1, 0, sizeof(data1));

                    memset(pbTemp1, 0, sizeof(pbTemp1));

                    int32_t dwRet = m_hsm.iDecrypt_zek_Manu(data2, wLen * 2, (char *) data1, &m_nDataLenOut);
                    if (dwRet != 0) {
                        return 109;
                    }
                    asc_hex_u((uint8_t *) data1, (uint8_t *) pbTemp1, m_nDataLenOut);
                }
            }
        }
        if ((memcmp(szTag, "EF02", 4) == 0) && (wLen > 0)) {
            nDataLenIn = pbTemp1[11];
            nDataLenOut = 12;
            if ((nDataLenIn % 8) != 0) {
                nDataLenIn--;
                nDataLenOut++;
            }
            hex_asc_u(pbTemp1 + nDataLenOut, (uint8_t *) ICC_RSA_N, nDataLenIn);
            nDataLenOut += (nDataLenIn + 6);
            nDataLenIn = pbTemp1[nDataLenOut - 1];
            if ((nDataLenIn % 8) != 0) {
                nDataLenIn--;
                nDataLenOut++;
            }
            hex_asc_u(pbTemp1 + nDataLenOut, (uint8_t *) ICC_RSA_D, nDataLenIn);
            ErrLog(const_cast<char *>("ICC_RSA_N"), nullptr, 0);
            ErrLog(ICC_RSA_N, nullptr, 0);
        } else if (memcmp(szTag, "EF12", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) ICC_RSA_P, wLen);
            ErrLog(ICC_RSA_P, nullptr, 0);
        } else if (memcmp(szTag, "EF13", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) ICC_RSA_Q, wLen);
            ErrLog(ICC_RSA_Q, nullptr, 0);
        } else if (memcmp(szTag, "EF14", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) ICC_RSA_dp, wLen);
            ErrLog(ICC_RSA_dp, nullptr, 0);
        } else if (memcmp(szTag, "EF15", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) ICC_RSA_dq, wLen);
            ErrLog(ICC_RSA_dq, nullptr, 0);
        } else if (memcmp(szTag, "EF16", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) ICC_RSA_Qinv, wLen);
            ErrLog(ICC_RSA_Qinv, nullptr, 0);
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
            sprintf_s(Tag57, sizeof(Tag57), "%s%02x%s", "57", nLen / 2, szTemp1);
            ErrLog(Tag57, nullptr, 0);
        } else if (memcmp(szTag, "9F1F", 4) == 0) {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            hex_asc_u(pbTemp1, (uint8_t *) &pbDataBuf[2], wLen);
            strcat_s(Tag9F1F, sizeof(Tag9F1F), pbDataBuf);
        } else {
            if (wLen >= 0x80) {
                strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
                sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
                hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[4], wLen);
            } else {
                sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
                hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[2], wLen);
            }
            if (memcmp(szTag, "0090", 4) == 0) {
                strcpy_s(Tag90, sizeof(Tag90), "90");
                strcat_s(Tag90, sizeof(Tag90), pbDataBuf);
            } else if (memcmp(szTag, "0092", 4) == 0) {
                strcpy_s(Tag92, sizeof(Tag92), "92");
                strcat_s(Tag92, sizeof(Tag92), pbDataBuf);
            } else if (memcmp(szTag, "9F46", 4) == 0) {
                strcpy_s(DCTag9F46, sizeof(DCTag9F46), "9F46");
                strcat_s(DCTag9F46, sizeof(DCTag9F46), pbDataBuf);
            } else if (memcmp(szTag, "9F48", 4) == 0) {
                strcpy_s(Tag9F48, sizeof(Tag9F48), "9F48");
                strcat_s(Tag9F48, sizeof(Tag9F48), pbDataBuf);
            }
        }
    }
    // decipher
    else if ((memcmp(szTag, "EF04", 4) == 0) || (memcmp(szTag, "EF06", 4) == 0) || (memcmp(szTag, "EF08", 4) == 0) ||
             (memcmp(szTag, "EF10", 4) == 0)) {
        memcpy(pbTemp, pbData + 5, 16);
        if (iConnectType == 0) {
            asc_hex_u((uint8_t *) szTranKey, pbKey, 16);
            TriDesDecrypt(pbKey, pbTemp, 16, pbTemp1);
        } else {
            char data1[1024]{};
            char data2[1024]{};
            int32_t m_nDataLenOut;

            hex_asc_u((uint8_t *) pbTemp, (uint8_t *) data1, wLen);
            strcpy_s(data2, sizeof(data2), data1);
            _strupr_s(data2, sizeof(data2));
            memset(data1, 0, sizeof(data1));

            memset(pbTemp1, 0, sizeof(pbTemp1));

            int32_t dwRet = m_hsm.iDecrypt_zek_Manu(data2, wLen * 2, (char *) data1, &m_nDataLenOut);
            if (dwRet != 0) {
                return 109;
            }

            asc_hex_u((uint8_t *) data1, pbTemp1, m_nDataLenOut);
        }

        if (memcmp(szTag, "EF04", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) EMV_UDK, 16);
            ErrLog(EMV_UDK, nullptr, 0);
        } else if (memcmp(szTag, "EF06", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) EMV_UDK_enc, 16);
            ErrLog(EMV_UDK_enc, nullptr, 0);
        } else if (memcmp(szTag, "EF08", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) EMV_UDK_mac, 16);
            ErrLog(EMV_UDK_mac, nullptr, 0);
        } else if (memcmp(szTag, "EF10", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) CARD_KEY, 16);
            ErrLog(CARD_KEY, nullptr, 0);
        }
    } else {
        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
            hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 4, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
            hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 2, wLen);
        }

        if (memcmp(szTag, "0002", 4) == 0)
            strcpy_s(EMV_PIN_TryLimit, sizeof(EMV_PIN_TryLimit), pbDataBuf);
        else if (memcmp(szTag, "5F20", 4) == 0) {
            strcpy_s(Tag5F20, sizeof(Tag5F20), "5F20");
            strcat_s(Tag5F20, sizeof(Tag5F20), pbDataBuf);
        } else if (memcmp(szTag, "EF24", 4) == 0) {
            memcpy(EF19, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF26", 4) == 0) {
            memcpy(EF20, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF28", 4) == 0) {
            memcpy(EF21, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "0090", 4) == 0) {
            strcpy_s(Tag90, sizeof(Tag90), "90");
            strcat_s(Tag90, sizeof(Tag90), pbDataBuf);
        } else if (memcmp(szTag, "9F32", 4) == 0) {
            strcpy_s(Tag9F32, sizeof(Tag9F32), "9F32");
            strcat_s(Tag9F32, sizeof(Tag9F32), pbDataBuf);
        } else if (memcmp(szTag, "0092", 4) == 0) {
            strcpy_s(Tag92, sizeof(Tag92), "92");
            strcat_s(Tag92, sizeof(Tag92), pbDataBuf);
        } else if (memcmp(szTag, "008F", 4) == 0) {
            strcpy_s(Tag8F, sizeof(Tag8F), "8F");
            strcat_s(Tag8F, sizeof(Tag8F), pbDataBuf);
        } else if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(DCTag9F46, sizeof(DCTag9F46), "9F46");
            strcat_s(DCTag9F46, sizeof(DCTag9F46), pbDataBuf);
        } else if (memcmp(szTag, "9F47", 4) == 0) {
            strcpy_s(Tag9F47, sizeof(Tag9F47), "9F47");
            strcat_s(Tag9F47, sizeof(Tag9F47), pbDataBuf);
        }
        // 		else if (memcmp(szTag, "9F48", 4) == 0)
        // 		{
        // 			strcpy_s(Tag9F48, sizeof(Tag9F48),"9F48");
        // 			strcat_s(Tag9F48, sizeof(Tag9F48), pbDataBuf);
        // 		}
        else if (memcmp(szTag, "9F49", 4) == 0) {
            strcpy_s(Tag9F49, sizeof(Tag9F49), "9F49");
            strcat_s(Tag9F49, sizeof(Tag9F49), pbDataBuf);
        } else if (memcmp(szTag, "005A", 4) == 0) {
            strcpy_s(Tag5A, sizeof(Tag5A), "5A");
            strcat_s(Tag5A, sizeof(Tag5A), pbDataBuf);
        } else if (memcmp(szTag, "5F34", 4) == 0) {
            strcpy_s(Tag5F34, sizeof(Tag5F34), "5F34");
            strcat_s(Tag5F34, sizeof(Tag5F34), pbDataBuf);
        } else if (memcmp(szTag, "9F08", 4) == 0) {
            strcpy_s(Tag9F08, sizeof(Tag9F08), "9F08");
            strcat_s(Tag9F08, sizeof(Tag9F08), pbDataBuf);
        } else if (memcmp(szTag, "008C", 4) == 0) {
            strcpy_s(Tag8C, sizeof(Tag8C), "8C");
            strcat_s(Tag8C, sizeof(Tag8C), pbDataBuf);
        } else if (memcmp(szTag, "008D", 4) == 0) {
            strcpy_s(Tag8D, sizeof(Tag8D), "8D");
            strcat_s(Tag8D, sizeof(Tag8D), pbDataBuf);
        } else if (memcmp(szTag, "5F30", 4) == 0) {
            strcpy_s(Tag5F30, sizeof(Tag5F30), "5F30");
            strcat_s(Tag5F30, sizeof(Tag5F30), pbDataBuf);
        } else if (memcmp(szTag, "9F42", 4) == 0) {
            strcpy_s(Tag9F42, sizeof(Tag9F42), "9F42");
            strcat_s(Tag9F42, sizeof(Tag9F42), pbDataBuf);
        } else if (memcmp(szTag, "9F4A", 4) == 0) {
            strcpy_s(Tag9F4A, sizeof(Tag9F4A), "9F4A");
            strcat_s(Tag9F4A, sizeof(Tag9F4A), pbDataBuf);
        } else if (memcmp(szTag, "5F25", 4) == 0) {
            strcpy_s(Tag5F25, sizeof(Tag5F25), "5F25");
            strcat_s(Tag5F25, sizeof(Tag5F25), pbDataBuf);
        } else if (memcmp(szTag, "008E", 4) == 0) {
            strcpy_s(Tag8E, sizeof(Tag8E), "8E");
            strcat_s(Tag8E, sizeof(Tag8E), pbDataBuf);
        } else if (memcmp(szTag, "9F4F", 4) == 0) {
            strcpy_s(Tag9F4F, sizeof(Tag9F4F), "9F4F");
            strcat_s(Tag9F4F, sizeof(Tag9F4F), pbDataBuf);
        } else if (memcmp(szTag, "9F51", 4) == 0) {
            strcpy_s(Tag9F51, sizeof(Tag9F51), "9F51");
            strcat_s(Tag9F51, sizeof(Tag9F51), pbDataBuf);
        } else if (memcmp(szTag, "9F52", 4) == 0) {
            strcpy_s(Tag9F52, sizeof(Tag9F52), "9F52");
            strcat_s(Tag9F52, sizeof(Tag9F52), pbDataBuf);
        } else if (memcmp(szTag, "9F53", 4) == 0) {
            strcpy_s(Tag9F53, sizeof(Tag9F53), "9F53");
            strcat_s(Tag9F53, sizeof(Tag9F53), pbDataBuf);
        } else if (memcmp(szTag, "9F54", 4) == 0) {
            strcpy_s(Tag9F54, sizeof(Tag9F54), "9F54");
            strcat_s(Tag9F54, sizeof(Tag9F54), pbDataBuf);
        } else if (memcmp(szTag, "9F56", 4) == 0) {
            strcpy_s(Tag9F56, sizeof(Tag9F56), "9F56");
            strcat_s(Tag9F56, sizeof(Tag9F56), pbDataBuf);
        } else if (memcmp(szTag, "9F57", 4) == 0) {
            strcpy_s(Tag9F57, sizeof(Tag9F57), "9F57");
            strcat_s(Tag9F57, sizeof(Tag9F57), pbDataBuf);
        } else if (memcmp(szTag, "9F58", 4) == 0) {
            strcpy_s(Tag9F58, sizeof(Tag9F58), "9F58");
            strcat_s(Tag9F58, sizeof(Tag9F58), pbDataBuf);
        } else if (memcmp(szTag, "9F59", 4) == 0) {
            strcpy_s(Tag9F59, sizeof(Tag9F59), "9F59");
            strcat_s(Tag9F59, sizeof(Tag9F59), pbDataBuf);
        } else if (memcmp(szTag, "9F72", 4) == 0) {
            strcpy_s(Tag9F72, sizeof(Tag9F72), "9F72");
            strcat_s(Tag9F72, sizeof(Tag9F72), pbDataBuf);
        } else if (memcmp(szTag, "0087", 4) == 0) {
            strcpy_s(Tag87, sizeof(Tag87), "87");
            strcat_s(Tag87, sizeof(Tag87), pbDataBuf);
        } else if (memcmp(szTag, "9F5C", 4) == 0) {
            strcpy_s(Tag9F5C, sizeof(Tag9F5C), "9F5C");
            strcat_s(Tag9F5C, sizeof(Tag9F5C), pbDataBuf);
        } else if (memcmp(szTag, "9F63", 4) == 0) {
            strcpy_s(Tag9F63, sizeof(Tag9F63), "9F63");
            strcat_s(Tag9F63, sizeof(Tag9F63), pbDataBuf);
        } else if (memcmp(szTag, "5F2D", 4) == 0) {
            strcpy_s(Tag5F2D, sizeof(Tag5F2D), "5F2D");
            strcat_s(Tag5F2D, sizeof(Tag5F2D), pbDataBuf);
        } else if (memcmp(szTag, "9F4D", 4) == 0) {
            strcpy_s(Tag9F4D, sizeof(Tag9F4D), "9F4D");
            strcat_s(Tag9F4D, sizeof(Tag9F4D), pbDataBuf);
        } else if (memcmp(szTag, "0094", 4) == 0) {
            strcpy_s(DCTag94, sizeof(DCTag94), "94");
            strcat_s(DCTag94, sizeof(DCTag94), pbDataBuf);
        } else if (memcmp(szTag, "0082", 4) == 0) {
            strcpy_s(Tag82, sizeof(Tag82), "82");
            strcat_s(Tag82, sizeof(Tag82), pbDataBuf);
        } else if (memcmp(szTag, "9F10", 4) == 0) {
            strcpy_s(Tag9F10, sizeof(Tag9F10), "9F10");
            strcat_s(Tag9F10, sizeof(Tag9F10), pbDataBuf);
        } else if (memcmp(szTag, "0050", 4) == 0) {
            strcpy_s(Tag50, sizeof(Tag50), "50");
            strcat_s(Tag50, sizeof(Tag50), pbDataBuf);
        } else if (memcmp(szTag, "5F24", 4) == 0) {
            strcpy_s(Tag5F24, sizeof(Tag5F24), "5F24");
            strcat_s(Tag5F24, sizeof(Tag5F24), pbDataBuf);
        } else if (memcmp(szTag, "0088", 4) == 0) {
            strcpy_s(Tag88, sizeof(Tag88), "88");
            strcat_s(Tag88, sizeof(Tag88), pbDataBuf);
        } else if (memcmp(szTag, "004F", 4) == 0) {
            strcpy_s(Tag4F, sizeof(Tag4F), "4F");
            strcat_s(Tag4F, sizeof(Tag4F), pbDataBuf);
        } else if (memcmp(szTag, "9F07", 4) == 0) {
            strcpy_s(Tag9F07, sizeof(Tag9F07), "9F07");
            strcat_s(Tag9F07, sizeof(Tag9F07), pbDataBuf);
        } else if (memcmp(szTag, "9F0D", 4) == 0) {
            strcpy_s(Tag9F0D, sizeof(Tag9F0D), "9F0D");
            strcat_s(Tag9F0D, sizeof(Tag9F0D), pbDataBuf);
        } else if (memcmp(szTag, "9F0E", 4) == 0) {
            strcpy_s(Tag9F0E, sizeof(Tag9F0E), "9F0E");
            strcat_s(Tag9F0E, sizeof(Tag9F0E), pbDataBuf);
        } else if (memcmp(szTag, "9F0F", 4) == 0) {
            strcpy_s(Tag9F0F, sizeof(Tag9F0F), "9F0F");
            strcat_s(Tag9F0F, sizeof(Tag9F0F), pbDataBuf);
        } else if (memcmp(szTag, "5F28", 4) == 0) {
            strcpy_s(Tag5F28, sizeof(Tag5F28), "5F28");
            strcat_s(Tag5F28, sizeof(Tag5F28), pbDataBuf);
        } else if (memcmp(szTag, "9F14", 4) == 0) {
            strcpy_s(Tag9F14, sizeof(Tag9F14), "9F14");
            strcat_s(Tag9F14, sizeof(Tag9F14), pbDataBuf);
        } else if (memcmp(szTag, "9F23", 4) == 0) {
            strcpy_s(Tag9F23, sizeof(Tag9F23), "9F23");
            strcat_s(Tag9F23, sizeof(Tag9F23), pbDataBuf);
        } else if (memcmp(szTag, "9F75", 4) == 0) {
            strcpy_s(Tag9F75, sizeof(Tag9F75), "9F75");
            strcat_s(Tag9F75, sizeof(Tag9F75), pbDataBuf);
        } else if (memcmp(szTag, "9F13", 4) == 0) {
            strcpy_s(Tag9F13, sizeof(Tag9F13), "9F13");
            strcat_s(Tag9F13, sizeof(Tag9F13), pbDataBuf);
        } else if (memcmp(szTag, "9F36", 4) == 0) {
            strcpy_s(Tag9F36, sizeof(Tag9F36), "9F36");
            strcat_s(Tag9F36, sizeof(Tag9F36), pbDataBuf);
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
    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);
    ErrLog(szTag, nullptr, 2);

    // B64 decode
    if ((memcmp(szTag, "9F46", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
            hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[4], wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[2], wLen);
        }

        if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(ECTag9F46, sizeof(ECTag9F46), "9F46");
            strcat_s(ECTag9F46, sizeof(ECTag9F46), pbDataBuf);
        }
    } else if ((memcmp(szTag, "9F74", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);
        memset((uint8_t *) szTemp, 0, sizeof(szTemp));
        hex_asc_u(pbTemp, (uint8_t *) szTemp, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen * 2);
            hex_asc_u((uint8_t *) szTemp, (uint8_t *) &pbDataBuf[4], wLen * 2);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen * 2);
            hex_asc_u((uint8_t *) szTemp, (uint8_t *) &pbDataBuf[2], wLen * 2);
        }

        if (memcmp(szTag, "9F74", 4) == 0) {
            strcpy_s(Tag9F74, sizeof(Tag9F74), "9F74");
            strcat_s(Tag9F74, sizeof(Tag9F74), pbDataBuf);
        }
    } else {
        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
            hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 4, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
            hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 2, wLen);
        }
        if (memcmp(szTag, "9F38", 4) == 0) {
            strcpy_s(ECTag9F38, sizeof(ECTag9F38), "9F38");
            strcat_s(ECTag9F38, sizeof(ECTag9F38), pbDataBuf);
        }
        // 		if (memcmp(szTag, "9F38", 4) == 0)
        // 		{
        // 			strcpy_s(qTag9F38, sizeof(qTag9F38),"9F38");
        // 			strcat_s(qTag9F38, sizeof(qTag9F38), pbDataBuf);
        // 		}
        else if (memcmp(szTag, "008E", 4) == 0) {
            strcpy_s(qTag8E, sizeof(qTag8E), "8E");
            strcat_s(qTag8E, sizeof(qTag8E), pbDataBuf);
        } else if (memcmp(szTag, "9F0E", 4) == 0) {
            strcpy_s(qTag9F0E, sizeof(qTag9F0E), "9F0E");
            strcat_s(qTag9F0E, sizeof(qTag9F0E), pbDataBuf);
        } else if (memcmp(szTag, "9F0F", 4) == 0) {
            strcpy_s(qTag9F0F, sizeof(qTag9F0F), "9F0F");
            strcat_s(qTag9F0F, sizeof(qTag9F0F), pbDataBuf);
        } else if (memcmp(szTag, "9F0D", 4) == 0) {
            strcpy_s(qTag9F0D, sizeof(qTag9F0D), "9F0D");
            strcat_s(qTag9F0D, sizeof(qTag9F0D), pbDataBuf);
        } else if (memcmp(szTag, "9F79", 4) == 0) {
            strcpy_s(Tag9F79, sizeof(Tag9F79), "9F79");
            strcat_s(Tag9F79, sizeof(Tag9F79), pbDataBuf);
        } else if (memcmp(szTag, "9F77", 4) == 0) {
            strcpy_s(Tag9F77, sizeof(Tag9F77), "9F77");
            strcat_s(Tag9F77, sizeof(Tag9F77), pbDataBuf);
        } else if (memcmp(szTag, "9F78", 4) == 0) {
            strcpy_s(Tag9F78, sizeof(Tag9F78), "9F78");
            strcat_s(Tag9F78, sizeof(Tag9F78), pbDataBuf);
        } else if (memcmp(szTag, "9F6D", 4) == 0) {
            strcpy_s(Tag9F6D, sizeof(Tag9F6D), "9F6D");
            strcat_s(Tag9F6D, sizeof(Tag9F6D), pbDataBuf);
        } else if (memcmp(szTag, "0082", 4) == 0) {
            strcpy_s(ECTag82, sizeof(ECTag82), "82");
            strcat_s(ECTag82, sizeof(ECTag82), pbDataBuf);
        } else if (memcmp(szTag, "DF4F", 4) == 0) {
            strcpy_s(TagDF4F, sizeof(TagDF4F), "DF4F");
            strcat_s(TagDF4F, sizeof(TagDF4F), pbDataBuf);
        } else if (memcmp(szTag, "DF4D", 4) == 0) {
            strcpy_s(TagDF4D, sizeof(TagDF4D), "DF4D");
            strcat_s(TagDF4D, sizeof(TagDF4D), pbDataBuf);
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
    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);

    ErrLog(szTag, nullptr, 3);

    if (wLen >= 0x80) {
        strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
        sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
        hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 4, wLen);
    } else {
        sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
        hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 2, wLen);
    }

    if (memcmp(szTag, "9F38", 4) == 0) {
        strcpy_s(qTag9F38, sizeof(qTag9F38), "9F38");
        strcat_s(qTag9F38, sizeof(qTag9F38), pbDataBuf);
    } else if (memcmp(szTag, "9F68", 4) == 0) {
        strcpy_s(Tag9F68, sizeof(Tag9F68), "9F68");
        strcat_s(Tag9F68, sizeof(Tag9F68), pbDataBuf);
    } else if (memcmp(szTag, "9F6C", 4) == 0) {
        strcpy_s(Tag9F6C, sizeof(Tag9F6C), "9F6C");
        strcat_s(Tag9F6C, sizeof(Tag9F6C), pbDataBuf);
    } else if (memcmp(szTag, "9F10", 4) == 0) {
        strcpy_s(QTag9F10, sizeof(QTag9F10), "9F10");
        strcat_s(QTag9F10, sizeof(QTag9F10), pbDataBuf);
    } else if (memcmp(szTag, "9F6B", 4) == 0) {
        strcpy_s(Tag9F6B, sizeof(Tag9F6B), "9F6B");
        strcat_s(Tag9F6B, sizeof(Tag9F6B), pbDataBuf);
    } else if (memcmp(szTag, "9F5D", 4) == 0) {
        strcpy_s(Tag9F5D, sizeof(Tag9F5D), "9F5D");
        strcat_s(Tag9F5D, sizeof(Tag9F5D), pbDataBuf);
    } else if (memcmp(szTag, "9F63", 4) == 0) {
        strcpy_s(Tag9F63, sizeof(Tag9F63), "9F63");
        strcat_s(Tag9F63, sizeof(Tag9F63), pbDataBuf);
    } else if (memcmp(szTag, "9F46", 4) == 0) {
        strcpy_s(QTag9F46, sizeof(QTag9F46), "9F46");
        strcat_s(QTag9F46, sizeof(QTag9F46), pbDataBuf);
    } else if (memcmp(szTag, "9F69", 4) == 0) {
        strcpy_s(Tag9F69, sizeof(Tag9F69), "9F69");
        strcat_s(Tag9F69, sizeof(Tag9F69), pbDataBuf);
    } else if (memcmp(szTag, "9F47", 4) == 0) {
        strcpy_s(Tag9F47, sizeof(Tag9F47), "9F47");
        strcat_s(Tag9F47, sizeof(Tag9F47), pbDataBuf);
    } else if (memcmp(szTag, "9F48", 4) == 0) {
        strcpy_s(Tag9F48, sizeof(Tag9F48), "9F48");
        strcat_s(Tag9F48, sizeof(Tag9F48), pbDataBuf);
    } else if (memcmp(szTag, "0082", 4) == 0) {
        strcpy_s(QTag82, sizeof(QTag82), "82");
        strcat_s(QTag82, sizeof(QTag82), pbDataBuf);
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
    uint8_t pbKey[20]{};
    uint8_t pbInitZero[10]{};
    char szWrite[200]{};

    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);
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
            hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[4], wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[2], wLen);
        }

        if (memcmp(szTag, "0090", 4) == 0) {
            strcpy_s(TagS90, sizeof(TagS90), "90");
            strcat_s(TagS90, sizeof(TagS90), pbDataBuf);
        } else if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(DCTagS9F46, sizeof(DCTagS9F46), "9F46");
            strcat_s(DCTagS9F46, sizeof(DCTagS9F46), pbDataBuf);
        }
    }
    // decipher
    else if ((memcmp(szTag, "EF04", 4) == 0) || (memcmp(szTag, "EF06", 4) == 0) || (memcmp(szTag, "EF08", 4) == 0) ||
             (memcmp(szTag, "EF02", 4) == 0)) {
        if (memcmp(szTag, "EF02", 4) == 0)
            memcpy(pbTemp, pbData + 5, 32);
        else
            memcpy(pbTemp, pbData + 5, 16);

        if (iConnectType == 0) {
            asc_hex_u((uint8_t *) szTranGMKey, pbKey, 16);

            if (memcmp(szTag, "EF02", 4) == 0) {
                SM4_MKBlockCrypt(pbTemp1, 1, pbTemp, pbKey); // 国密算法
                SM4_MKBlockCrypt(pbTemp1 + 16, 1, pbTemp + 16, pbKey);
            } else {
                SM4_MKBlockCrypt(pbTemp1, 1, pbTemp, pbKey);
            }
        } else {
            nDataLenOut = 0;
            hex_asc_u(pbTemp, (uint8_t *) pbDataBuf, wLen);
            dwRet = m_hsm.iGMDecrypt_zek_Manu((char *) pbTemp, wLen, pbReDataBuf, &nDataLenOut);

            if (dwRet != 0)
                return 0;
            asc_hex_u((uint8_t *) pbReDataBuf, pbTemp1, wLen);
        }

        if (memcmp(szTag, "EF04", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) SEF04, 16);
            ErrLog(SEF04, nullptr, 0);
        } else if (memcmp(szTag, "EF06", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) SEF06, 16);
            ErrLog(SEF06, nullptr, 0);
        } else if (memcmp(szTag, "EF08", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) SEF08, 16);
            ErrLog(SEF08, nullptr, 0);
        } else if (memcmp(szTag, "EF02", 4) == 0) {
            hex_asc_u(pbTemp1, (uint8_t *) SEF02, 32);
            ErrLog(SEF02, nullptr, 0);
        }
    } else {
        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
            hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 4, wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
            hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 2, wLen);
        }
        if (memcmp(szTag, "9F10", 4) == 0) {
            strcpy_s(TagS9F10, sizeof(TagS9F10), "9F10");
            strcat_s(TagS9F10, sizeof(TagS9F10), pbDataBuf);
        } else if (memcmp(szTag, "008F", 4) == 0) {
            strcpy_s(TagS8F, sizeof(TagS8F), "8F");
            strcat_s(TagS8F, sizeof(TagS8F), pbDataBuf);
        } else if (memcmp(szTag, "0090", 4) == 0) {
            strcpy_s(TagS90, sizeof(TagS90), "90");
            strcat_s(TagS90, sizeof(TagS90), pbDataBuf);
        } else if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(DCTagS9F46, sizeof(DCTagS9F46), "9F46");
            strcat_s(DCTagS9F46, sizeof(DCTagS9F46), pbDataBuf);
        } else if (memcmp(szTag, "EF24", 4) == 0) {
            memcpy(SEF19, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF26", 4) == 0) {
            memcpy(SEF20, pbDataBuf + 2, 6);
        } else if (memcmp(szTag, "EF28", 4) == 0) {
            memcpy(SEF21, pbDataBuf + 2, 6);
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
    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);
    ErrLog(szTag, nullptr, 2);

    // B64 decode
    if ((memcmp(szTag, "9F46", 4) == 0)) {
        memcpy(pbDataBuf, pbData + 5, wLen);
        memcpy(pbTemp, pbDataBuf, wLen);

        if (wLen >= 0x80) {
            strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
            sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%.2x", wLen);
            hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[4], wLen);
        } else {
            sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%.2x", wLen);
            hex_asc_u(pbTemp, (uint8_t *) &pbDataBuf[2], wLen);
        }

        if (memcmp(szTag, "9F46", 4) == 0) {
            strcpy_s(ECTagS9F46, sizeof(ECTagS9F46), "9F46");
            strcat_s(ECTagS9F46, sizeof(ECTagS9F46), pbDataBuf);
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
    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);

    ErrLog(szTag, nullptr, 3);

    if (wLen >= 0x80) {
        strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
        sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
        hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 4, wLen);
    } else {
        sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
        hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 2, wLen);
    }
    if (memcmp(szTag, "9F10", 4) == 0) {
        strcpy_s(QTagS9F10, sizeof(QTagS9F10), "9F10");
        strcat_s(QTagS9F10, sizeof(QTagS9F10), pbDataBuf);
    } else if (memcmp(szTag, "9F46", 4) == 0) {
        strcpy_s(QTagS9F46, sizeof(QTagS9F46), "9F46");
        strcat_s(QTagS9F46, sizeof(QTagS9F46), pbDataBuf);
    }

    if (memcmp(szTag, "EF", 2) != 0)
        ErrLog(pbDataBuf, nullptr, 3);
    return true;
}

int32_t CREADER::bApp07(uint8_t *pbData, uint16_t wLen) {
    char szTag[10]{};
    char pbDataBuf[1024]{};
    uint8_t pbTemp[2048]{};
    uint8_t pbTemp1[2048]{};
    uint8_t pbKey[512]{};
    ErrLog("bApp07", nullptr, 2);
    hex_asc_u(pbData + 1, (uint8_t *) szTag, 2);

    if (memcmp(szTag, "8020", 4) == 0) {
        hex_asc_u(pbData + 1, (uint8_t *) szTag, 3);
    }
    if (memcmp(szTag, "9020", 4) == 0) {
        hex_asc_u(pbData + 1, (uint8_t *) szTag, 3);
    }

    ErrLog(szTag, nullptr, 3);

    if (wLen >= 0x80) {
        strcpy_s(pbDataBuf, sizeof(pbDataBuf), "81");
        sprintf_s(&pbDataBuf[2], sizeof(pbDataBuf) - 2, "%02x", wLen);
        hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 4, wLen);
    } else {
        sprintf_s(pbDataBuf, sizeof(pbDataBuf), "%02x", wLen);
        hex_asc_u(pbData + 5, (uint8_t *) pbDataBuf + 2, wLen);
    }

    if (memcmp(szTag, "DF61", 4) == 0) {
        strcpy_s(TagDF61, sizeof(TagDF61), "DF61");
        strcat_s(TagDF61, sizeof(TagDF61), pbDataBuf);
    } else if (memcmp(szTag, "DF62", 4) == 0) {
        strcpy_s(TagDF62, sizeof(TagDF62), "DF62");
        strcat_s(TagDF62, sizeof(TagDF62), pbDataBuf);
    } else if (memcmp(szTag, "DF63", 4) == 0) {
        strcpy_s(TagDF63, sizeof(TagDF63), "DF63");
        strcat_s(TagDF63, sizeof(TagDF63), pbDataBuf);
    }

    if (memcmp(szTag, "8020", 4) == 0) {
        memcpy(pbTemp, pbData + 5, 16);
        if (iConnectType == 0) {
            asc_hex_u((uint8_t *) szTranKey, pbKey, 16);
            TriDesDecrypt(pbKey, pbTemp, 16, &pbTemp[80]);
        } else {
            char data1[1024]{};
            char data2[1024]{};
            int32_t m_nDataLenOut;

            hex_asc_u((uint8_t *) pbTemp, (uint8_t *) data1, wLen);
            strcpy_s(data2, sizeof(data2), data1);
            _strupr_s(data2, sizeof(data2));
            memset(data1, 0, sizeof(data1));

            memset(pbTemp1, 0, sizeof(pbTemp1));

            int32_t dwRet = m_hsm.iDecrypt_zek_Manu(data2, wLen * 2, (char *) data1, &m_nDataLenOut);
            if (dwRet != 0) {
                return 109;
            }

            asc_hex_u((uint8_t *) data1, &pbTemp[80], m_nDataLenOut);
        }

        hex_asc_u(&pbTemp[80], (uint8_t *) CARD_KEY_EXApp, 16);
        ErrLog(CARD_KEY_EXApp, nullptr, 3);

        if (wLen > 0) {
            if (memcmp(szTag, "802013", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802013, 16);
            if (memcmp(szTag, "802014", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802014, 16);
            if (memcmp(szTag, "802015", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802015, 16);
            if (memcmp(szTag, "802016", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802016, 16);
            if (memcmp(szTag, "802017", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802017, 16);
            if (memcmp(szTag, "802018", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802018, 16);
            if (memcmp(szTag, "802019", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag802019, 16);
            if (memcmp(szTag, "80201A", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag80201A, 16);
            if (memcmp(szTag, "80201B", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag80201B, 16);
            if (memcmp(szTag, "80201C", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag80201C, 16);
            if (memcmp(szTag, "80201D", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag80201D, 16);
            if (memcmp(szTag, "80201E", 6) == 0)
                hex_asc_u(&pbTemp[80], (uint8_t *) Tag80201E, 16);
        }
    }

    if (memcmp(szTag, "902013", 6) == 0) {
        memcpy(Tag902013, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902014", 6) == 0) {
        memcpy(Tag902014, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902015", 6) == 0) {
        memcpy(Tag902015, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902016", 6) == 0) {
        memcpy(Tag902016, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902017", 6) == 0) {
        memcpy(Tag902017, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902018", 6) == 0) {
        memcpy(Tag902018, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "902019", 6) == 0) {
        memcpy(Tag902019, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201A", 6) == 0) {
        memcpy(Tag90201A, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201B", 6) == 0) {
        memcpy(Tag90201B, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201C", 6) == 0) {
        memcpy(Tag90201C, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201D", 6) == 0) {
        memcpy(Tag90201D, pbDataBuf + 2, 6);
    }
    if (memcmp(szTag, "90201E", 6) == 0) {
        memcpy(Tag90201E, pbDataBuf + 2, 6);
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
                    asc_hex_u(pbOneBlock, bApp, nBlockLen);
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

                // Tag90/92/9F46/93/9F48/EF02/EF11/EF12/EF13/EF14/EF15/EF16 -->Base64 decode(放在动态库中)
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
                //					hex_asc_u(pbTemp, (uint8_t*)szValue, nDataLen);
                //				}
            } // else  phrase block
            if (memcmp(szTag, "EF10", 4) == 0)
                i = 0;
            if (memcmp(szTag, "AF10", 4) == 0)
                i = 0;

            memcpy(pBuffer + nBufferLen, bApp, 1);
            nBufferLen++;

            asc_hex_u((uint8_t *) szTag, pBuffer + nBufferLen, 2);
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

            asc_hex_u((uint8_t *) szL, pBuffer + nBufferLen, 2);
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
                asc_hex_u((uint8_t *) szValue, pBuffer + nBufferLen, numread);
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
    asc_hex_u((uint8_t *) szL, pBuffer, 2);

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
                asc_hex_u(pbApp, bApp, nApp);
                memset(pbApp, 0, sizeof(pbApp));
                nApp = 0;
                memset(pbOneBlock, 0, sizeof(pbOneBlock));
                nBlockLen = 0;
                continue;
            }

            memcpy(pBuffer + nBufferLen, bApp, 1);
            nBufferLen++;

            asc_hex_u((uint8_t *) szTag, pBuffer + nBufferLen, strlen(szTag) / 2);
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
            asc_hex_u((uint8_t *) szL, pBuffer + nBufferLen, 2);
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
                asc_hex_u((uint8_t *) szValue, pBuffer + nBufferLen, numread);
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
                        // 						hex_asc_u(pbTemp, (uint8_t*)szValue,
                        // nDataLen);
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
    asc_hex_u((uint8_t *) szL, pBuffer + nOff, 2);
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
                hex_asc_u(pTemp, (uint8_t *) szTemp, k);
                memcpy(pTLVData + 9, (uint8_t *) szTemp, k * 2);
                pbData[0] = 0x01;
                asc_hex_u(pTLVData + 1, &pbData[1], dwLen * 2 + 8);
                bApp01(pbData, dwLen * 2);
            } else if (memcmp(pTLVData + 1, "0057", 4) == 0) {
                memcpy(pTLVData + 9, pTemp, k);
                pbData[0] = 0x01;
                asc_hex_u(pTLVData + 1, &pbData[1], 80);
                bApp01(pbData, 80);
            } else {
                memcpy(pTLVData + 9, pTemp, k);
                pbData[0] = 0x01;
                asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
            asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
            asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
            asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
            asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
            asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
            asc_hex_u(pTLVData + 1, &pbData[1], dwLen + 8);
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
    asc_hex_u((uint8_t *) SEF02, pbSendBuf, bSendBufLen);
    memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
    bSendBufLen = bSendBufLen + 8;
    TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
    strcat_s(DGI8100, sizeof(DGI8100), "8100");
    sprintf_s(DGI8100 + 4, sizeof(DGI8100) - 4, "%02x", bSendBufLen);
    hex_asc_u(pbRecvBuf, (uint8_t *) DGI8100 + 6, bSendBufLen);

    asc_hex_u((uint8_t *) SEF04, pbSendBuf, 16);
    //
    // 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp,(char*)pbSendBuf); //国密算法
    asc_hex_u((uint8_t *) SEF08, pbSendBuf + 16, 16);
    //
    // 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+3,(char*)pbSendBuf+16);
    asc_hex_u((uint8_t *) SEF06, pbSendBuf + 32, 16);
    //
    // 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+6,(char*)pbSendBuf+32);
    // 	hex_asc_u(pbTemp, (uint8_t*)GM_CKV, 9);

    DGI(DGI9001, sizeof(DGI9001), "9001", "%s%s%s", SEF19, SEF21, SEF20);

    TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 48, pbRecvBuf);
    strcat_s(DGI8001, sizeof(DGI8001), "800130");
    hex_asc_u(pbRecvBuf, (uint8_t *) DGI8001 + 6, 48);

    if (strlen(DCTag9F46) > 6) {
        memset(pbTemp, 0, sizeof(pbTemp));
        asc_hex_u((uint8_t *) EMV_UDK, pbSendBuf, 16);
        asc_hex_u((uint8_t *) EMV_UDK_mac, pbSendBuf + 16, 16);
        asc_hex_u((uint8_t *) EMV_UDK_enc, pbSendBuf + 32, 16);

        // 	TriDesEncrypt(pbSendBuf, pbInit, 8, pbTemp);
        // 	memset(pbInit, 0, 10);
        // 	TriDesEncrypt(&pbSendBuf[16], pbInit, 8, &pbTemp[3]);
        // 	memset(pbInit, 0, 10);
        // 	TriDesEncrypt(&pbSendBuf[32], pbInit, 8, &pbTemp[6]);
        // 	hex_asc_u(pbTemp, (uint8_t*)EMV_CKV, 9);

        // DGI(DGI9000, sizeof(DGI9000), "9000",  "%s", EMV_CKV);
        DGI(DGI9000, sizeof(DGI9000), "9000", "%s%s%s", EF19, EF21, EF20);

        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 48, pbRecvBuf);
        strcat_s(DGI8000, sizeof(DGI8000), "30");
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8000 + 6, 48);

        memset(pbSendBuf, 0, 300);
        memset(pbRecvBuf, 0, 400);

        if (strlen(EMV_PIN_Value) > 6) {
            asc_hex_u((uint8_t *) EMV_PIN_Value, pbSendBuf, 8);
            TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 8, pbRecvBuf);
            strcat_s(DGI8010, sizeof(DGI8010), "801008");
            hex_asc_u(pbRecvBuf, (uint8_t *) DGI8010 + 6, 8);
        }

        if (strlen(DGI8010) < 8) {
            strcpy_s(EMV_PIN_Value, sizeof(EMV_PIN_Value), "26123456FFFFFFFF");
            asc_hex_u((uint8_t *) EMV_PIN_Value, pbSendBuf, 8);
            TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 8, pbRecvBuf);
            strcat_s(DGI8010, sizeof(DGI8010), "801008");
            hex_asc_u(pbRecvBuf, (uint8_t *) DGI8010 + 6, 8);
        }

        if (strlen(EMV_PIN_TryLimit) > 0) {
            strcpy_s(DGI9010, sizeof(DGI9010), "901002");
            strcat_s(DGI9010, sizeof(DGI9010), EMV_PIN_TryLimit);
            strcat_s(DGI9010, sizeof(DGI9010), EMV_PIN_TryLimit);
        } else {
            strcpy_s(DGI9010, sizeof(DGI9010), "9010020909");
        }

        asc_hex_u((uint8_t *) DGI8020 + 6, pbSendBuf, 192);
        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 192, pbRecvBuf);
        strcat_s(DGI8020, sizeof(DGI8020), "8020C0");
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8020 + 6, 192);

        bSendBufLen = strlen(ICC_RSA_Qinv) / 2;
        if ((bSendBufLen > 0x40) && (iChipType == THD89_E304_CARD)) {
            strcpy_s(QTag94, sizeof(QTag94), "94141801010018030400280103012807070030010100");

            DGI(DGI9207, sizeof(DGI9207), "9207", "%s%s%s", Tag82, QTag94, QTag9F10);
        } else {
            strcpy_s(QTag94, sizeof(QTag94), "941018010100180304002801030128070700");

            DGI(DGI9207, sizeof(DGI9207), "9207", "%s%s%s", Tag82, QTag94, QTag9F10);
        }

        bSendBufLen = strlen(ICC_RSA_Qinv) / 2;
        asc_hex_u((uint8_t *) ICC_RSA_Qinv, pbSendBuf, bSendBufLen);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8201 + 4, sizeof(DGI8201) - 4, "%02x", bSendBufLen + 8);
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8201 + 6, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_dq) / 2;
        asc_hex_u((uint8_t *) ICC_RSA_dq, pbSendBuf, bSendBufLen);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8202 + 4, sizeof(DGI8202) - 4, "%02x", bSendBufLen + 8);
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8202 + 6, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_dp) / 2;
        asc_hex_u((uint8_t *) ICC_RSA_dp, pbSendBuf, bSendBufLen);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8203 + 4, sizeof(DGI8203) - 4, "%02x", bSendBufLen + 8);
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8203 + 6, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_Q) / 2;
        asc_hex_u((uint8_t *) ICC_RSA_Q, pbSendBuf, bSendBufLen);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8204 + 4, sizeof(DGI8204) - 4, "%02x", bSendBufLen + 8);
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8204 + 6, bSendBufLen + 8);

        bSendBufLen = strlen(ICC_RSA_P) / 2;
        asc_hex_u((uint8_t *) ICC_RSA_P, pbSendBuf, bSendBufLen);
        memcpy(pbSendBuf + bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
        TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen + 8, pbRecvBuf);
        sprintf_s(DGI8205 + 4, sizeof(DGI8205) - 4, "%02x", bSendBufLen + 8);
        hex_asc_u(pbRecvBuf, (uint8_t *) DGI8205 + 6, bSendBufLen + 8);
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

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwInstall", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02x%s", strlen(Tag4F) / 2, Tag4F);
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
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F + 4) / 2, Tag4F + 4);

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
    uint8_t pbKmcKey[512]{};
    char szTemp[512]{};

    char szTemp1[512]{};
    char szTemp2[512]{};
    char szTemp3[512]{};

    //	char    cModuleName[512]      {};
    char cErrInfo[512]{};
    char cErrTxt[512]{};

    char szKeyType = '0';
    uint32_t dwRet = 0;

    strcpy_s(cModuleName, sizeof(cModuleName), "dwAuthention:");

    asc_hex_u(pbKmc, pbKmcKey, 16);

    memset(pbInitVec, 0, 8);
    P1P2 = 0;

    memcpy(pbTermChallenge, "\x20\x21\x22\x23\x24\x25\x26\x27", 8);
    strcpy_s((char *) pbSendBuf, sizeof(pbSendBuf), "80500100082021222324252627");
    dwRet = CardCommand((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    memset(pbSendBuf, 0, sizeof(pbSendBuf));
    asc_hex_u(pbRecvBuf, pbSendBuf, strlen((char *) pbRecvBuf) / 2);

    memcpy(pbKeyData, pbSendBuf, 10);
    bAlgSCP = pbSendBuf[11];
    memcpy(pbCardChallenge, &pbSendBuf[12], 8);
    memcpy(pbCardCryto, &pbSendBuf[20], 8);

    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(szKeyData, sizeof(szKeyData), szTemp);
    // enc子密钥和过程密钥

    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, pbCardKeyEnc);

    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);

    // mac子密钥

    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, pbCardKeyMac);

    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);

    // dek子密钥

    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, pbCardKeyDek);

    if (bAlgSCP == 1) {
        memcpy(pbSendBuf, pbCardChallenge + 4, 4);
        memcpy(pbSendBuf + 4, pbTermChallenge, 4);
        memcpy(pbSendBuf + 8, pbCardChallenge, 4);
        memcpy(pbSendBuf + 12, pbTermChallenge + 4, 4);
        TriDesEncrypt(pbCardKeyEnc, pbSendBuf, 16, pbCardKeyEncSk);
        TriDesEncrypt(pbCardKeyMac, pbSendBuf, 16, pbCardKeyMacSk);
        memcpy(pbCardKeyDekSk, pbCardKeyDek, 16);
    } else if (bAlgSCP == 2) {
        memset(pbSendBuf, 0, 16);
        memcpy(pbSendBuf, "\x01\x82", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(pbCardKeyEnc, 16, pbInit, pbSendBuf, 16, pbCardKeyEncSk);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x01", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(pbCardKeyMac, 16, pbInit, pbSendBuf, 16, pbCardKeyMacSk);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x81", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(pbCardKeyDek, 16, pbInit, pbSendBuf, 16, pbCardKeyDekSk);
    }

    // verify cardcryto
    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbTermChallenge, 8);
    memcpy(pbSendBuf + 8, pbCardChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);

    TriDesEncryptCBC(pbCardKeyEncSk, 16, pbInit, pbSendBuf, 24, pbRecvBuf);
    memcpy(pbRecvBuf, &pbRecvBuf[16], 8);

    if (memcmp(&pbRecvBuf[0], pbCardCryto, 8) != 0) {
        sprintf_s(cErrTxt, sizeof(cErrTxt), "Check Card pbCardCryto Erro", "");
        fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 10, cErrTxt, cErrInfo);
        return 10;
    }

    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbCardChallenge, 8);
    memcpy(pbSendBuf + 8, pbTermChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);

    // 	if (iConnectType!=0)
    // 	{
    // 		hex_asc_u(pbSendBuf, (uint8_t*)szTemp, 16);
    // 		dwRet = m_hsm.iMac_sk(szKeyType, szEncCipher, szTemp, szTemp1);
    // 		if(dwRet != 0)	return 15;
    // 		asc_hex_u((uint8_t*)szTemp1, pbRecvBuf, 16);
    // 	}
    // 	else
    // 	{
    TriDesEncryptCBC(pbCardKeyEncSk, 16, pbInit, pbSendBuf, 24, pbRecvBuf);
    memcpy(pbRecvBuf, &pbRecvBuf[16], 8);
    //	}

    memset(pbSendBuf, sizeof(pbSendBuf), 0);
    memcpy(pbSendBuf, "\x80\x82\x0\x0\x08", 5);
    pbSendBuf[2] = bSafeLevel;

    memset(szTemp, 0, sizeof(szTemp));

    hex_asc_u(pbSendBuf, (uint8_t *) szTemp, 5);
    hex_asc_u(pbRecvBuf, (uint8_t *) &szTemp[10], 8);
    sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "%s", szTemp);

    bSafe = bSafeLevel;
    bIsAuth = true;
    dwRet = dwAPDU((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    bIsAuth = false;
    return dwRet;
}

uint32_t CREADER::dwInitEC(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};
    char tempdata[1024]{};

    char cErrInfo[1024]{};
    char cErrTxt[1024]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitEC:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwInitEC", "");
    fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "00A404000E315041592E5359532E4444463031");
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGIec9102);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwLastStroeData(DGIec0101);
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

    wTemp = ((P1P2 >> 8) & 0x00FF) + ((P1P2 << 8) & 0xFF00);
    dwTempLen = strlen(DGI) / 2;
    asc_hex_u((uint8_t *) DGI, pbTemp, dwTempLen);

    memcpy(pbSendBuf, "\x80\xE2\x0\x0\x0", 5);
    memcpy(&pbSendBuf[2], &wTemp, 2);
    pbSendBuf[2] = 0x60;
    pbSendBuf[4] = (uint8_t) dwTempLen;
    memcpy(&pbSendBuf[5], pbTemp, dwTempLen);

    hex_asc_u(pbSendBuf, pbTemp, dwTempLen + 5);
    dwRet = dwAPDU((char *) pbTemp, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2++;

    return dwRet;
}

uint32_t CREADER::dwInitQC(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};
    char tempdata[1024]{};

    char cErrInfo[1024]{};
    char cErrTxt[1024]{};
    char szTemp1[512]{}, szTemp2[512]{}, szTemp3[512]{};
    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitQC:");

    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwInitQC", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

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

    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s", Tag4F, Tag50, Tag87).c_str());
    strcat_s(szTemp1, sizeof(szTemp1), szTemp3);

    if (iChipType == FM_JAVA_CARD || iChipType == FM_JAVA_9318_CARD) {
        DGI(DGIq9102, sizeof(DGIq9102), "9102", "%s", szTemp1);
    } else {
        strcpy_s(szTemp2, sizeof(szTemp2), TLV(0xBF0C, "%s", szTemp1).c_str());

        memset(szTemp1, 0, sizeof(szTemp1));
        strcpy_s(szTemp1, sizeof(szTemp1), TLV(0xA5, "%s", szTemp2).c_str());
        DGI(DGIq9102, sizeof(DGIq9102), "9102", "%s", szTemp1);
    }

    dwRet = dwLastStroeData(DGIq9102);

    return dwRet;
}

uint32_t CREADER::dwInitDC(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024]{};
    char pbRecvBuf[1024]{};

    char cErrInfo[1024]{};
    char cErrTxt[1024]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitDC:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwInitDC", "");
    fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02x%s", strlen(Tag4F) / 2 - 2, Tag4F + 4);
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwGetSecureDGI();

    dwRet = dwStroeData(DGI0101);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0102);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI0201) > 6) {
        dwRet = dwStroeData(DGI0201);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0202) > 6) {
        dwRet = dwStroeData(DGI0202);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0203) > 6) {
        dwRet = dwStroeData(DGI0203);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0204) > 6) {
        dwRet = dwStroeData(DGI0204);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0205) > 6) {
        dwRet = dwStroeData(DGI0205);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0206) > 6) {
        dwRet = dwStroeData(DGI0206);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0208) > 6) {
        dwRet = dwStroeData(DGI0208);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0301) > 6) {
        dwRet = dwStroeData(DGI0301);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0302) > 6) {
        dwRet = dwStroeData(DGI0302);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0303) > 6) {
        dwRet = dwStroeData(DGI0303);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0304) > 6) {
        dwRet = dwStroeData(DGI0304);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0305) > 6) {
        dwRet = dwStroeData(DGI0305);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0306) > 6) {
        dwRet = dwStroeData(DGI0306);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0307) > 6) {
        dwRet = dwStroeData(DGI0307);
        if (dwRet != 0x0)
            return dwRet;
    }
    dwRet = dwStroeData(DGI0401);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0402);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0403);
    if (dwRet != 0x0)
        return dwRet;

    // dwRet = dwStroeData(DGI0404);
    // if (dwRet != 0x0)	return dwRet;

    dwRet = dwStroeData(DGI0405);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0406);
    if (dwRet != 0x0)
        return dwRet;

    // dwRet = dwStroeData(DGI0407);
    // if (dwRet != 0x0)	return dwRet;

    dwRet = dwStroeData(DGI0408);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI0501) > 6) {
        dwRet = dwStroeData(DGI0501);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0502) > 6) {
        dwRet = dwStroeData(DGI0502);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0503) > 6) {
        dwRet = dwStroeData(DGI0503);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0504) > 6) {
        dwRet = dwStroeData(DGI0504);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0505) > 6) {
        dwRet = dwStroeData(DGI0505);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGI0506) > 6) {
        dwRet = dwStroeData(DGI0506);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI0507) > 6) {
        dwRet = dwStroeData(DGI0507);
        if (dwRet != 0x0)
            return dwRet;
    }

    dwRet = dwStroeData(DGI0D01);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0E01);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103);
    if (dwRet != 0x0)
        return dwRet;
    dwRet = dwStroeData(DGI9102);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9104);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9200);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8201);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8202);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8203);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8204);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8205);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwSecureStroeData(DGI8000);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9000);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI8010) > 16) {
        dwRet = dwSecureStroeData(DGI8010);
        if (dwRet != 0x0)
            return dwRet;

        dwRet = dwStroeData(DGI9010);
        if (dwRet != 0x0)
            return dwRet;
    }

    if (strlen(DGIA001) > 6) {
        dwRet = dwStroeData(DGIA001);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI8020) > 6) {
        dwRet = dwSecureStroeData(DGI8020);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI9020) > 6) {
        dwRet = dwStroeData(DGI9020);
        if (dwRet != 0x0)
            return dwRet;
    }
    dwRet = dwStroeData(DGI9301);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9303);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9307);
    if (dwRet != 0x0)
        return dwRet;

    DGI8100[1] = 0x36;
    DGI8100[2] = 0x30;
    DGI8100[3] = 0x31;
    dwRet = dwSecureStroeData(DGI8100);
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

    dwRet = dwLastStroeData(DGI9300);
    if (dwRet != 0x0)
        return dwRet;
    return dwRet;
}

uint32_t CREADER::dwSetCPLC(uint8_t bSafeLevel, char *bcplc) {
    uint32_t dwRet = 0;
    char pbSendBuf[300]{};
    char pbRecvBuf[400]{};
    char cErrInfo[512]{};
    char cErrTxt[512]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwSetCPLC:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwSetCPLC", "");
    fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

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
    char cModuleName[512]{};
    char cErrInfo[512]{};
    char cErrTxt[512]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwAuthention_KMU:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwAuthention_KMU", "");
    fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

    asc_hex_u((uint8_t *) CARD_KEY, pbKmcKey, 16);

    memset(pbInitVec, 0, 8);
    P1P2 = 0;

    memcpy(pbTermChallenge, "\x20\x21\x22\x23\x24\x25\x26\x27", 8);

    memcpy(pbSendBuf, "\x80\x50\x01\x0\x8", 5);
    memcpy(pbSendBuf + 5, pbTermChallenge, 8);
    bSendBufLen = 13;

    dwTempLen = bSendBufLen;
    memset(tempapdu, 0, sizeof(tempapdu));
    hex_asc_u(pbSendBuf, tempapdu, dwTempLen);
    dwRet = CardCommand((char *) tempapdu, szResp, sizeof(szResp));
    if (dwRet != 0x0)
        return dwRet;
    asc_hex_u((uint8_t *) szResp, pbSendBuf, strlen(szResp) / 2);

    memcpy(pbKeyData, pbSendBuf, 10);
    bAlgSCP = pbSendBuf[11];
    memcpy(pbCardChallenge, &pbSendBuf[12], 8);
    memcpy(pbCardCryto, &pbSendBuf[20], 8);

    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(szKeyData, sizeof(szKeyData), szTemp);
    // enc子密钥和过程密钥

    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, pbCardKeyEnc);

    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);
    // mac子密钥
    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, pbCardKeyMac);

    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);
    // dek子密钥
    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKmcKey, pbSendBuf, 16, pbCardKeyDek);

    if (bAlgSCP == 1) {
        memcpy(pbSendBuf, pbCardChallenge + 4, 4);
        memcpy(pbSendBuf + 4, pbTermChallenge, 4);
        memcpy(pbSendBuf + 8, pbCardChallenge, 4);
        memcpy(pbSendBuf + 12, pbTermChallenge + 4, 4);
        TriDesEncrypt(pbCardKeyEnc, pbSendBuf, 16, pbCardKeyEncSk);
        TriDesEncrypt(pbCardKeyMac, pbSendBuf, 16, pbCardKeyMacSk);
        memcpy(pbCardKeyDekSk, pbCardKeyDek, 16);
    } else if (bAlgSCP == 2) {
        memset(pbSendBuf, 0, 16);
        memcpy(pbSendBuf, "\x01\x82", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(pbCardKeyEnc, pbInit, pbSendBuf, 16, pbCardKeyEncSk);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x01", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(pbCardKeyMac, pbInit, pbSendBuf, 16, pbCardKeyMacSk);
        memset(pbSendBuf, 0, 16);
        memset(pbInit, 0, 16);
        memcpy(pbSendBuf, "\x01\x81", 2);
        memcpy(pbSendBuf + 2, pbCardChallenge, 2);
        TriDesEncryptCBC(pbCardKeyDek, pbInit, pbSendBuf, 16, pbCardKeyDekSk);
    }

    // verify cardcryto
    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbTermChallenge, 8);
    memcpy(pbSendBuf + 8, pbCardChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
    TriDesEncryptCBC(pbCardKeyEncSk, pbInit, pbSendBuf, 24, pbRecvBuf);
    if (memcmp(&pbRecvBuf[16], pbCardCryto, 8) != 0)
        return 2;

    memset(pbInit, 0, 16);
    memcpy(pbSendBuf, pbCardChallenge, 8);
    memcpy(pbSendBuf + 8, pbTermChallenge, 8);
    memcpy(pbSendBuf + 16, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
    TriDesEncryptCBC(pbCardKeyEncSk, pbInit, pbSendBuf, 24, pbRecvBuf);

    memcpy(pbSendBuf, "\x84\x82\x0\x0\x10", 5);
    pbSendBuf[2] = bSafeLevel;
    memcpy(pbSendBuf + 5, &pbRecvBuf[16], 8);

    memcpy(pbTemp, pbSendBuf, 13);
    memcpy(pbTemp + 13, "\x80\x0\x0", 3);
    iMacCBC(pbCardKeyMacSk, bAlgSCP, pbTemp, 13, pbInitVec, pbRecvBuf);

    memcpy(pbInitVec, pbRecvBuf, 8);

    memcpy(pbSendBuf + 13, pbInitVec, 8);

    bSendBufLen = 21;

    dwTempLen = bSendBufLen;
    memset(tempapdu, 0, sizeof(tempapdu));
    hex_asc_u(pbSendBuf, tempapdu, dwTempLen);
    dwRet = CardCommand((char *) tempapdu, szResp, sizeof(szResp));

    bSafe = bSafeLevel;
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

    char cErrInfo[1024]{};
    char cErrTxt[1024]{};
    uint8_t pbTermChallenge[512]{};
    strcpy_s(cModuleName, sizeof(cModuleName), "dwChangeKey_JAVA:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwChangeKey_JAVA", "");
    fnWriteLogType(m_nChannelHandle, NORMAL_LEVEL, cModuleName, 0, cErrTxt, cErrInfo);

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
    asc_hex_u((uint8_t *) pbRecvBuf, pbSendBuf, strlen((char *) pbRecvBuf) / 2);
    memcpy(pbKeyData, pbSendBuf, 10);

    dwRet = dwAuthention_KMU(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    asc_hex_u((uint8_t *) "404142434445464748494A4B4C4D4E4F", pbKMUKey, 16);
    // enc子密钥
    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(szKeyData, sizeof(szKeyData), szTemp);
    asc_hex_u((uint8_t *) szTemp, (uint8_t *) pbSendBuf, 16);
    TriDesEncrypt(pbKMUKey, (uint8_t *) pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbKMUKey, pbInit, 8, pbCkv);
    hex_asc_u(pbCkv, (uint8_t *) szTempchk, 3);

    TriDesEncrypt(pbCardKeyDekSk, pbKMUKey, 16, (uint8_t *) pbSendBuf);
    hex_asc_u((uint8_t *) pbSendBuf, (uint8_t *) szKmuCipher, 16);

    strcpy_s(szPutKeyBuf, sizeof(szPutKeyBuf), "018010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // mac子密钥
    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);
    asc_hex_u((uint8_t *) szTemp, (uint8_t *) pbSendBuf, 16);
    TriDesEncrypt(pbKMUKey, (uint8_t *) pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbKMUKey, pbInit, 8, pbCkv);
    hex_asc_u(pbCkv, (uint8_t *) szTempchk, 3);

    TriDesEncrypt(pbCardKeyDekSk, pbKMUKey, 16, pbSendBuf);
    hex_asc_u(pbSendBuf, (uint8_t *) szKmuCipher, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // dek子密钥
    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);
    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbKMUKey, pbInit, 8, pbCkv);
    hex_asc_u(pbCkv, (uint8_t *) szTempchk, 3);

    TriDesEncrypt(pbCardKeyDekSk, pbKMUKey, 16, pbSendBuf);
    hex_asc_u(pbSendBuf, (uint8_t *) szKmuCipher, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);
    //
    // 	memcpy(pbSendBuf, "\x80\xD8\x1\x81\x43", 5);
    // 	bSendBufLen = strlen(szPutKeyBuf) / 2;
    // 	pbSendBuf[4] = bSendBufLen;

    //	asc_hex_u((uint8_t*)szPutKeyBuf, &pbSendBuf[5], bSendBufLen);

    memset(pbSendBuf, 0, sizeof(pbSendBuf));

    sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "80D80181%02x%s", strlen(szPutKeyBuf) / 2, szPutKeyBuf);

    dwRet = dwAPDU((char *) pbSendBuf, (char *) pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2++;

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

    char cErrInfo[1024]{};
    char cErrTxt[1024]{};
    uint8_t pbTermChallenge[512]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwPutKey:");
    sprintf_s((char *) cErrTxt, sizeof(cErrTxt), "dwPutKey", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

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
    asc_hex_u((uint8_t *) pbRecvBuf, pbSendBuf, strlen((char *) pbRecvBuf) / 2);
    memcpy(pbKeyData, pbSendBuf, 10);

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    asc_hex_u((uint8_t *) CARD_KEY, pbKMUKey, 16);

    // enc子密钥
    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F001");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F01");
    strcpy_s(szKeyData, sizeof(szKeyData), szTemp);
    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbCardKey, pbInit, 8, pbCkv);
    hex_asc_u(pbCkv, (uint8_t *) szTempchk, 3);

    TriDesEncrypt(pbCardKeyDekSk, pbCardKey, 16, pbSendBuf);
    hex_asc_u(pbSendBuf, (uint8_t *) szKmuCipher, 16);

    strcpy_s(szPutKeyBuf, sizeof(szPutKeyBuf), "018010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // mac子密钥
    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F002");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F02");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);
    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbCardKey, pbInit, 8, pbCkv);
    hex_asc_u(pbCkv, (uint8_t *) szTempchk, 3);

    TriDesEncrypt(pbCardKeyDekSk, pbCardKey, 16, pbSendBuf);
    hex_asc_u(pbSendBuf, (uint8_t *) szKmuCipher, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    // dek子密钥
    memset(szKeyData, 0, sizeof(szKeyData));
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp, 6);
    strcat_s(szTemp, sizeof(szTemp), "F003");
    hex_asc_u(pbKeyData + 4, (uint8_t *) szTemp + 16, 6);
    strcat_s(szTemp, sizeof(szTemp), "0F03");
    strcat_s(szKeyData, sizeof(szKeyData), szTemp);
    asc_hex_u((uint8_t *) szTemp, pbSendBuf, 16);
    TriDesEncrypt(pbKMUKey, pbSendBuf, 16, pbCardKey);

    TriDesEncrypt(pbCardKey, pbInit, 8, pbCkv);
    hex_asc_u(pbCkv, (uint8_t *) szTempchk, 3);

    TriDesEncrypt(pbCardKeyDekSk, pbCardKey, 16, pbSendBuf);
    hex_asc_u(pbSendBuf, (uint8_t *) szKmuCipher, 16);

    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "8010");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szKmuCipher);
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), "03");
    strcat_s(szPutKeyBuf, sizeof(szPutKeyBuf), szTempchk);

    memset(pbSendBuf, 0, sizeof(pbSendBuf));

    sprintf_s((char *) pbSendBuf, sizeof(pbSendBuf), "80D80181%02x%s", strlen(szPutKeyBuf) / 2, szPutKeyBuf);

    dwRet = dwAPDU((char *) pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet == 0x0)
        P1P2++;

    return dwRet;
}
