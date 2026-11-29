#pragma once
#include <cstdint>
#include <memory>
#include "CDefineFile.h"
#include "HSMInterface.h"

class CREADER {
public:
    /**
     * @brief 初始化读写卡接口的回调和调用上下文。
     * @param[in] writeCard 读写卡回调函数。
     * @param[in] writeLog 写日志回调函数。
     * @param[in] channelHandle 读写器句柄。
     * @param[out] errTxt 调用方提供的失败原因缓冲区，容量至少为 1024 字节，须在对象使用期间保持有效。
     * @date 修改日期：2026-11-29
     * @author 修改人：pigzhu
     */
    CREADER(WRITECARD_PTR writeCard, WRITELOG_PTR writeLog, uint64_t channelHandle, char *errTxt);

    //禁用赋值拷贝
    CREADER(const CREADER &) = delete;
    CREADER(CREADER &&) = delete;
    CREADER &operator=(const CREADER &) = delete;
    CREADER &operator=(CREADER &&) = delete;

    /**
     * @brief 从指定配置文件读取连接类型、芯片类型并校验密钥。
     * @param[in] configPath 以空字符结尾的 config.ini 完整路径，长度须小于 MAX_PATH。
     * @return 成功时记录调用日志并返回 true。路径或配置无效时将原因写入 ErrTxt_，返回 false。
     * @date 修改日期：2026-11-29
     * @author 修改人：pigzhu
     */
    bool LoadConfig(const char *configPath);

    /**
     * @brief 解析个人化数据，并按配置的芯片类型执行制卡流程。
     * @param[in] pData 以空字符结尾的个人化数据，包含 CARDDATA 标签。
     * @param[in] pDataRFU 保留参数。
     * @param[out] pDataRecv 保留的输出缓冲区。
     * @return 成功返回 0，失败返回对应的个人化阶段或下层错误码。
     * @date 修改日期：2026-11-29
     * @author 修改人：pigzhu
     */
    int32_t MakeCard_PersonalIC(const char *pData, const char *pDataRFU, char *pDataRecv);

    bool InitTag(uint8_t *pTemp1, uint8_t *pBuffer);
    bool bGetTag(uint8_t *pbDataBuf, uint32_t dwDataLen);

    bool bApp01(uint8_t *pbData, uint16_t wLen);
    bool bApp02(uint8_t *pbData, uint16_t wLen);
    bool bApp03(uint8_t *pbData, uint16_t wLen);
    bool bApp04(uint8_t *pbData, uint16_t wLen);
    bool bApp05(uint8_t *pbData, uint16_t wLen);
    bool bApp06(uint8_t *pbData, uint16_t wLen);
    bool bApp07(uint8_t *pbData, uint16_t wLen);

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

    char DGI9211_[512]{};
    char DGI9210_[512]{};
    char Tag9F69_[512]{};

    uint32_t dwGetCardData_JN(char *szCard_Data, int32_t nBlockLen, uint8_t pData1[10000], uint8_t pData2[10000], uint8_t pData3[10000], uint8_t pData4[10000],
                              uint8_t pData5[10000], uint8_t pData6[10000], uint8_t pData7[10000]);

    bool bGetTag_ZY1(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY2(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY3(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY4(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY5(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY6(uint8_t *pbDataBuf, uint32_t dwDataLen);
    bool bGetTag_ZY7(uint8_t *pbDataBuf, uint32_t dwDataLen);

    uint32_t dwInstall_HD_V168(uint8_t bSafeLevel);
    uint32_t dwGetDGI_HD();
    uint32_t dwInitFile_HD();
    uint32_t dwInitDC_HD();
    uint32_t dwStroeDataSecure(const char *DGI);
    uint32_t dwAuthention_HD();
    uint32_t dwGetSecureDGI_HD();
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

    uint32_t dwSetCPLC_GMJS(uint8_t bSafeLevel, char *bcplc);
    uint32_t dwPutKey(uint8_t bSafeLevel);

    // HD-V175-1
    uint32_t dwInstall_HD175_JAVA(uint8_t bSafeLevel);
    uint32_t dwInstall_HDV209_JAVA(uint8_t bSafeLevel);
    uint32_t dwInitDC_HD175_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_HD01Plus293_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_HDV0198_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_PRO_V33B0(uint8_t bSafeLevel);

    uint32_t dwInstall_HDV3250_JAVA(uint8_t bSafeLevel);

    uint32_t dwInstall_GMJS(uint8_t bSafeLevel);
    uint32_t dwInitDC_GMJS(uint8_t bSafeLevel);
    uint32_t bGetSecureDGI_GMJS();

    // FM
    uint32_t dwInstall_FM1280_JAVA(uint8_t bSafeLevel);

    uint32_t dwInitDC_FM_JAVA(uint8_t bSafeLevel);

    // 大唐
    uint32_t dwInstall_DT(uint8_t bSafeLevel);
    uint32_t dwInstall_DT_SB(uint8_t bSafeLevel);
    uint32_t dwInitEC_DTJAVA(uint8_t bSafeLevel);
    uint32_t dwInitQC_DTJAVA(uint8_t bSafeLevel);
    uint32_t dwInitDC_DT(uint8_t bSafeLevel);
    uint32_t dwInstallHH(uint8_t bSafeLevel);
    uint32_t dwInitDC_HH(uint8_t bSafeLevel);
    uint32_t bGetSecureDGI_HH();

    // THD88
    uint32_t dwInstall_THDJAVA(uint8_t bSafeLevel);
    uint32_t dwInstall_THD_E304_JAVA(uint8_t bSafeLevel);
    uint32_t dwInitDC_THDJAVA(uint8_t bSafeLevel);
    uint32_t dwInstall_THD89JAVA(uint8_t bSafeLevel);
    uint32_t dwInitDC_THD89JAVA(uint8_t bSafeLevel);
    uint32_t dwGetCardData(int32_t iDatalen, uint8_t *pbData, uint8_t *pBuffer);

    char AID_[512]{};
    //写日志回调函数
    WRITELOG_PTR fnWriteLog_{};
    //写卡回调函数
    WRITECARD_PTR fnWriteCard_{};
    //入口传入的唯一失败原因缓冲，所有日志和写卡回调共用
    char *ErrTxt_{};
    //加密机
    char WorkData_[128]{};

    uint32_t ConnectType_{0};
    uint32_t ChipType_{0};
    int32_t SockStatus_{0};
    char KeyData_[512]{};
    // 配置密钥读取后转换为字节，缓冲区容纳 16 字节或 24 字节。
    uint8_t TranKey_[24]; // [keys] TranKey
    uint8_t TranGMKey_[24]; // [keys] TranGMKey
    //const char *TranKey_ = "298A1C61322FBC61F131CD67E0252FBF";
    //const char *TranGMKey_ = "D5870656A69F4B2E7370FACB02B3A1F1"; // 305567386FE681846BD9494786E93F19
    char EncCipher_[512]{};
    char MacCipher_[512]{};
    char DekCipher_[512]{};
    uint8_t CardKeyKMC_[24]; // [keys] KMC
    //const char *CardKeyKMC_ = "404142434445464748494A4B4C4D4E4F";
    // 卡片子密钥，由 pbKmcKey 对派生数据做 3DES 得出；3DES 三密钥最长 24 字节。
    // 当前链路只生成并使用前 16 字节（双密钥），末 8 字节保持 0，不能当作 K3 使用。
    uint8_t CardKeyEnc_[24]; // [keys] KMC
    uint8_t CardKeyMac_[24]; // [keys] MAC
    uint8_t CardKeyDek_[24]; // [keys] DEK

    uint8_t CardKeyEncSk_[512]{};
    uint8_t CardKeyMacSk_[512]{};
    uint8_t CardKeyDekSk_[512]{};
    char TagDF4D_[512]{};
    char ECTag94_[512]{};
    char DGIq0101_[512]{};
    uint16_t P1P2_{0};
    uint8_t Safe_{0};
    uint8_t AlgSCP_{0};

    bool IsAuth_{false};
    bool IsUDK_{false};
    uint8_t InitVec_[512]{};
    uint8_t Version_{0};
    char ISD_[512] = "A000000003000000";
    uint8_t AIDTable_[5][512]{}; // 当前未被引用
    int32_t DGINum_{0};
    uint64_t ChannelHandle_{0}; // 读写器句柄，固定 64 位以容纳 x64 的 SCARDCONTEXT
    uint8_t CardMainKey_[20]{};

    char EMV_PIN_Value_[20]{};
    char EMV_PIN_TryLimit_[5]{};
    char Tag9F1F_[512]{};
    char Tag5F20_[512] = "5F20";
    //	char	Tag9F61[512];
    //	char	Tag9F62[512];
    char Tag9F0B_[512] = "9F0B";
    //	char	Tag93[512];

    char Tag90_[512] = "90";
    char Tag9F32_[512] = "9F32";
    char Tag92_[512]{};
    char Tag8F_[512] = "8F";
    char DCTag9F46_[512] = "9F46";
    char ECTag9F46_[512] = "9F46";
    char Tag9F47_[512] = "9F47";
    char Tag9F48_[512]{};
    char Tag9F49_[512] = "9F49";
    char Tag5A_[512] = "5A";
    char Tag5F34_[512] = "5F34";
    char Tag9F08_[512] = "9F08";
    char Tag8C_[512] = "8C";
    char Tag8D_[512] = "8D";
    char Tag5F30_[512] = "5F30";
    char Tag9F42_[512] = "9F42";
    char Tag9F4A_[512]{};
    char Tag5F25_[512] = "5F25";
    char Tag8E_[512] = "8E";
    char qTag8E_[512] = "8E";
    char Tag9F4F_[512] = "9F4F";
    char Tag9F5C_[512]{};
    char Tag9F51_[512]{};
    char Tag9F52_[512]{};
    char Tag9F53_[512]{};
    char Tag9F54_[512]{};
    char Tag9F55_[512]{};
    char Tag9F56_[512]{};
    char Tag9F57_[512]{};
    char Tag9F58_[512]{};
    char Tag9F59_[512]{};
    char Tag9F72_[512]{};
    char Tag9F75_[512]{};
    char Tag9F73_[512]{};

    char TagDF61_[512]{};
    char TagDF62_[512]{};
    char TagDF63_[512]{};

    char Tag9F76_[512]{};
    char Tag9F5D_[512] = "9F5D";
    char Tag87_[512] = "87";
    char Tag9F38_[512] = "9F38069F33039F4E14";
    char ECTag9F38_[512] = "9F38";
    char qTag9F38_[512] = "9F38";
    char Tag5F2D_[512] = "5F2D";
    char Tag9F11_[512]{};
    char Tag9F12_[512]{};
    char TagBF0C_[512] = "BF0C059F4D020B0A";
    char Tag82_[512] = "82";
    char ECTag82_[512] = "82";
    char QTag82_[512]{};
    char DCTag94_[512]{};
    char QTag94_[512]{};
    char MSDTag82_[512] = "82020080";
    char MSDTag94_[512] = "940408010100";
    char Tag9F10_[512] = "9F10";
    char QTag9F10_[512] = "9F10";
    char Tag50_[512]{};
    char Tag9F77_[512] = "9F77";
    char Tag9F78_[512] = "9F78";
    char Tag9F79_[512] = "9F79";
    char Tag9F74_[512] = "9F74";
    char Tag9F6D_[512] = "9F6D";
    char Tag9F68_[512] = "9F68";
    char Tag9F6C_[512] = "9F6C";
    char Tag9F67_[512]{};
    char Tag9F6B_[512] = "9F6B";
    char Tag5F24_[512] = "5F24";
    char Tag88_[512] = "880101";
    char Tag4F_[512] = "4F";
    char Tag9F07_[512] = "9F07";
    char qTag9F0D_[512] = "9F0D";
    char qTag9F0E_[512] = "9F0E";
    char qTag9F0F_[512] = "9F0F";
    char Tag9F0D_[512] = "9F0D";
    char Tag9F0E_[512] = "9F0E";
    char Tag9F0F_[512] = "9F0F";
    char Tag5F28_[512] = "5F28";
    char Tag9F14_[512] = "9F14";
    char Tag9F23_[512] = "9F23";
    char Tag57_[512] = "57";
    char Tag9F63_[512]{};
    char Tag9F13_[20]{};
    char Tag9F36_[20]{};
    char TagDF4F_[512]{};
    char Tag9F4D_[512]{};
    char EMV_UDK_[40]{};
    char EMV_UDK_mac_[40]{};
    char EMV_UDK_enc_[40]{};
    char EMV_CKV_[40]{};
    char CARD_KEY_[40]{};
    char CARD_KEY_EXApp_[40]{};
    char EMV_CKV_EXApp_[40]{};

    char ICC_RSA_P_[512]{};
    char ICC_RSA_Q_[512]{};
    char ICC_RSA_dp_[512]{};
    char ICC_RSA_dq_[512]{};
    char ICC_RSA_Qinv_[512]{};
    char ICC_RSA_D_[512]{};
    char ICC_RSA_N_[512]{};

    char Tag802013_[512]{};
    char Tag802014_[512]{};
    char Tag802015_[512]{};
    char Tag802016_[512]{};
    char Tag802017_[512]{};
    char Tag802018_[512]{};
    char Tag802019_[512]{};
    char Tag80201A_[512]{};
    char Tag80201B_[512]{};
    char Tag80201C_[512]{};
    char Tag80201D_[512]{};
    char Tag80201E_[512]{};
    char Tag902013_[512]{};
    char Tag902014_[512]{};
    char Tag902015_[512]{};
    char Tag902016_[512]{};
    char Tag902017_[512]{};
    char Tag902018_[512]{};
    char Tag902019_[512]{};
    char Tag90201A_[512]{};
    char Tag90201B_[512]{};
    char Tag90201C_[512]{};
    char Tag90201D_[512]{};
    char Tag90201E_[512]{};

    char DGI9104_[512]{};
    char DGI9105_[512]{};
    char DGI9102_[512]{};
    char DGI9200_[512]{};
    char DGI9203_[512]{};
    char DGI9206_[512]{};
    char DGI9207_[512]{};
    char DGI9103_[512]{};
    char DGIec9102_[512]{};
    char DGIec0101_[512]{};
    char DGIq9102_[512]{};

    char DGI0101_[512]{};
    char DGI0102_[512]{};
    char DGI0201_[512]{};
    char DGI0202_[582]{};
    char DGI0203_[582]{};
    char DGI0204_[582]{};
    char DGI0205_[582]{};
    char DGI0206_[582]{};
    char DGI0207_[582]{};
    char DGI0301_[1024]{};
    char DGI030101_[582]{};

    char DGI0302_[582]{};

    char DGIEFAA_[582]{};
    char DGIEFBB_[582]{};
    char DGIEFCC_[582]{};

    char DGI0303_[1024]{};
    char DGI0304_[1024]{};
    char DGI0305_[1024]{};
    char DGI0306_[1024]{};
    char DGI0307_[1024]{};
    char DGI0401_[1024]{};
    char DGI0402_[1024] = "7000";
    char DGI0403_[1024]{};
    char DGI0404_[1024]{};
    char DGI0405_[1024]{};
    char DGI0406_[1024]{};
    char DGI0407_[1024]{};
    char DGI0408_[1024]{};
    char DGI0507_[1024]{};
    char DGI0208_[1024]{};
    char DGI0D01_[1024]{};
    char DGI0D012_[512]{};
    char DGI0D013_[512]{};
    char DGI0E01_[512]{};
    char DGI0501_[512]{};
    char DGI0502_[512]{};
    char DGI0503_[512]{};
    char DGI0504_[512]{};
    char DGI0505_[512]{};
    char DGI0506_[512]{};
    char DGI0601_[512]{};
    char DGI8010_[512]{};
    char DGI8000_[512] = "8000";
    char DGI8201_[512] = "8201";
    char DGI8202_[512] = "8202";
    char DGI8203_[512] = "8203";
    char DGI8204_[512] = "8204";
    char DGI8205_[512] = "8205";
    char DGI9000_[512]{};
    char DGI9010_[512]{};
    char DGI8101_[512]{};
    char DGI8103_[512]{};
    char DGIA001_[512]{};
    char DGI8020_[512]{};
    char DGI9020_[512]{};
    char DGI3000_[512]{};
    // for hd
    char DGI3000_1_[512]{};
    char DGI3000_2_[512]{};
    char DGI3201_[512]{};
    char DGI3301_[512]{};
    char DGI3401_[512]{};
    char DGI9201_[512]{};
    char DGI9100_1_[512]{};
    char DGI9100_2_[512]{};
    char DGI9100_3_[512]{};
    char DGI9209_[1024]{};

    // 国密算法数据
    char DCTagS94_[512]{};
    char ECTagS94_[512]{};
    char QTagS94_[512]{};
    char TagS9F10_[512]{};
    char QTagS9F10_[512]{};
    char TagS8F_[512]{};
    char TagS90_[1024]{};
    char DCTagS9F46_[1024]{};
    char ECTagS9F46_[1024]{};
    char QTagS9F46_[1024]{};
    char QTag9F46_[1024]{};
    //	char	QTagS93[1024];
    //	char	QTag93[1024];
    char SEF18_[1024]{};

    char SEF02_[1024]{};
    char SEF04_[1024]{};
    char SEF08_[512]{};
    char SEF06_[512]{};
    char SEF10_[512]{};
    char SEF19_[512]{};
    char SEF20_[512]{};
    char SEF21_[512]{};
    char EF19_[512]{};
    char EF20_[512]{};
    char EF21_[512]{};

    char DGI9301_[512]{};
    char DGI9303_[512]{};
    char DGI9307_[512]{};
    char DGI9600_[512]{};
    char DGI9300_[512]{};

    char DGI8100_[512]{};
    char DGI8401_[512]{};
    char DGI8001_[512]{};
    char DGI9001_[512]{};

    // 国密算法 ic卡公钥
    char DGI8403_[1024]{};
    char InstitutionID_[6]{};
    char ProductID_[8]{};
    char DateID_[9]{};
    int32_t Tag57Type_{};
    int32_t DataLenIn_{0}, nDataLenOut{0};
    int32_t PubModulus_{0};

    char DCTag9F38_[512]{};

    //	char	ECTag93[512];
    int32_t KeyCls_{1};
    int32_t nKeyIdx{0x21}; // 中行生产密钥索引为0x21
    std::unique_ptr<CHSMInterface> Hsm_; // 加密机对象在 ConnectType != 0 时按需创建
};
