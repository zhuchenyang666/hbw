#include <cstdint>
#include <cstdio>
#include "READER.h"
#include "CardCrypto.h"

uint32_t CREADER::dwInstall_THDJAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_THDJAVA:");
    sprintf_s(cErrTxt, sizeof(cErrTxt), "dwInstall_THDJAVA");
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

    // Install PSE

    strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E5053450DF062732E50424F432E505345010E315041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E5053450DF062732E50424F432E505345010E325041592E5359532E4444463031010002C90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID

    strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E4150500DF062732E50424F432E41505001");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
    strcat_s(szTemp, sizeof(szTemp), "010004C9028A0100");
    // strcat_s(szTemp, sizeof(szTemp), "010004C902008000");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInstall_THD_E304_JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024]{};

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_THD_E304_JAVA:");
    sprintf_s(cErrTxt, sizeof(cErrTxt), "dwInstall_THD_E304_JAVA");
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

    // Install PSE

    strcpy_s(szTemp, sizeof(szTemp), "07D15600002745440AD15600002745445053450E315041592E5359532E4444463031010002c90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    strcpy_s(szTemp, sizeof(szTemp), "07D15600002745440AD15600002745445053450E325041592E5359532E4444463031010002c90000");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));

    // Install AID

    strcpy_s(szTemp, sizeof(szTemp), "07D156000027454408D156000027454401");
    bSendBufLen = strlen(szTemp);
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02llX%s", strlen(Tag4F + 4) / 2, Tag4F + 4);
    strcat_s(szTemp, sizeof(szTemp), "011006C904000002A200");
    // strcat_s(szTemp, sizeof(szTemp), "010004C902008000");
    bSendBufLen = strlen(szTemp);
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02x%s", bSendBufLen / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInstall_THD89JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;
    uint32_t dwTempLen = 0;
    uint8_t bSendBufLen = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];
    char szTemp[1024];

    char cErrInfo[1024];
    cErrInfo[0] = '\0';
    char cErrTxt[1024];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInstall_THDJAVA:");
    sprintf_s(cErrTxt, sizeof(cErrTxt), "dwInstall_THDJAVA");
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

    // 	//Install PSE
    //
    // 	strcpy_s(szTemp, sizeof(szTemp),
    // "0CF062732E50424F432E5053450DF062732E50424F432E505345010E315041592E5359532E4444463031010002C90000");
    // 	sprintf_s(pbSendBuf, sizeof(pbSendBuf),"80E60C00%02x%s",strlen(szTemp)/2,szTemp);
    // 	dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    // 	if (dwRet != 0x0)	return dwRet;
    //
    // 	//Install PPSE
    // 	strcpy_s(szTemp, sizeof(szTemp),
    // "0CF062732E50424F432E5053450DF062732E50424F432E505345010E325041592E5359532E4444463031010002C90000");
    // 	sprintf_s(pbSendBuf, sizeof(pbSendBuf),"80E60C00%02x%s",strlen(szTemp)/2,szTemp);
    // 	dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    //
    // 	//Install AID
    //
    // 	strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E4150500DF062732E50424F432E41505001");
    // 	bSendBufLen = strlen(szTemp);
    // 	sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F+4)/2, Tag4F+4);
    // 		strcat_s(szTemp, sizeof(szTemp), "010003C9018A00");
    // 	//strcat_s(szTemp, sizeof(szTemp), "010004C902008000");
    // 	bSendBufLen = strlen(szTemp);
    // 	sprintf_s(pbSendBuf, sizeof(pbSendBuf),"80E60C00%02x%s",bSendBufLen / 2,szTemp);
    // 	dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    // 	if (dwRet != 0x0)	return dwRet;

    // 同方芯片：根据GP规范的要求，辅助安全域采用授权管理时，安装指令需要携带TOKEN值
    // Install PSE
    memset(szTemp, 0, 1024);
    strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E5053450DF062732E50424F432E505345010E315041592E5359532E4444463031010002C90080218"
             "F9D018A483602C0A1CD307ACC6CB2848CFEE6CD69D942E0672B75ECF3C55862F1A69FA21C5A9D6B1F7E0D2312AEE1C13887"
             "B9A6B7E832BBAA62507A29529BD8F81068DE4895092129489C7CFC5867431041BE1B8A5F34CBB1B02CF4C00AED82FDFBAE7"
             "1A6015FAD4FEB2EE19AA48C91C635A1FECC39AD30B3108BDB04AECD");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install PPSE
    memset(szTemp, 0, 1024);
    strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E5053450DF062732E50424F432E505345010E325041592E5359532E4444463031010002C9008010A"
             "5066793998880D0F7D7BE04D1DF30FCE3C3771B11266FE2F14D9BA20DEB7C77DA7EE42CE28814622402D118A4587A14E595"
             "B65617EDF97B56CB05EBEF6944CA07A37319654B99A55A85ED9DB7A677840E7B63B5085B488858E67B369E5B8CD4C987D32"
             "06190F8EB018DF2F49544855694FA26F43FD664ED9336349D404851");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    // Install AID
    memset(szTemp, 0, 1024);
    strcpy_s(szTemp, sizeof(szTemp), "0CF062732E50424F432E4150500DF062732E50424F432E4150500108A000000333010101010004C9028A0180209691452D8"
             "F0258487C4389937F4F89FACBDCBB29D872AF0DCEA2B59480DEF31ABC38CAB53FEB2822DCD231794E104D15DFE9CAF913B0"
             "B754E3E3996728A31D4A8B6DE00068FEFE606548D98B9A61A1973929ABD62E5528CEBA8921A9286146388442D05ECBCBA87"
             "E4A702E813706A26CD91ACB618D36805BDE996FE4E3FD16");
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E60C00%02llx%s", strlen(szTemp) / 2, szTemp);
    dwRet = dwAPDU(pbSendBuf, pbRecvBuf, sizeof(pbRecvBuf));
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInitDC_THDJAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];

    char cErrInfo[512];
    cErrInfo[0] = '\0';
    char cErrTxt[512];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitDC_THDJAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitDC_THDJAVA");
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

    dwRet = dwStroeData(DGI0404);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0405);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0406);
    if (dwRet != 0x0)
        return dwRet;

    // dwRet = dwStroeData(DGI0407);
    // if (dwRet != 0x0)	return dwRet;

    // dwRet = dwStroeData(DGI0408);
    // if (dwRet != 0x0)	return dwRet;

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

    if (strlen(DGIA001) > 16) {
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
    DGI9300[1] = 0x32;
    DGI9300[2] = 0x30;
    DGI9300[3] = 0x31;
    dwRet = dwStroeData(DGI9300);
    if (dwRet != 0x0)
        return dwRet;

    DGI9301[1] = 0x31;
    DGI9301[2] = 0x30;
    DGI9301[3] = 0x35;
    dwRet = dwStroeData(DGI9301);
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

    DGI8100[1] = 0x34;
    DGI8100[2] = 0x30;
    DGI8100[3] = 0x32;
    dwRet = dwSecureStroeData(DGI8100);
    if (dwRet != 0x0)
        return dwRet;

    // 	DGI8030[1] = 0x34;
    // 	DGI8030[2] = 0x30;
    // 	DGI8030[3] = 0x30;
    // 	dwRet = dwSecureStroeData(DGI8030);
    // 	if (dwRet != 0x0)	return dwRet;
    //
    //     DGI9030[2] = 0x30;
    // 	DGI9030[3] = 0x33;
    // 	dwRet = dwLastStroeData(DGI9030);
    // 	if (dwRet != 0x0)	return dwRet;

    return dwRet;
}

uint32_t CREADER::dwInitDC_THD89JAVA(uint8_t bSafeLevel) {
    uint32_t dwRet = 0;

    char pbSendBuf[1024];
    char pbRecvBuf[1024];

    char cErrInfo[512];
    cErrInfo[0] = '\0';
    char cErrTxt[512];

    strcpy_s(cModuleName, sizeof(cModuleName), "dwInitDC_THD89JAVA:");
    sprintf_s((char *)cErrTxt, sizeof(cErrTxt), "dwInitDC_THD89JAVA");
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

    DGI8100[1] = 0x35;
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

    DGI8001[1] = 0x34;
    DGI8001[2] = 0x30;
    DGI8001[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8001);
    if (dwRet != 0x0)
        return dwRet;

    DGI9001[1] = 0x34;
    DGI9001[2] = 0x30;
    DGI9001[3] = 0x30;
    dwRet = dwLastStroeData(DGI9001);
    if (dwRet != 0x0)
        return dwRet;

    return dwRet;
}

// uint32_t CREADER::dwGetSecureDGI_THD()
// {
// 	uint8_t	pbSendBuf[1024] {}, pbRecvBuf[1024] {};
// 	uint8_t	bSendBufLen = 0;
// 	uint8_t	pbTemp[1024] {};
// 	uint8_t	pbInit[16] {};
// 	char	szTemp[1024] {};
// 	char	szTemp1[1024] {};
// 	char     cErrInfo[512]    {};
// 	char     cErrTxt[512]     {};
// 	uint8_t    pbTemp1[1024]   {};
// 	uint8_t	pbKey[512]     {};
// 	int32_t     iRet           = 0;
// 	char     cModuleName[1024] {};
//
//
// 	strcpy_s(cModuleName, sizeof(cModuleName),"bGetSecureDGI_HD:");
// 	sprintf_s(cErrTxt, sizeof(cErrTxt),"%s","bGetSecureDGI_HD");
// 	fnWriteLogType(m_nChannelHandle,1,cModuleName,0,cErrTxt,cErrInfo);
//
// 	//国密算法SM
// 	bSendBufLen = 0x20;
// 	asc_hex_u((uint8_t*)SEF02, pbSendBuf, bSendBufLen);
// 	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	bSendBufLen = bSendBufLen +8;
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	strcat_s(DGI8100, sizeof(DGI8100),"8100");
// 	sprintf_s(DGI8100+4, sizeof(DGI8100) - 4, "%02x", bSendBufLen);
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8100+6, bSendBufLen);
//
// 	asc_hex_u((uint8_t*)SEF04, pbSendBuf, 16);
// 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp,(char*)pbSendBuf); //国密算法
//
// 	asc_hex_u((uint8_t*)SEF08, pbSendBuf+16, 16);
// 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+3,(char*)pbSendBuf+16);
//
// 	asc_hex_u((uint8_t*)SEF06, pbSendBuf+32, 16);
// 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+6,(char*)pbSendBuf+32);
//
// 	char GM_CKV[40]={0};
// 	hex_asc_u(pbTemp, (uint8_t*)GM_CKV, 9);
//
// 	DGI(DGI9030, sizeof(DGI9030), "9030",  "%s", GM_CKV);
//
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 48, pbRecvBuf);
// 	strcat_s(DGI8030, sizeof(DGI8030), "803030");
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8030+6, 48);
//
//
// 	memset(pbTemp,0,sizeof(pbTemp));
// 	asc_hex_u((uint8_t*)EMV_UDK, pbSendBuf, 16);
// 	asc_hex_u((uint8_t*)EMV_UDK_mac, pbSendBuf+16, 16);
// 	asc_hex_u((uint8_t*)EMV_UDK_enc, pbSendBuf+32, 16);
//
// 	TriDesEncrypt(pbSendBuf, pbInit, 8, pbTemp);
// 	memset(pbInit, 0, 10);
// 	TriDesEncrypt(&pbSendBuf[16], pbInit, 8, &pbTemp[3]);
// 	memset(pbInit, 0, 10);
// 	TriDesEncrypt(&pbSendBuf[32], pbInit, 8, &pbTemp[6]);
// 	hex_asc_u(pbTemp, (uint8_t*)EMV_CKV, 9);
//
// 	memset(DGI9000,0,sizeof(DGI9000));
// 	DGI(DGI9000, sizeof(DGI9000), "9000",  "%s", EMV_CKV);
//
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 48, pbRecvBuf);
// 	strcat_s(DGI8000, sizeof(DGI8000), "30");
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8000+6, 48);
//
// 	if (strlen(EMV_PIN_Value) > 6)
// 	{
// 		asc_hex_u((uint8_t*)EMV_PIN_Value, pbSendBuf, 8);
// 		TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, 8, pbRecvBuf);
// 		strcat_s(DGI8010, sizeof(DGI8010), "08");
// 		hex_asc_u(pbRecvBuf, (uint8_t*)DGI8010+6, 8);
// 		if (strlen(EMV_PIN_TryLimit) > 0)
// 		{
// 			strcpy_s(DGI9010, sizeof(DGI9010), "901002");
// 			strcat_s(DGI9010, sizeof(DGI9010),EMV_PIN_TryLimit);
// 			strcat_s(DGI9010, sizeof(DGI9010),EMV_PIN_TryLimit);
// 		}
// 		else
// 		{
// 			strcpy_s(DGI9010, sizeof(DGI9010), "9010020303");
// 		}
//
// 	}
//
//
// 	bSendBufLen = strlen(ICC_RSA_Qinv)/2;
// 	asc_hex_u((uint8_t*)ICC_RSA_Qinv, pbSendBuf, bSendBufLen);
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8201+4, sizeof(DGI8201) - 4, "%02x", bSendBufLen);
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8201+6, bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_dq)/2;
// 	asc_hex_u((uint8_t*)ICC_RSA_dq, pbSendBuf, bSendBufLen);
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8202+4, sizeof(DGI8202) - 4, "%02x", bSendBufLen);
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8202+6, bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_dp)/2;
// 	asc_hex_u((uint8_t*)ICC_RSA_dp, pbSendBuf, bSendBufLen);
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8203+4, sizeof(DGI8203) - 4, "%02x", bSendBufLen);
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8203+6, bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_Q)/2;
// 	asc_hex_u((uint8_t*)ICC_RSA_Q, pbSendBuf, bSendBufLen);
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8204+4, sizeof(DGI8204) - 4, "%02x", bSendBufLen);
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8204+6, bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_P)/2;
// 	asc_hex_u((uint8_t*)ICC_RSA_P, pbSendBuf, bSendBufLen);
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(pbCardKeyDekSk, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8205+4, sizeof(DGI8205) - 4, "%02x", bSendBufLen);
// 	hex_asc_u(pbRecvBuf, (uint8_t*)DGI8205+6, bSendBufLen);
//
// 	if (strlen(DGI8020)>6)
// 	{
// 		asc_hex_u((uint8_t*)szTranKey, pbKey, 16);
// 		bSendBufLen = strlen(&DGI8020[6]) / 2;
// 		asc_hex_u((uint8_t*)&DGI8020[6], pbTemp, bSendBufLen);
// 		TriDesDecrypt(pbKey, pbTemp, bSendBufLen, pbTemp1);
//
// 		hex_asc_u(pbTemp1, (uint8_t*)szTemp, bSendBufLen);
// 		sprintf_s(cErrTxt, sizeof(cErrTxt),"8020数据明文：%s",szTemp);
// 		fnWriteLogType(m_nChannelHandle,DTATADEAL_LEVEL,cModuleName,0x8020,cErrTxt,cErrInfo);
//
// 		TriDesEncrypt(pbCardKeyDekSk, pbTemp1, bSendBufLen, pbRecvBuf);
// 		sprintf_s(DGI8020+4, sizeof(DGI8020) - 4, "%02x", bSendBufLen);
// 		hex_asc_u(pbRecvBuf, (uint8_t*)DGI8020+6, bSendBufLen);
//
//
// 		for (int32_t i=0;i<bSendBufLen/16;i++)
// 		{
// 			memset(pbInit, 0, 10);
// 			TriDesEncrypt(&pbTemp1[16*i], pbInit, 8, &pbTemp[i*3]);
// 		}
//
// 		hex_asc_u(pbTemp, (uint8_t*)EMV_CKV, bSendBufLen/16 * 3);
// 		DGI(DGI9020, sizeof(DGI9020), "9020",  "%s", EMV_CKV);
// 	}
//
// 	strcpy_s(QTag94, sizeof(QTag94),  "940810080A0118010300");
//
//
// 	DGI(DGI9207, sizeof(DGI9207), "9207", "%s%s%s", QTag82 , QTag94 ,QTag9F10);
//
// 	return 0;
// }
