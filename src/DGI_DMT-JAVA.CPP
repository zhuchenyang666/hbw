#include <cstdint>
#include <cstdio>
#include "READER.h"
#include "CCommFuntion.h"

uint32_t CREADER::dwInstall_DT(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cInfo[1024];

    sprintf_s(static_cast<char *>(cInfo), sizeof(cInfo), "dwInstall_DT", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    // 	strcpy_s(Tag4F_, sizeof(Tag4F_), "4F");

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

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp), "09A0000000004348001B09A000000000AA01001B0E315041592E5359532E4444463031010003C9014B00");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "09A0000000004348001B09A000000000AA01001B0E325041592E5359532E4444463031010003C9010E00");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    // Install AID   07A000000000434807A000000000AA0208A000000333010101010008C9066AADF909011000
    // 07A000000000434807A000000000AA0208A00000033301010101000AC9086AADF9090200018000此数值为4.9提供的模块专用，后续提供的模块数值会有变动

    strcpy_s(szTemp, sizeof(szTemp), "09A0000000004348001B09A000000000AA02001B");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F_ + 4) / 2, Tag4F_ + 4);
    strcat_s(szTemp, sizeof(szTemp), "010009C907EE02ADF909020000");

    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInstall_DT_SB(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cInfo[1024];

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInstall_DT_SB", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    // 	strcpy_s(Tag4F_, sizeof(Tag4F_), "4F");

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

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp), "07A000000000434807A000000000AA010E315041592E5359532E4444463031010003C9014300");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "07A000000000434807A000000000AA010E325041592E5359532E4444463031010003C9010600");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    // Install AID   07A000000000434807A000000000AA0208A000000333010101010008C9066AADF909011000
    // 07A000000000434807A000000000AA0208A00000033301010101000AC9086AADF9090200018000此数值为4.9提供的模块专用，后续提供的模块数值会有变动

    strcpy_s(szTemp, sizeof(szTemp), "07A000000000434807A000000000AA02");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F_ + 4) / 2, Tag4F_ + 4);
    strcat_s(szTemp, sizeof(szTemp), "010009C907EE02ADF909020000");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInitEC_DTJAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};
    char tempdata[1024] = {0};

    char cInfo[1024] = {0};

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInitEC_DTJAVA", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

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

uint32_t CREADER::dwInitQC_DTJAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};
    char tempdata[1024] = {0};

    char cInfo[1024] = {0};
    char szTemp1[512] = {0}, szTemp2[512] = {0};

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInitQC_DTJAVA", "");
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
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s", Tag4F_, Tag50_, "870101").c_str());

    strcpy_s(szTemp2, sizeof(szTemp2), TLV(0xBF0C, "%s", szTemp1).c_str());
    DGI(DGIq9102_, sizeof(DGIq9102_), "9102", "%s", TLV(0xA5, "%s", szTemp2).c_str());

    dwRet = dwLastStroeData(DGIq9102_);

    return dwRet;
}

uint32_t CREADER::dwInitDC_DT(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};

    char cInfo[1024] = {0};

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInitDC_DT", "");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02x%s", strlen(Tag4F_) / 2 - 2, Tag4F_ + 4);
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwGetSecureDGI();
    if (dwRet != 0)
        return dwRet;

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

    dwRet = dwStroeData(DGI9104_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9102_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9200_);
    if (dwRet != 0x0)
        return dwRet;

    // 大唐UICS需要写入DGI9209
    strcpy_s(DGI9209_, sizeof(DGI9209_), "92090D9F100A07020103000000010A06");
    dwRet = dwStroeData(DGI9209_);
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

    if (strlen(DGI8010_) > 6) {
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

    DGI9201_[1] = 0x32;
    DGI9201_[2] = 0x30;
    DGI9201_[3] = 0x31;
    dwRet = dwStroeData(DGI9201_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9105_[1] = 0x31;
    DGI9105_[2] = 0x30;
    DGI9105_[3] = 0x35;
    dwRet = dwStroeData(DGI9105_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9303_[1] = 0x32;
    DGI9303_[2] = 0x30;
    DGI9303_[3] = 0x34;
    dwRet = dwStroeData(DGI9303_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9307_[1] = 0x32;
    DGI9307_[2] = 0x30;
    DGI9307_[3] = 0x38;
    dwRet = dwStroeData(DGI9307_);
    if (dwRet != 0x0)
        return dwRet;

    DGI8100_[1] = 0x33;
    DGI8100_[2] = 0x30;
    DGI8100_[3] = 0x32;
    dwRet = dwSecureStroeData(DGI8100_);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI8001_) > 6) {
        DGI8001_[2] = 0x30;
        DGI8001_[3] = 0x32;
        dwRet = dwSecureStroeData(DGI8001_);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI9001_) > 6) {
        DGI9001_[2] = 0x30;
        DGI9001_[3] = 0x32;
        dwRet = dwLastStroeData(DGI9001_);
        if (dwRet != 0x0)
            return dwRet;
    }

    return dwRet;
}