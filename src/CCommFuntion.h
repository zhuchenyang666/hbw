#pragma once
#include <cstdint>
#include <string>
#include <windows.h>

/**
 * @brief 获取包含本函数的模块句柄，不增加模块引用计数。
 * @return 成功返回模块句柄，失败返回 nullptr。
 * @date 修改日期：2026-11-29
 * @author 修改人：pigzhu
 */
HMODULE GetCurrentModule();

/**
 * @brief 获取当前模块同目录下配置文件的绝对路径，文件名可带或不带路径分隔符前缀。
 * @param[out] path 接收路径的字符缓冲区，容量至少为 MAX_PATH（260）字节。
 * @param[out] errTxt 接收失败原因的缓冲区，容量至少为 1024 字节。
 * @return 成功返回 true。失败返回 false，并将原因写入 errTxt。
 * @date 修改日期：2026-11-29
 * @author 修改人：pigzhu
 */
bool GetConfigPath(char *path, char *errTxt);

bool DGI(char *pOutDIG, size_t outSize, const char *DGI, const char *szFormat, ...);

std::string TLV(uint16_t Tag, const char *szFormat, ...);

int32_t ErrLog(const char *szMsg1, const char *szFile1, int32_t nErr);
