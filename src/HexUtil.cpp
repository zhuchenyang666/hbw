#include <cstdint>
#include "HexUtil.h"

size_t HexUtil_HexToBytes(uint8_t *oBytes, const char *iHex, size_t iHexSize) {
    auto hexValue = [](char ch) -> int32_t {
        if (ch >= '0' && ch <= '9')
            return ch - '0';
        if (ch >= 'A' && ch <= 'F')
            return ch - 'A' + 10;
        if (ch >= 'a' && ch <= 'f')
            return ch - 'a' + 10;
        return -1;
    };

    if (!oBytes || !iHex)
        return 0;
    size_t written = 0;
    int32_t high = -1;
    // 正向读取并压缩，写入位置不会超过已读取位置，支持同一缓冲区原地转换。
    for (size_t i = 0; i < iHexSize; ++i) {
        if (iHex[i] == ' ') continue;
        int32_t value = hexValue(iHex[i]);
        if (value < 0) break;
        if (high < 0) {
            high = value;
        } else {
            oBytes[written++] = static_cast<uint8_t>((high << 4) | value);
            high = -1;
        }
    }
    return written;
}

size_t HexUtil_BytesToHex(char *oHex, const uint8_t *iBytes, size_t iBytesSize) {
    if (!oHex || (!iBytes && iBytesSize))
        return 0;
    static constexpr char bytesHexMap[] = "0123456789ABCDEF";
    // 从后向前扩展，允许输入与输出使用同一缓冲区，避免覆盖尚未读取的字节。
    for (size_t i = iBytesSize; i > 0; --i) {
        uint8_t value = iBytes[i - 1];
        oHex[(i - 1) * 2] = bytesHexMap[value >> 4];
        oHex[(i - 1) * 2 + 1] = bytesHexMap[value & 0x0F];
    }
    oHex[iBytesSize * 2] = '\0';
    return iBytesSize * 2;
}

namespace HexUtil {
    std::vector<uint8_t> HexToBytes(const std::string &iHex) {
        std::vector<uint8_t> bytes{};
        bytes.resize((iHex.size() + 1) / 2);
        bytes.resize(HexUtil_HexToBytes(bytes.data(), iHex.data(), iHex.size()));
        return bytes;
    }

    std::string BytesToHex(const std::vector<uint8_t> &iBytes) {
        std::string hex{};
        hex.resize(iBytes.size() * 2 + 1);
        HexUtil_BytesToHex(&hex[0], iBytes.data(), iBytes.size());
        hex.pop_back();
        return hex;
    }
} // namespace HexUtil
