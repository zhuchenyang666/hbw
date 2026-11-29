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

    char cInfo[1024];

    sprintf_s(cInfo, sizeof(cInfo), "dwInstall_THDJAVA");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    // 	strcpy_s(Tag4F_, sizeof(Tag4F_), "4F");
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
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F_ + 4) / 2, Tag4F_ + 4);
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

    char cInfo[1024]{};

    sprintf_s(cInfo, sizeof(cInfo), "dwInstall_THD_E304_JAVA");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    // 	strcpy_s(Tag4F_, sizeof(Tag4F_), "4F");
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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02llx%s", strlen(Tag4F_) / 2, Tag4F_);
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
    sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02llX%s", strlen(Tag4F_ + 4) / 2, Tag4F_ + 4);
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

    char cInfo[1024];

    sprintf_s(cInfo, sizeof(cInfo), "dwInstall_THDJAVA");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    // 	strcpy_s(Tag4F_, sizeof(Tag4F_), "4F");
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
    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "80E40000%02llx%s", strlen(Tag4F_) / 2, Tag4F_);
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
    // 	sprintf_s(&szTemp[bSendBufLen], sizeof(szTemp) - bSendBufLen, "%02X%s", strlen(Tag4F_+4)/2, Tag4F_+4);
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

    char cInfo[512];

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInitDC_THDJAVA");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02llx%s", strlen(Tag4F_) / 2 - 2, Tag4F_ + 4);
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

    dwRet = dwStroeData(DGI0404_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0405_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI0406_);
    if (dwRet != 0x0)
        return dwRet;

    // dwRet = dwStroeData(DGI0407_);
    // if (dwRet != 0x0)	return dwRet;

    // dwRet = dwStroeData(DGI0408_);
    // if (dwRet != 0x0)	return dwRet;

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

    if (strlen(DGIA001_) > 16) {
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
    DGI9300_[1] = 0x32;
    DGI9300_[2] = 0x30;
    DGI9300_[3] = 0x31;
    dwRet = dwStroeData(DGI9300_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9301_[1] = 0x31;
    DGI9301_[2] = 0x30;
    DGI9301_[3] = 0x35;
    dwRet = dwStroeData(DGI9301_);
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

    DGI8100_[1] = 0x34;
    DGI8100_[2] = 0x30;
    DGI8100_[3] = 0x32;
    dwRet = dwSecureStroeData(DGI8100_);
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

    char cInfo[512];

    sprintf_s((char *)cInfo, sizeof(cInfo), "dwInitDC_THD89JAVA");
    fnWriteLog_(ChannelHandle_, 1, __FUNCTION__, 0, cInfo, ErrTxt_);

    sprintf_s(pbSendBuf, sizeof(pbSendBuf), "00A40400%02llx%s", strlen(Tag4F_) / 2 - 2, Tag4F_ + 4);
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

    dwRet = dwSecureStroeData(DGI8000_);
    if (dwRet != 0x0)
        return dwRet;

    dwRet = dwStroeData(DGI9000_);
    if (dwRet != 0x0)
        return dwRet;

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

    DGI8100_[1] = 0x35;
    DGI8100_[2] = 0x30;
    DGI8100_[3] = 0x31;
    dwRet = dwSecureStroeData(DGI8100_);
    if (dwRet != 0x0)
        return dwRet;

    // 	if (strlen(DGI8401_) >6)
    // 	{
    // 		dwRet = dwStroeData(DGI8401_);
    // 		if (dwRet != 0x0)	return dwRet;
    // 	}

    if (strlen(DGI8010_) > 16) {
        dwRet = dwSecureStroeData(DGI8010_);
        if (dwRet != 0x0)
            return dwRet;

        dwRet = dwStroeData(DGI9010_);
        if (dwRet != 0x0)
            return dwRet;
    }

    DGI8001_[1] = 0x34;
    DGI8001_[2] = 0x30;
    DGI8001_[3] = 0x30;
    dwRet = dwSecureStroeData(DGI8001_);
    if (dwRet != 0x0)
        return dwRet;

    DGI9001_[1] = 0x34;
    DGI9001_[2] = 0x30;
    DGI9001_[3] = 0x30;
    dwRet = dwLastStroeData(DGI9001_);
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
// 	char     ErrTxt_[512]    {};
// 	char     cInfo[512]     {};
// 	uint8_t    pbTemp1[1024]   {};
// 	uint8_t	pbKey[512]     {};
// 	int32_t     iRet           = 0;
//
//
// 	sprintf_s(cInfo, sizeof(cInfo),"%s","bGetSecureDGI_HD");
// 	fnWriteLog_(ChannelHandle_,1,__FUNCTION__,0,cInfo,ErrTxt_);
//
// 	//国密算法SM
// 	bSendBufLen = 0x20;
// 	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	bSendBufLen = bSendBufLen +8;
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	strcat_s(DGI8100_, sizeof(DGI8100_),"8100");
// 	sprintf_s(DGI8100_+4, sizeof(DGI8100_) - 4, "%02x", bSendBufLen);
//
// 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp,(char*)pbSendBuf); //国密算法
//
// 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+3,(char*)pbSendBuf+16);
//
// 	HB_SM4_ENCRYPTO((char*)pbInit,(char*)pbTemp+6,(char*)pbSendBuf+32);
//
// 	char GM_CKV[40]={0};
//
// 	DGI(DGI9030, sizeof(DGI9030), "9030",  "%s", GM_CKV);
//
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 48, pbRecvBuf);
// 	strcat_s(DGI8030, sizeof(DGI8030), "803030");
//
//
// 	memset(pbTemp,0,sizeof(pbTemp));
//
// 	TriDesEncrypt(pbSendBuf, pbInit, 8, pbTemp);
// 	memset(pbInit, 0, 10);
// 	TriDesEncrypt(&pbSendBuf[16], pbInit, 8, &pbTemp[3]);
// 	memset(pbInit, 0, 10);
// 	TriDesEncrypt(&pbSendBuf[32], pbInit, 8, &pbTemp[6]);
//
// 	memset(DGI9000_,0,sizeof(DGI9000_));
// 	DGI(DGI9000_, sizeof(DGI9000_), "9000",  "%s", EMV_CKV_);
//
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 48, pbRecvBuf);
// 	strcat_s(DGI8000_, sizeof(DGI8000_), "30");
//
// 	if (strlen(EMV_PIN_Value_) > 6)
// 	{
// 		TriDesEncrypt(CardKeyDekSk_, pbSendBuf, 8, pbRecvBuf);
// 		strcat_s(DGI8010_, sizeof(DGI8010_), "08");
// 		if (strlen(EMV_PIN_TryLimit_) > 0)
// 		{
// 			strcpy_s(DGI9010_, sizeof(DGI9010_), "901002");
// 			strcat_s(DGI9010_, sizeof(DGI9010_),EMV_PIN_TryLimit_);
// 			strcat_s(DGI9010_, sizeof(DGI9010_),EMV_PIN_TryLimit_);
// 		}
// 		else
// 		{
// 			strcpy_s(DGI9010_, sizeof(DGI9010_), "9010020303");
// 		}
//
// 	}
//
//
// 	bSendBufLen = strlen(ICC_RSA_Qinv_)/2;
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8201_+4, sizeof(DGI8201_) - 4, "%02x", bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_dq_)/2;
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8202_+4, sizeof(DGI8202_) - 4, "%02x", bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_dp_)/2;
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8203_+4, sizeof(DGI8203_) - 4, "%02x", bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_Q_)/2;
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8204_+4, sizeof(DGI8204_) - 4, "%02x", bSendBufLen);
//
// 	bSendBufLen = strlen(ICC_RSA_P_)/2;
// //	memcpy(pbSendBuf+bSendBufLen, "\x80\x0\x0\x0\x0\x0\x0\x0", 8);
// 	TriDesEncrypt(CardKeyDekSk_, pbSendBuf, bSendBufLen, pbRecvBuf);
// 	sprintf_s(DGI8205_+4, sizeof(DGI8205_) - 4, "%02x", bSendBufLen);
//
// 	if (strlen(DGI8020_)>6)
// 	{
// 		bSendBufLen = strlen(&DGI8020_[6]) / 2;
// 		TriDesDecrypt(pbKey, pbTemp, bSendBufLen, pbTemp1);
//
// 		sprintf_s(cInfo, sizeof(cInfo),"8020数据明文：%s",szTemp);
// 		fnWriteLog_(ChannelHandle_,DTATADEAL_LEVEL,__FUNCTION__,0x8020,cInfo,ErrTxt_);
//
// 		TriDesEncrypt(CardKeyDekSk_, pbTemp1, bSendBufLen, pbRecvBuf);
// 		sprintf_s(DGI8020_+4, sizeof(DGI8020_) - 4, "%02x", bSendBufLen);
//
//
// 		for (int32_t i=0;i<bSendBufLen/16;i++)
// 		{
// 			memset(pbInit, 0, 10);
// 			TriDesEncrypt(&pbTemp1[16*i], pbInit, 8, &pbTemp[i*3]);
// 		}
//
// 		DGI(DGI9020_, sizeof(DGI9020_), "9020",  "%s", EMV_CKV_);
// 	}
//
// 	strcpy_s(QTag94_, sizeof(QTag94_),  "940810080A0118010300");
//
//
// 	DGI(DGI9207_, sizeof(DGI9207_), "9207", "%s%s%s", QTag82_ , QTag94_ ,QTag9F10_);
//
// 	return 0;
// }
