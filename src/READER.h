#pragma once
#include <cstdint>
#include "CExterFuntion.h"
#include "HSMInterface.h"

class CREADER {
public:
    //禁用栈区开辟
    CREADER(const CREADER &) = delete;
    CREADER(CREADER &&) = delete;
    CREADER &operator=(const CREADER &) = delete;
    CREADER &operator=(CREADER &&) = delete;

    // 返回静态存储区中的唯一实例，仅用于串行制卡。
    static CREADER &Instance();
    // 每次制卡前在原地址重新构造，恢复成员默认值。
    void ResetData();

    bool InitTag(uint8_t *pTemp1, uint8_t *pBuffer);

    bool bGetTag(uint8_t *pbDataBuf, uint32_t dwDataLen);

    int32_t bApp01(uint8_t *pbData, uint16_t wLen);
    bool bApp02(uint8_t *pbData, uint16_t wLen);
    bool bApp03(uint8_t *pbData, uint16_t wLen);
    bool bApp04(uint8_t *pbData, uint16_t wLen);
    bool bApp05(uint8_t *pbData, uint16_t wLen);
    bool bApp06(uint8_t *pbData, uint16_t wLen);
    int32_t bApp07(uint8_t *pbData, uint16_t wLen);

    uint32_t dwChangeKey_JAVA(uint8_t bSafeLevel);

    uint32_t dwAuthention_KMU(uint8_t bSafeLevel);

    // FM_JAVA_1280
    // uint32_t dwInstall_FM(uint8_t bSafeLevel);
    // uint32_t dwInstall_FM9318(uint8_t bSafeLevel);
    // uint32_t dwInitEC_FM(uint8_t bSafeLevel);
    // uint32_t dwInitQC_FM(uint8_t bSafeLevel);
    // uint32_t dwInitDC_FM(uint8_t bSafeLevel);
    // uint32_t bGetSecureDGI_FM();
    // uint32_t dwAuthention_FM(uint8_t bSafeLevel);

    char DGI9211[512]{};
    char DGI9210[512]{};
    char Tag9F69[512]{};

    uint32_t dwGetCardData_JN(char *szCard_Data, int32_t nBlockLen, uint8_t pData1[10000], uint8_t pData2[10000], uint8_t pData3[10000], uint8_t pData4[10000],
                              uint8_t pData5[10000], uint8_t pData6[10000], uint8_t pData7[10000]);

    bool bGetTag_ZY1(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY2(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY3(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY4(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY5(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY6(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY7(uint8_t *pbDataBuf, uint32_t dwDataLen);

    //uint32_t dwInstall_HD_V168(uint8_t bSafeLevel);
    uint32_t dwGetDGI_HD();
    uint32_t dwInitFile_HD();
    //uint32_t dwInitDC_HD();
    uint32_t dwStroeDataSecure(const char *DGI);
    uint32_t dwAuthention_HD();
    //uint32_t dwGetSecureDGI_HD();
    // HBJAVA

    uint32_t dwLastStroeData(const char *DGI);

    uint32_t dwStroeData(const char *DGI);

    bool bGetDGI();

    uint32_t dwAPDU(const char *pbCmd, char *pbResp, size_t respSize);

    uint32_t CardCommand(const char *pbCmd, char *pbResp, size_t respSize);

    uint32_t dwGetSecureDGI();

    uint32_t dwInitDC(uint8_t bSafeLevel);

    uint32_t dwInitQC(uint8_t bSafeLevel);

    uint32_t dwSecureStroeData(char *DGI);

    uint32_t dwInitEC(uint8_t bSafeLevel);

    uint32_t dwAuthention(uint8_t bSafeLevel);

    uint32_t dwInstall(uint8_t bSafeLevel);

    uint32_t dwGetEcashVersion();

    uint32_t dwSetCPLC(uint8_t bSafeLevel, char *bcplc);

    //	uint32_t dwSetCPLC_GMJS(uint8_t bSafeLevel, char *bcplc);
    uint32_t dwPutKey(uint8_t bSafeLevel);

    // HD-V175-1
    //	uint32_t dwInstall_HD175_JAVA(uint8_t bSafeLevel);
    //	uint32_t dwInstall_HDV209_JAVA(uint8_t bSafeLevel);
    uint32_t dwInitDC_HD175_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_HD01Plus293_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_HDV0198_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_PRO_V33B0(uint8_t bSafeLevel);

    uint32_t dwInstall_HDV3250_JAVA(uint8_t bSafeLevel);

    //	uint32_t dwInstall_GMJS(uint8_t bSafeLevel);
    //	uint32_t dwInitDC_GMJS(uint8_t bSafeLevel);
    //	uint32_t bGetSecureDGI_GMJS();

    // FM
    uint32_t dwInstall_FM1280_JAVA(uint8_t bSafeLevel);

    uint32_t dwInitDC_FM_JAVA(uint8_t bSafeLevel);

    // 大唐
    uint32_t dwInstall_DT(uint8_t bSafeLevel);
    uint32_t dwInstall_DT_SB(uint8_t bSafeLevel);
    uint32_t dwInitEC_DTJAVA(uint8_t bSafeLevel);
    uint32_t dwInitQC_DTJAVA(uint8_t bSafeLevel);
    uint32_t dwInitDC_DT(uint8_t bSafeLevel);
    //	uint32_t dwInstallHH(uint8_t bSafeLevel);
    //	uint32_t dwInitDC_HH(uint8_t bSafeLevel);
    //	uint32_t bGetSecureDGI_HH();

    // THD88
    uint32_t dwInstall_THDJAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_THD_E304_JAVA(uint8_t bSafeLevel);

    uint32_t dwInitDC_THDJAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_THD89JAVA(uint8_t bSafeLevel);

    uint32_t dwInitDC_THD89JAVA(uint8_t bSafeLevel);

    uint32_t dwGetCardData(int32_t iDatalen, uint8_t *pbData, uint8_t *pBuffer);

    char szAID[512]{};
    //写日志回调函数
    WRITELOGTYPE fnWriteLogType{};
    //写卡回调函数
    WRITECARDTYPE fnCardCommand{};
    //加密机
    CHSMInterface m_hsm;
    char cWorkData[128]{};
    char szHsmFile[1054]{};
    const char *szAppName = "server";
    const char *szKeyName = "ConnectType";
    const char *szHsmName = "\\hsm.ini";

    uint32_t iConnectType{0};
    uint32_t iSockId{0};
    char szKeyData[512]{};
    const char *szTranKey = "298A1C61322FBC61F131CD67E0252FBF";
    const char *szTranGMKey = "D5870656A69F4B2E7370FACB02B3A1F1"; // 305567386FE681846BD9494786E93F19
    char szEncCipher[512]{};
    char szMacCipher[512]{};
    char szDekCipher[512]{};
    const char *pbKmc = "404142434445464748494A4B4C4D4E4F";
    uint8_t pbCardKeyEnc[512]{};
    uint8_t pbCardKeyMac[512]{};
    uint8_t pbCardKeyDek[512]{};
    uint8_t pbCardKeyEncSk[512]{};
    uint8_t pbCardKeyMacSk[512]{};
    uint8_t pbCardKeyDekSk[512]{};
    char TagDF4D[512]{};
    char ECTag94[512]{};
    char DGIq0101[512]{};
    uint16_t P1P2{0};
    uint8_t bSafe{0};
    uint8_t bAlgSCP{0};

    bool bIsAuth{false};
    bool bIsUDK{false};
    uint8_t pbInitVec[512]{};
    uint32_t iChipType{0};
    uint8_t bVersion{0};
    char szISD[512] = "A000000003000000";
    uint8_t m_pbAID[5][512]{};
    int32_t m_nDGINum{0};
    int32_t m_nChannelHandle{0};

    uint8_t pbCardMainKey[20]{};

    char EMV_PIN_Value[20]{};
    char EMV_PIN_TryLimit[5]{};
    char Tag9F1F[512]{};
    char Tag5F20[512] = "5F20";
    //	char	Tag9F61[512];
    //	char	Tag9F62[512];
    char Tag9F0B[512] = "9F0B";
    //	char	Tag93[512];

    char Tag90[512] = "90";
    char Tag9F32[512] = "9F32";
    char Tag92[512]{};
    char Tag8F[512] = "8F";
    char DCTag9F46[512] = "9F46";
    char ECTag9F46[512] = "9F46";
    char Tag9F47[512] = "9F47";
    char Tag9F48[512]{};
    char Tag9F49[512] = "9F49";
    char Tag5A[512] = "5A";
    char Tag5F34[512] = "5F34";
    char Tag9F08[512] = "9F08";
    char Tag8C[512] = "8C";
    char Tag8D[512] = "8D";
    char Tag5F30[512] = "5F30";
    char Tag9F42[512] = "9F42";
    char Tag9F4A[512]{};
    char Tag5F25[512] = "5F25";
    char Tag8E[512] = "8E";
    char qTag8E[512] = "8E";
    char Tag9F4F[512] = "9F4F";
    char Tag9F5C[512]{};
    char Tag9F51[512]{};
    char Tag9F52[512]{};
    char Tag9F53[512]{};
    char Tag9F54[512]{};
    char Tag9F55[512]{};
    char Tag9F56[512]{};
    char Tag9F57[512]{};
    char Tag9F58[512]{};
    char Tag9F59[512]{};
    char Tag9F72[512]{};
    char Tag9F75[512]{};
    char Tag9F73[512]{};

    char TagDF61[512]{};
    char TagDF62[512]{};
    char TagDF63[512]{};

    char Tag9F76[512]{};
    char Tag9F5D[512] = "9F5D";
    char Tag87[512] = "87";
    char Tag9F38[512] = "9F38069F33039F4E14";
    char ECTag9F38[512] = "9F38";
    char qTag9F38[512] = "9F38";
    char Tag5F2D[512] = "5F2D";
    char Tag9F11[512]{};
    char Tag9F12[512]{};
    char TagBF0C[512] = "BF0C059F4D020B0A";
    char Tag82[512] = "82";
    char ECTag82[512] = "82";
    char QTag82[512]{};
    char DCTag94[512]{};
    char QTag94[512]{};
    char MSDTag82[512] = "82020080";
    char MSDTag94[512] = "940408010100";
    char Tag9F10[512] = "9F10";
    char QTag9F10[512] = "9F10";
    char Tag50[512]{};
    char Tag9F77[512] = "9F77";
    char Tag9F78[512] = "9F78";
    char Tag9F79[512] = "9F79";
    char Tag9F74[512] = "9F74";
    char Tag9F6D[512] = "9F6D";
    char Tag9F68[512] = "9F68";
    char Tag9F6C[512] = "9F6C";
    char Tag9F67[512]{};
    char Tag9F6B[512] = "9F6B";
    char Tag5F24[512] = "5F24";
    char Tag88[512] = "880101";
    char Tag4F[512] = "4F";
    char Tag9F07[512] = "9F07";
    char qTag9F0D[512] = "9F0D";
    char qTag9F0E[512] = "9F0E";
    char qTag9F0F[512] = "9F0F";
    char Tag9F0D[512] = "9F0D";
    char Tag9F0E[512] = "9F0E";
    char Tag9F0F[512] = "9F0F";
    char Tag5F28[512] = "5F28";
    char Tag9F14[512] = "9F14";
    char Tag9F23[512] = "9F23";
    char Tag57[512] = "57";
    char Tag9F63[512]{};
    char Tag9F13[20]{};
    char Tag9F36[20]{};
    char TagDF4F[512]{};
    char Tag9F4D[512]{};
    char EMV_UDK[40]{};
    char EMV_UDK_mac[40]{};
    char EMV_UDK_enc[40]{};
    char EMV_CKV[40]{};
    char CARD_KEY[40]{};
    char CARD_KEY_EXApp[40]{};
    char EMV_CKV_EXApp[40]{};

    char ICC_RSA_P[512]{};
    char ICC_RSA_Q[512]{};
    char ICC_RSA_dp[512]{};
    char ICC_RSA_dq[512]{};
    char ICC_RSA_Qinv[512]{};
    char ICC_RSA_D[512]{};
    char ICC_RSA_N[512]{};

    char Tag802013[512]{};
    char Tag802014[512]{};
    char Tag802015[512]{};
    char Tag802016[512]{};
    char Tag802017[512]{};
    char Tag802018[512]{};
    char Tag802019[512]{};
    char Tag80201A[512]{};
    char Tag80201B[512]{};
    char Tag80201C[512]{};
    char Tag80201D[512]{};
    char Tag80201E[512]{};
    char Tag902013[512]{};
    char Tag902014[512]{};
    char Tag902015[512]{};
    char Tag902016[512]{};
    char Tag902017[512]{};
    char Tag902018[512]{};
    char Tag902019[512]{};
    char Tag90201A[512]{};
    char Tag90201B[512]{};
    char Tag90201C[512]{};
    char Tag90201D[512]{};
    char Tag90201E[512]{};

    char DGI9104[512]{};
    char DGI9105[512]{};
    char DGI9102[512]{};
    char DGI9200[512]{};
    char DGI9203[512]{};
    char DGI9206[512]{};
    char DGI9207[512]{};
    char DGI9103[512]{};
    char DGIec9102[512]{};
    char DGIec0101[512]{};
    char DGIq9102[512]{};

    char DGI0101[512]{};
    char DGI0102[512]{};
    char DGI0201[512]{};
    char DGI0202[582]{};
    char DGI0203[582]{};
    char DGI0204[582]{};
    char DGI0205[582]{};
    char DGI0206[582]{};
    char DGI0207[582]{};
    char DGI0301[1024]{};
    char DGI030101[582]{};

    char DGI0302[582]{};

    char DGIEFAA[582]{};
    char DGIEFBB[582]{};
    char DGIEFCC[582]{};

    char DGI0303[1024]{};
    char DGI0304[1024]{};
    char DGI0305[1024]{};
    char DGI0306[1024]{};
    char DGI0307[1024]{};
    char DGI0401[1024]{};
    char DGI0402[1024] = "7000";
    char DGI0403[1024]{};
    char DGI0404[1024]{};
    char DGI0405[1024]{};
    char DGI0406[1024]{};
    char DGI0407[1024]{};
    char DGI0408[1024]{};
    char DGI0507[1024]{};
    char DGI0208[1024]{};
    char DGI0D01[1024]{};
    char DGI0D012[512]{};
    char DGI0D013[512]{};
    char DGI0E01[512]{};
    char DGI0501[512]{};
    char DGI0502[512]{};
    char DGI0503[512]{};
    char DGI0504[512]{};
    char DGI0505[512]{};
    char DGI0506[512]{};
    char DGI0601[512]{};
    char DGI8010[512]{};
    char DGI8000[512] = "8000";
    char DGI8201[512] = "8201";
    char DGI8202[512] = "8202";
    char DGI8203[512] = "8203";
    char DGI8204[512] = "8204";
    char DGI8205[512] = "8205";
    char DGI9000[512]{};
    char DGI9010[512]{};
    char DGI8101[512]{};
    char DGI8103[512]{};
    char DGIA001[512]{};
    char DGI8020[512]{};
    char DGI9020[512]{};
    char DGI3000[512]{};
    // for hd
    char DGI3000_1[512]{};
    char DGI3000_2[512]{};
    char DGI3201[512]{};
    char DGI3301[512]{};
    char DGI3401[512]{};
    char DGI9201[512]{};
    char DGI9100_1[512]{};
    char DGI9100_2[512]{};
    char DGI9100_3[512]{};
    char DGI9209[1024]{};

    // 国密算法数据
    char DCTagS94[512]{};
    char ECTagS94[512]{};
    char QTagS94[512]{};
    char TagS9F10[512]{};
    char QTagS9F10[512]{};
    char TagS8F[512]{};
    char TagS90[1024]{};
    char DCTagS9F46[1024]{};
    char ECTagS9F46[1024]{};
    char QTagS9F46[1024]{};
    char QTag9F46[1024]{};
    //	char	QTagS93[1024];
    //	char	QTag93[1024];
    char SEF18[1024]{};

    char SEF02[1024]{};
    char SEF04[1024]{};
    char SEF08[512]{};
    char SEF06[512]{};
    char SEF10[512]{};
    char SEF19[512]{};
    char SEF20[512]{};
    char SEF21[512]{};
    char EF19[512]{};
    char EF20[512]{};
    char EF21[512]{};

    char DGI9301[512]{};
    char DGI9303[512]{};
    char DGI9307[512]{};
    char DGI9600[512]{};
    char DGI9300[512]{};

    char DGI8100[512]{};
    char DGI8401[512]{};
    char DGI8001[512]{};
    char DGI9001[512]{};

    // 国密算法 ic卡公钥
    char DGI8403[1024]{};

    const char *pbMkenc = "404142434445464748494A4B4C4D4E4F";
    const char *pbMkmac = "404142434445464748494A4B4C4D4E4F";
    const char *pbMkdek = "404142434445464748494A4B4C4D4E4F";
    char szInstitutionID[6]{};
    char szProductID[8]{};
    char szDateID[9]{};
    int32_t nTag57Type{};
    int32_t nDataLenIn{0}, nDataLenOut{0};
    int32_t nPubModulus{0};
    // 当前操作名。由各业务入口赋值，CardCommand 等子函数沿用上层名字，供日志归属用。
    // 初值必须是空串指针而不是 nullptr，否则未赋值路径会把空指针传给日志回调。
    const char *cModuleName = "";
    char DCTag9F38[512]{};

    //	char	ECTag93[512];
    int32_t nKeyCls{1};
    int32_t nKeyIdx{0x21}; // 中行生产密钥索引为0x21
private:
    CREADER();
    ~CREADER();
};
