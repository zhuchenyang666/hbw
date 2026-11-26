#pragma once
#include "CExterFuntion.h"
#if defined(_MSC_VER) && defined(_M_IX86)
#define MAKECARD_EXPORT
#else
#define MAKECARD_EXPORT __declspec(dllexport)
#endif

/**
 * @brief 函数名称：MakeCard_Run；函数功能：解析个人化数据，按配置完成接触式 IC 卡个人化及加密机通信。
 * @param[in] cWorkData 保留的工作参数；当前实现未读取该参数。
 * @param[in] nChannelID 读写器通道标识，原样传给读写卡和日志回调。
 * @param[in] pWriteCard 读写卡回调函数，必须提供有效函数地址。
 * @param[in] pWriteLog 日志回调函数，必须提供有效函数地址。
 * @param[in] pData 以空字符结尾的个人化数据，包含 <CARDDATA> 和 </CARDDATA> 标签。
 * @param[in] pDataRFU 保留参数；当前实现未读取该参数。
 * @param[out] pDataRecv 调用方提供的输出缓冲区，容量至少为 1024 字节；加密机连接失败时写入地址和端口信息。
 * @param[out] cErrTxt 调用方提供的信息缓冲区，容量至少为 1024 字节，输出以空字符结尾的执行信息。
 * @return 0 表示成功；2 表示加密机连接失败；11 表示个人化数据为空或长度无效；
 *         23 表示芯片类型不受支持；其他非零值为个人化流程或下层接口返回的错误码。
 * @date 修改日期：2026-11-26
 * @author 修改人：pigzhu
 */

extern "C" {
    MAKECARD_EXPORT int32_t __stdcall MakeCard_Run(
        char *cWorkData, int32_t nChannelID,
        WRITECARDTYPE pWriteCard, WRITELOGTYPE pWriteLog,
        uint8_t *pData, uint8_t *pDataRFU,
        uint8_t *pDataRecv, char *cErrTxt
    );

    MAKECARD_EXPORT int32_t __stdcall MakeCard_Run_New(WRITECARDTYPE pWriteCard, WRITELOGTYPE pWriteLog, uint8_t *pData, char *cErrTxt);
}
