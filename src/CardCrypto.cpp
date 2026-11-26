#include "CardCrypto.h"
#include "HexUtil.h"
#include "symmetry/des.h"

HMODULE GetCurrentModule() {
    static constexpr char anchor{};
    HMODULE module{};
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                       GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       &anchor,
                       &module);
    return module;
}

void asc_hex_u(const uint8_t *asc, uint8_t *hex, uint32_t length) {
    HexUtil_HexToBytes(hex, reinterpret_cast<const char *>(asc), static_cast<size_t>(length) * 2);
}

void hex_asc_u(const uint8_t *hex, uint8_t *asc, uint32_t length) {
    HexUtil_BytesToHex(reinterpret_cast<char *>(asc), hex, length);
}

uint32_t TriDesEncrypt(uint8_t *key, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    for (int32_t i = 0; i < Data_len; i += 8) {
        uint8_t block[8] = {};
        memcpy(block, data + i, std::min(8, Data_len - i));
        TripeDES_MKBlockCrypt(destin + i, 0, block, key, 16);
    }
    return 0;
}

uint32_t TriDesDecrypt(uint8_t *key, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    for (int32_t i = 0; i < Data_len; i += 8) {
        uint8_t block[8] = {};
        memcpy(block, data + i, std::min(8, Data_len - i));
        TripeDES_MKBlockCrypt(destin + i, 1, block, key, 16);
    }
    return 0;
}

uint32_t TriDesEncryptCBC(uint8_t *key, int32_t key_len, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    uint8_t Fixchar = 0x80;
    uint8_t cipher[1024] = {0};
    int32_t i, j;
    int32_t data_a = Data_len / 8;
    int32_t data_b = Data_len % 8;

    for (i = 0; i < data_a; i++) {
        for (j = 0; j < 8; j++)
            initdata[j] = initdata[j] ^ data[i * 8 + j];
        if (key_len == 16)
            TriDesEncrypt(key, initdata, 8, initdata);
        if (key_len == 8)
            DES_MKBlockCrypt(initdata, 0, initdata, key);
        memcpy(cipher + i * 8, initdata, 8);
    }

    memcpy(destin, cipher, Data_len);
    return 0;
}

uint32_t FullTripleCBC(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    uint8_t keya[60], keyb[60];
    uint8_t Fixchar = 0x80;
    uint8_t destin1[20];
    uint8_t cipher[1024] = {0};
    int32_t i, j;
    int32_t data_a = Data_len / 8;
    int32_t data_b = Data_len % 8;

    for (i = 0; i < data_a; i++) {
        for (j = 0; j < 8; j++)
            initdata[j] = initdata[j] ^ data[i * 8 + j];
        TriDesEncrypt(key, initdata, 8, initdata);
    }

    data[i * 8 + data_b] = Fixchar;
    for (j = 1; j < 8 - data_b; j++)
        data[i * 8 + data_b + j] = 0;

    for (j = 0; j < 8; j++)
        initdata[j] = initdata[j] ^ data[i * 8 + j];

    memcpy(keya, key, 8);
    memcpy(keyb, key + 8, 8);
    DES_MKBlockCrypt(destin1, 0, initdata, keya);
    DES_MKBlockCrypt(initdata, 1, destin, keyb);
    DES_MKBlockCrypt(destin1, 0, initdata, keya);

    memcpy(destin, destin1, Data_len);
    return 0;
}

uint32_t SingleLastTriple(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    uint8_t keya[60], keyb[60];
    uint8_t Fixchar = 0x80;
    uint8_t destin1[20];
    uint8_t cipher[1024] = {0};
    int32_t i, j;
    int32_t data_a = Data_len / 8;
    int32_t data_b = Data_len % 8;

    for (i = 0; i < data_a; i++) {
        for (j = 0; j < 8; j++)
            initdata[j] = initdata[j] ^ data[i * 8 + j];

        memcpy(keya, key, 8);
        memcpy(keyb, key + 8, 8);
        DES_MKBlockCrypt(initdata, 0, initdata, keya);
    }

    data[i * 8 + data_b] = Fixchar;
    for (j = 1; j < 8 - data_b; j++)
        data[i * 8 + data_b + j] = 0;

    for (j = 0; j < 8; j++)
        initdata[j] = initdata[j] ^ data[i * 8 + j];

    memcpy(keya, key, 8);
    memcpy(keyb, key + 8, 8);
    DES_MKBlockCrypt(destin1, 0, initdata, keya);
    DES_MKBlockCrypt(initdata, 1, destin1, keyb);
    DES_MKBlockCrypt(destin1, 0, initdata, keya);

    memcpy(destin, destin1, 8);
    return 0;
}

// 计算MAC码
uint32_t MacCode(uint8_t *key, int32_t nLenKey, uint8_t *data, int32_t nLenData, uint8_t *initdata, uint8_t *mac) {
    uint8_t keya[60], keyb[60];
    uint8_t Fixchar = 0x80;
    uint8_t destin[20];
    int32_t i, j;
    int32_t data_a = nLenData / 8;
    int32_t data_b = nLenData % 8;

    for (i = 0; i < data_a; i++) {
        for (j = 0; j < 8; j++)
            initdata[j] = initdata[j] ^ data[i * 8 + j];
        if (nLenKey == 16) {
            memcpy(keya, key, 8);
            memcpy(keyb, key + 8, 8);
            DES_MKBlockCrypt(initdata, 0, initdata, keya);
        } else {
            DES_MKBlockCrypt(initdata, 0, initdata, key);
        }
    }

    data[i * 8 + data_b] = Fixchar;
    for (j = 1; j < 8 - data_b; j++)
        data[i * 8 + data_b + j] = 0;

    for (j = 0; j < 8; j++)
        initdata[j] = initdata[j] ^ data[i * 8 + j];

    if (nLenKey == 16) {
        memcpy(keya, key, 8);
        memcpy(keyb, key + 8, 8);
        DES_MKBlockCrypt(destin, 0, initdata, keya);
        DES_MKBlockCrypt(initdata, 1, destin, keyb);
        DES_MKBlockCrypt(destin, 0, initdata, keya);
    } else if (nLenKey == 8) {
        DES_MKBlockCrypt(destin, 0, initdata, key);
    }
    memcpy(mac, destin, 8);
    return 0;
}

uint32_t iMacCBC(uint8_t *pbKey, uint8_t bAlg, uint8_t *pbData, uint32_t ulDataLen, uint8_t *pbInitVector, uint8_t *pbMac) {
    if (bAlg == 1)
        FullTripleCBC(pbKey, pbInitVector, pbData, ulDataLen, pbMac);
    else {
        SingleLastTriple(pbKey, pbInitVector, pbData, ulDataLen, pbMac);
    }
    return 0;
}

uint32_t TriDesEncryptCBC(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    uint8_t Fixchar = 0x80;
    uint8_t cipher[1024] = {0};
    int32_t i, j;
    int32_t data_a = Data_len / 8;
    int32_t data_b = Data_len % 8;

    for (i = 0; i < data_a; i++) {
        for (j = 0; j < 8; j++) initdata[j] = initdata[j] ^ data[i * 8 + j];
        TriDesEncrypt(key, initdata, 8, initdata);
        memcpy(cipher + i * 8, initdata, 8);
    }

    memcpy(destin, cipher, Data_len);
    return 0;
}

uint32_t PBOC_MAC(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin) {
    uint8_t keya[60];
    uint8_t Fixchar = 0x80;
    uint8_t destin1[20];
    uint8_t cipher[1024] = {0};
    int32_t i, j;
    int32_t data_a = Data_len / 8;
    int32_t data_b = Data_len % 8;

    for (i = 0; i < data_a; i++) {
        for (j = 0; j < 8; j++)
            initdata[j] = initdata[j] ^ data[i * 8 + j];

        memcpy(keya, key, 8);
        DES_MKBlockCrypt(initdata, 0, initdata, keya);
    }

    data[i * 8 + data_b] = Fixchar;
    for (j = 1; j < 8 - data_b; j++)
        data[i * 8 + data_b + j] = 0;

    for (j = 0; j < 8; j++)
        initdata[j] = initdata[j] ^ data[i * 8 + j];

    memcpy(keya, key, 8);
    DES_MKBlockCrypt(destin1, 0, initdata, keya);

    memcpy(destin, destin1, 8);
    return 0;
}
