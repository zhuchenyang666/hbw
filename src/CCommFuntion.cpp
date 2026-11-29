#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include "CardCrypto.h"
#include "CCommFuntion.h"
#include "CDefineFile.h"

HMODULE GetCurrentModule() {
    static constexpr char anchor{};
    HMODULE module{};
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       &anchor, &module);
    return module;
}

bool GetConfigPath(char *path, char *errTxt) {
    if (!path) {
        sprintf_s(errTxt, MAX_BUF_SIZE, "%s:%d Invalid config.ini path buffer", __FUNCTION__, __LINE__);
        return false;
    }
    path[0] = '\0';
    const HMODULE module = GetCurrentModule();
    if (!module) {
        sprintf_s(errTxt, MAX_BUF_SIZE, "%s:%d Get dll module handle failed", __FUNCTION__, __LINE__);
        return false;
    }

    const DWORD pathLength = GetModuleFileNameA(module, path, MAX_PATH);
    if (pathLength == 0) {
        const DWORD error = GetLastError();
        sprintf_s(errTxt, MAX_BUF_SIZE, "%s:%d Get dll path failed (Win32 error %lu)", __FUNCTION__, __LINE__, error);
        return false;
    }
    if (pathLength >= MAX_PATH) {
        path[0] = '\0';
        sprintf_s(errTxt, MAX_BUF_SIZE, "%s:%d dll path is too long", __FUNCTION__, __LINE__);
        return false;
    }

    char *separator = strrchr(path, '\\');
    if (!separator) {
        path[0] = '\0';
        sprintf_s(errTxt, MAX_BUF_SIZE, "%s:%d dll path has no directory separator", __FUNCTION__, __LINE__);
        return false;
    }
    const size_t remaining = MAX_PATH - (separator - path);
    //以'/' '\\'开头 不需要prefix ，否则需要添加'\\'
    const char *prefix = (CONFIG_FILE_NAME[0] == '\\' || CONFIG_FILE_NAME[0] == '/') ? "" : "\\";
    if (_snprintf_s(separator, remaining, _TRUNCATE, "%s%s", prefix, CONFIG_FILE_NAME) < 0) {
        path[0] = '\0';
        sprintf_s(errTxt, MAX_BUF_SIZE, "%s:%d config.ini path is too long", __FUNCTION__, __LINE__);
        return false;
    }
    return true;
}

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

    char szLogFileAddr[MAX_BUF_SIZE] = {0};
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
