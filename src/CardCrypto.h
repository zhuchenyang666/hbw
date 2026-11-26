#pragma once
#include <cstdint>
#include <windows.h>

//字符串转字节串
void asc_hex_u(const uint8_t *asc, uint8_t *hex, uint32_t length);
//字节串转字符串
void hex_asc_u(const uint8_t *hex, uint8_t *asc, uint32_t length);

uint32_t TriDesEncrypt(uint8_t *key, uint8_t *data, int32_t Data_len, uint8_t *destin);

uint32_t TriDesDecrypt(uint8_t *key, uint8_t *data, int32_t Data_len, uint8_t *destin);

uint32_t TriDesEncryptCBC(uint8_t *key, int32_t key_len, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);

uint32_t SingleLastTriple(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);

uint32_t FullTripleCBC(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);

// 计算MAC码
uint32_t MacCode(uint8_t *key, int32_t nLenKey, uint8_t *data, int32_t nLenData, uint8_t *initdata, uint8_t *mac);

uint32_t iMacCBC(uint8_t *pbKey, uint8_t bAlg, uint8_t *pbData, uint32_t ulDataLen, uint8_t *pbInitVector, uint8_t *pbMac);

uint32_t TriDesEncryptCBC(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);

uint32_t PBOC_MAC(uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);

HMODULE GetCurrentModule();
