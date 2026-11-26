#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include "CardCrypto.h"
#include "CCommFuntion.h"
#include "CDefineFile.h"

bool DGI(char *pOutDIG, size_t outSize, const char *DGI, const char *szFormat, ...) {
    char szBuf[1024] = {0};
    va_list args;
    int32_t iLen;

    va_start(args, szFormat);
    iLen = _vsnprintf_s(szBuf, sizeof(szBuf), _TRUNCATE, szFormat, args);
    va_end(args);
    if (iLen < 0 || _snprintf_s(pOutDIG, outSize, _TRUNCATE, "%s%02x%s", DGI, iLen / 2, szBuf) < 0) {
        pOutDIG[0] = '\0';
        return false;
    }
    return true;
}

std::string TLV(uint16_t Tag, const char *szFormat, ...) {
    char szBuf[1024] = {0};
    char pOutTLV[1024] = {0};
    va_list args;
    int32_t iLen;

    va_start(args, szFormat);
    iLen = _vsnprintf_s(szBuf, sizeof(szBuf), _TRUNCATE, szFormat, args);
    va_end(args);
    if (iLen < 0 || _snprintf_s(pOutTLV, sizeof(pOutTLV), _TRUNCATE, "%0*x%s%02x%s",
                                Tag <= 0xFF ? 2 : 4, Tag, iLen >= 256 ? "81" : "", iLen / 2, szBuf) < 0)
        return {};
    return pOutTLV;
}

int32_t ErrLog(const char *szMsg1, const char *szFile1, int32_t nErr) {
    int32_t iIsLog = 123;
    if (iIsLog != 123)
        return 0;

    char szLogFileAddr[MAXFILELEN] = {0};
    const auto pathLength = GetModuleFileNameA(GetCurrentModule(), szLogFileAddr, sizeof(szLogFileAddr));
    if (pathLength == 0 || pathLength >= sizeof(szLogFileAddr))
        return 1;
    char *fileName = strrchr(szLogFileAddr, '\\');
    if (!fileName || _snprintf_s(fileName, sizeof(szLogFileAddr) - (fileName - szLogFileAddr), _TRUNCATE,
                                 "\\%s.txt", szFile1 && *szFile1 ? szFile1 : "hbLog") < 0)
        return 1;

    const time_t tv = time(nullptr);
    tm local_t{};
    FILE *fp = nullptr;
    if (localtime_s(&local_t, &tv) != 0 || fopen_s(&fp, szLogFileAddr, "a") != 0)
        return -1;

    fprintf_s(fp, "%2d-%2d %d:%d:%d L[%04x] %s\n", local_t.tm_mon + 1, local_t.tm_mday, local_t.tm_hour,
              local_t.tm_min, local_t.tm_sec, static_cast<uint32_t>(nErr), szMsg1);

    fclose(fp);

    return 0;
}
