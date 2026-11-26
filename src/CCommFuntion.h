#pragma once
#include <cstdint>
#include <string>

bool DGI(char *pOutDIG, size_t outSize, const char *DGI, const char *szFormat, ...);
std::string TLV(uint16_t Tag, const char *szFormat, ...);
int32_t ErrLog(const char *szMsg1, const char *szFile1, int32_t nErr);
