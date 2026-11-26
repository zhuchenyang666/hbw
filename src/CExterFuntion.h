#pragma once
#include <cstdint>

typedef int32_t (__stdcall *WRITECARDTYPE)(char *cWorkData, int32_t mReader, int32_t iInLen, uint8_t *cInData, int32_t *iOutLen, uint8_t *cOutData, char *cErrTxt);

typedef int32_t (__stdcall *WRITELOGTYPE)(int32_t mReader, int32_t iOutLevel, char *cModuleName, int32_t iWriteCode, char *cWriteInfo, char *cErrTxt);
