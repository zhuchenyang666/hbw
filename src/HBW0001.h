#pragma once
#include "CDefineFile.h"
// 入口与回调统一使用 Windows 默认的 __cdecl，x86 导出名不再带 @nn 修饰。
#define MAKECARD_EXPORT __declspec(dllexport)

extern "C" {
/**
 * @brief 函数名称：MakeCard_Run；函数功能：解析个人化数据，按配置完成接触式 IC 卡个人化及加密机通信。
 * @param[in] cWorkData 保留的工作参数；当前实现未读取该参数。
 * @param[in] nChannelID 读写器句柄，固定 uint64_t 宽度，原样传给读写卡和日志回调；不要直接使用 SCARDCONTEXT。
 * @param[in] pWriteCard 读写卡回调函数，必须提供有效函数地址。
 * @param[in] pWriteLog 日志回调函数，必须提供有效函数地址。
 * @param[in] pData 以空字符结尾的个人化数据，包含 <CARDDATA> 和 </CARDDATA> 标签。
 * @param[in] pDataRFU 保留参数；当前实现未读取该参数。
 * @param[out] pDataRecv 调用方提供的输出缓冲区，容量至少为 1024 字节；加密机连接失败时写入地址和端口信息。
 * @param[out] cErrTxt 调用方提供的失败原因缓冲区，容量至少为 1024 字节，入口初始化为空。配置失败时写入配置错误原因，其他路径可由回调写入。
 * @return 0 表示成功，1 表示制卡或加密机接口内存分配失败，2 表示配置加载失败，3 表示加密机连接失败，11 表示个人化数据为空或长度无效。
 *         23 表示芯片类型不受支持；其他非零值为个人化流程或下层接口返回的错误码。
 * @date 修改日期：2026-11-29
 * @author 修改人：pigzhu
 * @note nChannelID 由 uint32_t 改为 uint64_t，x86/x64 均为 8 字节；宿主必须使用同宽类型并重新编译。
 */
MAKECARD_EXPORT int32_t MakeCard_Run(
    const char *cWorkData, uint64_t nChannelID,
    WRITECARD_PTR pWriteCard, WRITELOG_PTR pWriteLog,
    const char *pData, const char *pDataRFU,
    char *pDataRecv, char *cErrTxt
);

//不连加密机
MAKECARD_EXPORT int32_t MakeCard_Run_Local(WRITECARD_PTR pWriteCard, WRITELOG_PTR pWriteLog, const char *pData, char *cErrTxt);
}
