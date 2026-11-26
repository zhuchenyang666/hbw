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

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_DT:");
    sprintf_s(static_cast<char *>(cErrTxt), sizeof(cErrTxt), "dwInstall_DT", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    // 	hex_asc_u(&m_pbAID[0][1], (uint8_t*)szAID, m_pbAID[0][0]);
    // 	strcpy_s(Tag4F, sizeof(Tag4F), "4F");
    // 	hex_asc_u(&m_pbAID[0][0], (uint8_t*)Tag4F + 2, m_pbAID[0][0] + 1);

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
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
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

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_DT_SB:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInstall_DT_SB", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    // 	hex_asc_u(&m_pbAID[0][1], (uint8_t*)szAID, m_pbAID[0][0]);
    // 	strcpy_s(Tag4F, sizeof(Tag4F), "4F");
    // 	hex_asc_u(&m_pbAID[0][0], (uint8_t*)Tag4F + 2, m_pbAID[0][0] + 1);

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
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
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

    char cErrInfo[1024] = {0};
    char cErrTxt[1024] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitEC_DTJAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitEC_DTJAVA", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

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

uint32_t CREADER::dwInitQC_DTJAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};
    char tempdata[1024] = {0};

    char cErrInfo[1024] = {0};
    char cErrTxt[1024] = {0};
    char szTemp1[512] = {0}, szTemp2[512] = {0};
    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitQC_DTJAVA:");

    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitQC_DTJAVA", "");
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
    strcpy_s(szTemp1, sizeof(szTemp1), TLV(0x61, "%s%s%s", Tag4F, Tag50, "870101").c_str());

    strcpy_s(szTemp2, sizeof(szTemp2), TLV(0xBF0C, "%s", szTemp1).c_str());
    DGI(DGIq9102, sizeof(DGIq9102), "9102", "%s", TLV(0xA5, "%s", szTemp2).c_str());

    dwRet = dwLastStroeData(DGIq9102);

    return dwRet;
}

uint32_t CREADER::dwInitDC_DT(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};

    char cErrInfo[1024] = {0};
    char cErrTxt[1024] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitDC_DT:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitDC_DT", "");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02x%s", strlen(Tag4F) / 2 - 2, Tag4F + 4);
    dwRet = CardCommand(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwAuthention(bSafeLevel);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwGetSecureDGI();
    if (dwRet != 0)
        return dwRet;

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

    dwRet = dwStroeData(DGI9104);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9102);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9200);
    if (dwRet != 0x0)
        return dwRet;

    // 大唐UICS需要写入DGI9209
    strcpy_s(DGI9209, sizeof(DGI9209), "92090D9F100A07020103000000010A06");
    dwRet = dwStroeData(DGI9209);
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

    if (strlen(DGI8010) > 6) {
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

    DGI9201[1] = 0x32;
    DGI9201[2] = 0x30;
    DGI9201[3] = 0x31;
    dwRet = dwStroeData(DGI9201);
    if (dwRet != 0x0)
        return dwRet;

    DGI9105[1] = 0x31;
    DGI9105[2] = 0x30;
    DGI9105[3] = 0x35;
    dwRet = dwStroeData(DGI9105);
    if (dwRet != 0x0)
        return dwRet;

    DGI9303[1] = 0x32;
    DGI9303[2] = 0x30;
    DGI9303[3] = 0x34;
    dwRet = dwStroeData(DGI9303);
    if (dwRet != 0x0)
        return dwRet;

    DGI9307[1] = 0x32;
    DGI9307[2] = 0x30;
    DGI9307[3] = 0x38;
    dwRet = dwStroeData(DGI9307);
    if (dwRet != 0x0)
        return dwRet;

    DGI8100[1] = 0x33;
    DGI8100[2] = 0x30;
    DGI8100[3] = 0x32;
    dwRet = dwSecureStroeData(DGI8100);
    if (dwRet != 0x0)
        return dwRet;

    if (strlen(DGI8001) > 6) {
        DGI8001[2] = 0x30;
        DGI8001[3] = 0x32;
        dwRet = dwSecureStroeData(DGI8001);
        if (dwRet != 0x0)
            return dwRet;
    }
    if (strlen(DGI9001) > 6) {
        DGI9001[2] = 0x30;
        DGI9001[3] = 0x32;
        dwRet = dwLastStroeData(DGI9001);
        if (dwRet != 0x0)
            return dwRet;
    }

    return dwRet;
}