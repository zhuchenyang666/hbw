#include <cstdint>
#include <cstdio>
#include <cstring>
#include "READER.h"

#include "CardCrypto.h"
#include "CDefineFile.h"
#include "CCommFuntion.h"

uint32_t CREADER::dwInstall_FM1280_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[512];
    cErrInfo[0] = '\0';
    char cErrTxt[512];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_FM1280_JAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInstall_FM1280_JAVA", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "%s", "00A4040008A000000003000000");

    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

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

    // DEL PPSE
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E40000104F0E325041592E5359532E4444463031");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // DEL PSE
    strcpy_s(pbSendBuf, sizeof(pbSendBuf), "80E40000104F0E315041592E5359532E4444463031");
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID
    strcpy_s(szTemp, sizeof(szTemp), "0850424F435F4443430B50424F435F4443435F3031");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
    strcat_s(szTemp, sizeof(szTemp), "010203C9010200");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp), "0850424F435F4443430B50424F435F4443435F30310E315041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "0850424F435F4443430B50424F435F4443435F30310E325041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}
uint32_t CREADER::dwInitDC_FM_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};

    char cErrInfo[1024] = {0};
    char cErrTxt[1024] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitDC_FM_JAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitDC_FM_JAVA", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02x%s", strlen(Tag4F) / 2 - 2, Tag4F + 4);
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwGetSecureDGI();

    // dwRet = dwStroeData("FD01010F");
    // if (dwRet != 0x0)	return dwRet;

    dwRet = dwStroeData(DGI0101);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0102);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0201);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0202);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0203);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0204);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0205);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0206);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0301);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0302);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0303);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0304);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0305);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0401);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0402);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0403);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0404);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0405);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0406);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0407);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0501);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0502);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0503);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0504);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0505);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0506);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0507);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0D01);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0E01);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9102);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9104);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9200);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207);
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

        dwRet = dwSecureStroeData(DGI8020);
        if (dwRet != 0x0)
            return dwRet;

        dwRet = dwStroeData(DGI9020);
        if (dwRet != 0x0)
            return dwRet;
    }

    // 国密
    DGI9201[1] = 0x32;
    DGI9201[2] = 0x31;
    DGI9201[3] = 0x30;
    dwRet = dwStroeData(DGI9201);
    if (dwRet != 0x0)
        return dwRet;

    DGI9105[1] = 0x31;
    DGI9105[2] = 0x31;
    DGI9105[3] = 0x34;
    dwRet = dwStroeData(DGI9105);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9211);
    if (dwRet != 0x0)
        return dwRet;

    DGI9303[1] = 0x32;
    DGI9303[2] = 0x31;
    DGI9303[3] = 0x33;
    dwRet = dwStroeData(DGI9303);
    if (dwRet != 0x0)
        return dwRet;

    DGI9307[1] = 0x32;
    DGI9307[2] = 0x31;
    DGI9307[3] = 0x37;
    dwRet = dwStroeData(DGI9307);
    if (dwRet != 0x0)
        return dwRet;

    DGI8100[1] = 0x31;
    DGI8100[2] = 0x30;
    DGI8100[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8100);
    if (dwRet != 0x0)
        return dwRet;

    DGI8001[1] = 0x30;
    DGI8001[2] = 0x33;
    DGI8001[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8001);
    if (dwRet != 0x0)
        return dwRet;

    DGI9001[1] = 0x30;
    DGI9001[2] = 0x33;
    DGI9001[3] = 0x30;
    dwRet = dwLastStroeData(DGI9001);
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}
