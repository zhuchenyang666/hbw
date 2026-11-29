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

    char cInfo[512];

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInstall_FM1280_JAVA", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02x%s", strlen(Tag4F_) / 2, Tag4F_);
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
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F_ + 4) / 2, Tag4F_ + 4);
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

    char cInfo[1024] = {0};

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInitDC_FM_JAVA", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02x%s", strlen(Tag4F_) / 2 - 2, Tag4F_ + 4);
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwGetSecureDGI();

    // dwRet = dwStroeData("FD01010F");
    // if (dwRet != 0x0)	return dwRet;

    dwRet = dwStroeData(DGI0101_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0102_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0201_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0202_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0203_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0204_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0205_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0206_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0301_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0302_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0303_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0304_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0305_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0401_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0402_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0403_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0404_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0405_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0406_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0407_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0501_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0502_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0503_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0504_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0505_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0506_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0507_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0D01_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0E01_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9102_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9104_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9200_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207_);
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

        dwRet = dwSecureStroeData(DGI8020_);
        if (dwRet != 0x0)
            return dwRet;

        dwRet = dwStroeData(DGI9020_);
        if (dwRet != 0x0)
            return dwRet;
    }

    // 国密
    DGI9201_[1] = 0x32;
    DGI9201_[2] = 0x31;
    DGI9201_[3] = 0x30;
    dwRet = dwStroeData(DGI9201_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9105_[1] = 0x31;
    DGI9105_[2] = 0x31;
    DGI9105_[3] = 0x34;
    dwRet = dwStroeData(DGI9105_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9211_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9303_[1] = 0x32;
    DGI9303_[2] = 0x31;
    DGI9303_[3] = 0x33;
    dwRet = dwStroeData(DGI9303_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9307_[1] = 0x32;
    DGI9307_[2] = 0x31;
    DGI9307_[3] = 0x37;
    dwRet = dwStroeData(DGI9307_);
    if (dwRet != 0x0)
        return dwRet;

    DGI8100_[1] = 0x31;
    DGI8100_[2] = 0x30;
    DGI8100_[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8100_);
    if (dwRet != 0x0)
        return dwRet;

    DGI8001_[1] = 0x30;
    DGI8001_[2] = 0x33;
    DGI8001_[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8001_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9001_[1] = 0x30;
    DGI9001_[2] = 0x33;
    DGI9001_[3] = 0x30;
    dwRet = dwLastStroeData(DGI9001_);
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}
