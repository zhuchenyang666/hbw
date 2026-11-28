#pragma once
#include <cstdint>

typedef int32_t (*WRITECARDTYPE)(
    const char *cWorkData, uint32_t mReader,
    uint32_t iInLen, const char *cInData,
    uint32_t *iOutLen, char *cOutData,
    char *cErrTxt
);

typedef int32_t (*WRITELOGTYPE)(
    uint32_t mReader,
    uint32_t iOutLevel, const char *cModuleName, uint32_t iWriteCode, const char *cWriteInfo,
    char *cErrTxt
);
