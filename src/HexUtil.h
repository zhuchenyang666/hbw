#pragma once
#include <cstdint>
#include <string>
#include <vector>

//-------------------------------------------C ABI-----------------------------------------//
extern "C" {
/**
 * @brief 函数名称：HexUtil_HexToBytes；函数功能：将十六进制字符串正向转换为字节串，支持原地转换。
 * @param[out] oBytes 字节缓冲区，可与 iHex 指向同一地址；容量至少为有效十六进制位数除以 2，向下取整。
 * @param[in] iHex 十六进制字符串，忽略 ASCII 空格；遇非法字符停止，末尾单独一位不写入。
 * @param[in] iHexSize 输入字符数。
 * @return 实际写入的字节数，不追加结尾空字符；空指针返回 0。
 * @date 修改日期：2026-11-25
 * @author 修改人：pigzhu
 */
size_t HexUtil_HexToBytes(uint8_t *oBytes, const char *iHex, size_t iHexSize);

/**
 * @brief 函数名称：HexUtil_BytesToHex；函数功能：将字节串逆向写入为大写十六进制字符串，支持原地转换。
 * @param[out] oHex 字符缓冲区，可与 iBytes 指向同一地址；容量至少为 iBytesSize * 2 + 1 字节。
 * @param[in] iBytes 输入字节串；长度为 0 时允许为空指针。
 * @param[in] iBytesSize 输入字节数。
 * @return 实际写入的十六进制字符数，不含自动追加的结尾空字符；无效指针返回 0。
 * @date 修改日期：2026-11-25
 * @author 修改人：pigzhu
 */
size_t HexUtil_BytesToHex(char *oHex, const uint8_t *iBytes, size_t iBytesSize);
}

//------------------------------------------CPP--------------------------------------------//
namespace HexUtil {
    std::vector<uint8_t> HexToBytes(const std::string &iHex);

    std::string BytesToHex(const std::vector<uint8_t> &iBytes);
} // namespace HexUtil
