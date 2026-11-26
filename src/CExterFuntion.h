#pragma once
#include <cstdint>

typedef int32_t (__stdcall *WRITECARDTYPE)(
    const char *cWorkData, int32_t mReader,
    int32_t iInLen, const char *cInData,
    int32_t *iOutLen, char *cOutData,
    char *cErrTxt
);

typedef int32_t (__stdcall *WRITELOGTYPE)(
    int32_t mReader,
    int32_t iOutLevel, const char *cModuleName, int32_t iWriteCode, const char *cWriteInfo,
    char *cErrTxt
);
