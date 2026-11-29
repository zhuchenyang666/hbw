#include "HBW0001.h"
#include <cstdio>
#include <memory>
#include "CCommFuntion.h"
#include "CDefineFile.h"
#include "READER.h"

int32_t MakeCard_Run(
    const char *cWorkData, uint64_t nChannelID,
    WRITECARD_PTR pWriteCard, WRITELOG_PTR pWriteLog,
    const char *pData, const char *pDataRFU,
    char *pDataRecv, char *cErrTxt
) {
    //信息描述缓冲区
    char cInfo[MAX_BUF_SIZE];
    cErrTxt[0] = '\0';

    //创建CREADER实例
    const std::unique_ptr<CREADER> reader(new(std::nothrow) CREADER(pWriteCard, pWriteLog, nChannelID, cErrTxt));
    if (!reader) {
        sprintf_s(cErrTxt, MAX_BUF_SIZE, "%s:%d Init CREADER failed", __FUNCTION__,__LINE__);
        return 1;
    }
    reader->fnWriteLog_(reader->ChannelHandle_, NORMAL_LEVEL, __FUNCTION__, 0, "Init CREADER", reader->ErrTxt_);

    char configPath[MAX_PATH];
    if (!GetConfigPath(configPath, cErrTxt)) return 2;
    //加载连接信息 密钥相关配置文件 读取 config.ini，配置失败时返回 2。
    if (!reader->LoadConfig(configPath)) return 2;

    // 如连接加密机，在个人化接口调用前，连接加密机
    if (reader->ConnectType_ != 0) {
        reader->Hsm_.reset(new(std::nothrow) CHSMInterface(pWriteLog, nChannelID, cErrTxt));
        if (!reader->Hsm_) {
            sprintf_s(cErrTxt, MAX_BUF_SIZE, "%s:%d Init CHSMInterface failed", __FUNCTION__, __LINE__);
            return 1;
        }
        //加载ip port 相关配置文件 读取 config.ini，配置失败时返回 2。
        if (!reader->Hsm_->LoadConfig(configPath)) return 2;
        //进行socket连接
        reader->SockStatus_ = reader->Hsm_->dwHsmConnect();
        if (reader->SockStatus_ < 0) {
            if (pDataRecv) sprintf_s(pDataRecv, MAX_BUF_SIZE, "HSMIP:%s HSMPORT: %d", reader->Hsm_->IP_, reader->Hsm_->Port_);
            sprintf_s(cInfo, MAX_BUF_SIZE, "连接加密机失败,错误代码：%x,HSMIP:%s HSMPORT: %d", reader->SockStatus_, reader->Hsm_->IP_, reader->Hsm_->Port_);
            reader->fnWriteLog_(nChannelID, NORMAL_LEVEL, __FUNCTION__, 2, cInfo, reader->ErrTxt_);
            return 3;
        }
    }

    return reader->MakeCard_PersonalIC(pData, pDataRFU, pDataRecv);
}

int32_t MakeCard_Run_Local(WRITECARD_PTR pWriteCard, WRITELOG_PTR pWriteLog, const char *pData, char *cErrTxt) {
    return MakeCard_Run(nullptr, 0, pWriteCard, pWriteLog, pData, nullptr, nullptr, cErrTxt);
}
