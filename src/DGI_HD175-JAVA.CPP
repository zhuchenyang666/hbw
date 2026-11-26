#include <cstdint>
#include <cstdio>
#include "READER.h"
#include "CardCrypto.h"

uint32_t CREADER::dwInstall_HD01Plus293_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[512];
    cErrInfo[0] = '\0';
    char cErrTxt[512];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_HD01Plus293_JAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInstall_HD01Plus293_JAVA", "");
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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02llx%s", strlen(Tag4F) / 2, Tag4F);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID
    strcpy_s(szTemp, sizeof(szTemp), "06A0000003330107A0000003330101");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02llX%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
    strcat_s(szTemp, sizeof(szTemp), "010004C902F30B00");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp), "05315041592E0E315041592E5359532E44444630310E315041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "05315041592E0E315041592E5359532E44444630310E325041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInstall_HDV0198_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[512];
    cErrInfo[0] = '\0';
    char cErrTxt[512];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_HDV0198_JAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInstall_HDV0198_JAVA");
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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02llx%s", strlen(Tag4F) / 2, Tag4F);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID
    strcpy_s(szTemp, sizeof(szTemp), "0DF16865640065636170706C65740EF16865640065636170706C657401");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02llX%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
    strcat_s(szTemp, sizeof(szTemp), "010004C902F30B00");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp),
           "0DF16865640065636170706C65740EF16865640065636170706C6574010E315041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp),
           "0DF16865640065636170706C65740EF16865640065636170706C6574010E325041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInstall_PRO_V33B0(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[512];
    cErrInfo[0] = '\0';
    char cErrTxt[512];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_PRO_V33B0:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInstall_PRO_V33B0");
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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02llx%s", strlen(Tag4F) / 2, Tag4F);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID
    strcpy_s(szTemp, sizeof(szTemp), "0DF16865640065636170706C65740EF16865640065636170706C657401");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02llX%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
    strcat_s(szTemp, sizeof(szTemp), "010004C902F30B00");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp), "05315041592E0E315041592E5359532E44444630310E315041592E5359532E4444463031010002c90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "05315041592E0E315041592E5359532E44444630310E325041592E5359532E4444463031010002c90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInstall_HDV3250_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_HD3250:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInstall_HD3250");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    strcpy_s(szAID, sizeof(szAID), &Tag4F[4]);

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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02llx%s", strlen(Tag4F) / 2, Tag4F);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID
    strcpy_s(szTemp, sizeof(szTemp), "0DF16865640065636170706C65740EF16865640065636170706C657401");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%s", &Tag4F[2]);
    strcat_s(szTemp, sizeof(szTemp), "010002C90000");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PSE
    strcpy_s(szTemp, sizeof(szTemp), "05315041592E0E315041592E5359532E44444630310E315041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "05315041592E0E315041592E5359532E44444630310E325041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    return dwRet;
}

uint32_t CREADER::dwInitDC_HD175_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024] = {0};
    char pbRecvBuf[1024] = {0};

    char cErrInfo[1024] = {0};
    char cErrTxt[1024] = {0};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitDC:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitDC");
    fnWriteLogType(m_nChannelHandle, 1, cModuleName, 0, cErrTxt, cErrInfo);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02llx%s", strlen(Tag4F) / 2 - 2, Tag4F + 4);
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

    dwRet = dwStroeData(DGI9200);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9104);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9203);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9207);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9103);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9102);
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

    dwRet = dwSecureStroeData(DGI8000);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9000);
    if (dwRet != 0x0)
        return dwRet;
    // 国密
    DGI9201[1] = 0x32;
    DGI9201[2] = 0x31;
    DGI9201[3] = 0x30;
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

    DGI8100[1] = 0x36;
    DGI8100[2] = 0x30;
    DGI8100[3] = 0x31;
    dwRet = dwSecureStroeData(DGI8100);
    if (dwRet != 0x0)
        return dwRet;

    // 	if (strlen(DGI8401) >6)
    // 	{
    // 		dwRet = dwStroeData(DGI8401);
    // 		if (dwRet != 0x0)	return dwRet;
    // 	}

    if (strlen(DGI8010) > 16) {
        dwRet = dwSecureStroeData(DGI8010);
        if (dwRet != 0x0)
            return dwRet;

        dwRet = dwStroeData(DGI9010);
        if (dwRet != 0x0)
            return dwRet;
    }
    DGI8001[1] = 0x30;
    DGI8001[2] = 0x33;
    DGI8001[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8001);
    if (dwRet != 0x0)
        return dwRet;

    DGI9001[1] = 0x30;
    DGI9001[2] = 0x33;
    DGI9001[3] = 0x30;
    dwRet = dwStroeData(DGI9001);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData("7FFF00");
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}
