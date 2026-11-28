#pragma once
#include <cstdint>
#include <windows.h>

// key、data 为只读入参；initdata 为初始向量，会被就地更新；destin、mac 为输出。
// CBC 与 MAC 系列会就地补齐 0x80 填充并写回 data，因此 data 不能声明为 const。
uint32_t TriDesEncrypt(const uint8_t *key, const uint8_t *data, int32_t Data_len, uint8_t *destin);
uint32_t TriDesDecrypt(const uint8_t *key, const uint8_t *data, int32_t Data_len, uint8_t *destin);
uint32_t TriDesEncryptCBC(const uint8_t *key, int32_t key_len, uint8_t *initdata, const uint8_t *data, int32_t Data_len, uint8_t *destin);
uint32_t SingleLastTriple(const uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);
uint32_t FullTripleCBC(const uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);
// 计算MAC码
uint32_t MacCode(const uint8_t *key, int32_t nLenKey, uint8_t *data, int32_t nLenData, uint8_t *initdata, uint8_t *mac);
uint32_t iMacCBC(const uint8_t *pbKey, uint8_t bAlg, uint8_t *pbData, uint32_t ulDataLen, uint8_t *pbInitVector, uint8_t *pbMac);
uint32_t TriDesEncryptCBC(const uint8_t *key, uint8_t *initdata, const uint8_t *data, int32_t Data_len, uint8_t *destin);
uint32_t PBOC_MAC(const uint8_t *key, uint8_t *initdata, uint8_t *data, int32_t Data_len, uint8_t *destin);

HMODULE GetCurrentModule();

// 两数取小、取大，避免依赖 std::min / std::max 与 windows.h 的 min/max 宏冲突
template<typename Elem>
Elem qmin(const Elem &left, const Elem &right) {
    return left <= right ? left : right;
}

template<typename Elem>
Elem qmax(const Elem &left, const Elem &right) {
    return left >= right ? left : right;
}
