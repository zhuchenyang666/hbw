# HBW0001 制卡流程与银行版本适配规范

更新日期：2026-11-26  
维护人：pigzhu  
当前工程：D:/develop/c/clion/hbw  
原始参考工程：D:/develop/c/vs2026/wjj/HBW0001_广西农信UICS2021双算法借记卡(DP中电信科)_交通部版

## 1. 文档用途

以当前源码为依据，记录 MakeCard_Run 的完整主流程和维护规范，供后续更新不同银行、新旧版本 HBW0001.dll 时参考。每个银行的输入格式、芯片、AID、DGI、密钥、安全通道和 HSM 协议都要根据该版本源码或正式文档确认。

本次仅生成文档，保留当前代码。编译通过不等于实体卡个人化通过。

## 2. 源码分工

| 文件 | 职责 |
| --- | --- |
| src/HBW0001.h | 入口声明和 Doxygen 接口注释 |
| src/HBW0001.cpp | MakeCard_Run、内部 MakeCard_PersonalIC 和包装入口 |
| src/CExterFuntion.h | WRITECARDTYPE、WRITELOGTYPE 回调声明 |
| src/READER.h | CREADER 成员和默认值 |
| src/READER.cpp | 数据分段、标签解析、DGI 组装、认证、安全报文、APDU 和密钥更新 |
| src/DGI_HD175-JAVA.CPP | 海大系列安装及个人化方法 |
| src/DGI_THD88-JAVA.CPP | 同方系列安装及个人化方法 |
| src/DGI_DMT-JAVA.CPP | 大唐系列安装及个人化方法 |
| src/DGI_FM-JAVA.CPP | 复旦系列安装及个人化方法 |
| src/HSMInterface.h、.cpp | 加密机连接、收发、命令封装及密钥文件读取 |
| src/CardCrypto.h、.cpp | 制卡密码组合流程、转换适配和模块句柄获取 |
| src/HexUtil.h、.cpp | 十六进制文本和字节串转换 |
| src/CCommFuntion.h、.cpp | DGI、TLV 格式化和文件日志 |
| src/CDefineFile.h | 芯片编号、日志级别和常量 |
| ../cryptokit | 直接引用的 SM4、DES/3DES、BASE 源码 |

当前 CMake 编译本地 src/HexUtil.cpp。早期曾引用 ../scard/HexUtil.cpp。HBW 的读写卡动作通过外部回调完成，当前没有编译 SCARD 读卡器连接和通信逻辑。

## 3. MakeCard_Run 接口与 ABI

~~~cpp
extern "C" int32_t __stdcall MakeCard_Run(
    char *cWorkData, int32_t nChannelID,
    WRITECARDTYPE pWriteCard, WRITELOGTYPE pWriteLog,
    uint8_t *pData, uint8_t *pDataRFU,
    uint8_t *pDataRecv, char *cErrTxt);
~~~

| 参数 | 当前实际约定 |
| --- | --- |
| cWorkData | 保留参数。入口没有把它复制到 Card.cWorkData，不能假定透传到回调 |
| nChannelID | 保存到 CREADER 和 HSM，传给后续回调 |
| pWriteCard | 有效的读写卡回调 |
| pWriteLog | 有效的日志回调 |
| pData | 以空字符结尾的个人化文本，包含 CARDDATA 标签 |
| pDataRFU | 保留参数，当前个人化主流程未读取 |
| pDataRecv | 调用方提供至少 1024 字节，当前主要在 HSM 连接失败时写入地址和端口 |
| cErrTxt | 调用方提供至少 1024 字节，输出以空字符结尾的执行信息 |

当前入口没有全面检查空指针。pData、cErrTxt 和两个回调必须满足约定。当前 HSM 失败分支允许 pDataRecv 为空，标准调用方仍应按 1024 字节提供。

必须保持原入口的参数数量、顺序、位宽、C 链接和 __stdcall。指针宽度随 x86/x64 改变，不能用 uint32_t 存放模块或套接字句柄。

### 3.1 回调

~~~cpp
typedef int32_t (__stdcall *WRITECARDTYPE)(
    char *cWorkData, int32_t mReader, int32_t iInLen,
    uint8_t *cInData, int32_t *iOutLen,
    uint8_t *cOutData, char *cErrTxt);

typedef int32_t (__stdcall *WRITELOGTYPE)(
    int32_t mReader, int32_t iOutLevel,
    char *cModuleName, int32_t iWriteCode,
    char *cWriteInfo, char *cErrTxt);
~~~

CardCommand 发送的是 APDU 十六进制文本，iInLen 来自 strlen，单位为字符。响应也按十六进制文本处理，iOutLen 表示响应字符数，末尾四个字符对应 SW1/SW2。RESET 是特殊命令文本。回调返回 0 表示执行成功。

CardCommand 的回调响应缓冲区为 1024 字节，回调接口没有容量参数，回调实现必须遵守容量及字符串结尾约定。

日志回调输出参数在各内部函数中的缓冲区有 512 或 1024 字节，入口输出缓冲区的 1024 字节约定不能直接套到所有日志回调。

### 3.2 当前包装入口与导出差异

历史基线要求 DLL 仅导出 MakeCard_Run，x86 通过链接指令保持无修饰的公开名称，其他现有构建使用 __declspec(dllexport)，不使用 .def。

当前源码还新增了 MakeCard_Run_New，它接收四个参数，内部用空工作参数、通道 0、空保留参数和空接收缓冲区调用原入口。它不替代原入口 ABI。

当前头文件也为该包装入口声明了导出属性，因此部分架构可能增加导出，发布前必须核对实际导出表。若继续执行“仅导出 MakeCard_Run”的基线，应单独确认如何处理包装入口。本次保持现状。

## 4. 完整调用链

~~~text
MakeCard_Run
  → 构造 CREADER 和其 HSM 成员
  → 设置读写卡回调、日志回调和通道
  → 读取 Hsm.ini 的 ConnectType、ChipType
  → 非本地模式连接 HSM，失败返回 2
  → MakeCard_PersonalIC
      → 提取 CARDDATA
      → dwGetCardData_JN 切分七组应用
      → bGetTag_ZY1～bGetTag_ZY7 解析标签和密钥字段
      → bGetDGI 组装写卡数据
      → 按 ChipType 安装应用
      → 电子现金个人化
      → 非接触个人化
      → 借贷记个人化
      → ConnectType 为 2 时执行 dwPutKey
  → 按连接状态断开 HSM
  → 返回个人化结果并析构局部对象
~~~

### 4.1 CREADER 初始化

固定标量和字符串默认值保存在 READER.h 的成员声明中，例如 DGI0402 为 "7000"、DGI8205 为 "8205"。默认值在进入构造函数体前生效。

构造函数执行三组文本主密钥到字节串的转换，并以当前 DLL 所在目录拼出 Hsm.ini。

当前 GetCurrentModule 使用 GetModuleHandleExA，传入模块内静态对象地址及 FROM_ADDRESS、UNCHANGED_REFCOUNT 标志。若改用链接器符号方案，符号必须准确命名为 __ImageBase。

构造发生在入口绑定日志回调之前。当前构造函数的路径获取失败分支调用日志回调，该异常路径存在回调尚未设置的问题，后续修复需要单独验证。

### 4.2 配置和 HSM

Hsm.ini 位于 DLL 同目录，配置节为 server。

| 配置 | 默认值 | 含义 |
| --- | --- | --- |
| ConnectType | 1 | 0 采用本地处理，非 0 连接 HSM，2 还会执行 PUT KEY |
| ChipType | 3 | 芯片分支编号 |
| MAIN | 无有效默认地址 | HSM 地址 |
| port | 0 | HSM TCP 端口 |

HSM 使用 Winsock，实际连接保存在 SOCKET m_Socket 中。当前 iSockId 主要作为连接成功状态。连接失败时入口返回 2，填写地址、端口和错误信息。

密钥文件位于 DLL 目录下 KeyVault 子目录，按索引和 .KMC、.KEK、.KMU 后缀读取。Value、CheckValue、索引及命令格式必须按目标银行协议核对。

### 4.3 提取 CARDDATA

主流程查找 <CARDDATA> 和 </CARDDATA>，将中间文本复制到 19856 字节数组，实际接受长度为 1～19855 字符。当前错误文本仍写有旧的“9856”，判断上限以实际代码为准。

dwGetCardData_JN 依赖下列标记顺序分段，每组输出缓冲区为 10000 字节。

| 标记 | 输出 | 解析方法 | 应用 |
| --- | --- | --- | --- |
| [10] | pData1 | bGetTag_ZY1 | 借贷记 |
| [20] | pData2 | bGetTag_ZY2 | 电子现金 |
| [30] | pData3 | bGetTag_ZY3 | 非接触/qPBOC |
| [40] | pData4 | bGetTag_ZY4 | 国密借贷记 |
| [50] | pData5 | bGetTag_ZY5 | 国密电子现金 |
| [60] | pData6 | bGetTag_ZY6 | 国密非接触 |
| [70] | pData7 | bGetTag_ZY7 | 小额支付扩展 |
| [99] | 内部尾部数据 | dwGetCardData_JN | 分段尾部标记 |

当前分段器未完成通用长度和标记验证。适配其他银行时必须核对标记、顺序和长度。标签解析会更新 CREADER 成员，bGetDGI 根据这些字段拼装 DGI。当前入口未检查七个标签解析方法及 bGetDGI 的返回值。

### 4.4 当前启用的芯片分支

| ChipType | 安装 | 电子现金 | 非接触 | 借贷记 | 安全级别 |
| --- | --- | --- | --- | --- | --- |
| 1，HD_V3250_CARD | dwInstall_HDV3250_JAVA | dwInitEC | dwInitQC | dwInitDC_HD175_JAVA | 1 |
| 3，THD89_JAVA_CARD | dwInstall_THD89JAVA | dwInitEC | dwInitQC | dwInitDC_THD89JAVA | 1 |
| 6，DTJAVA_SB_CARD | dwInstall_DT_SB | dwInitEC | dwInitQC | dwInitDC_DT | 1 |
| 2，FM_JAVA_CARD | dwInstall_FM1280_JAVA | dwInitEC | dwInitQC | dwInitDC_FM_JAVA | 0 |

每阶段失败即返回相应阶段代码。ConnectType 为 2 时，在上述步骤完成后执行 dwPutKey。其他芯片编号返回 23，源码中的注释分支不代表已支持的运行路径。

具体 SELECT、删除、INSTALL、STORE DATA、认证和 PUT KEY 由内部方法决定。各银行的 AID、安装参数、DGI 顺序、生命周期和密钥更新要求需逐项比对。

### 4.5 安全通道和 APDU

dwAuthention 通过 INITIALIZE UPDATE 处理协议、挑战数据和卡片密文，生成会话密钥、校验并完成认证。dwAPDU 根据 bIsAuth、bSafe、bAlgSCP、pbInitVec 等状态组织 MAC、加密和填充，再进入 CardCommand。

CardCommand 的当前规则如下。

- 回调失败时返回回调错误。
- 9000 表示成功，并复制响应。
- 61xx 构造 GET RESPONSE 后递归调用。
- 6Cxx 修改 Le 后递归调用。
- 其他 SW1/SW2 返回状态字数值。
- 响应长度无效或输出容量不足返回 2。

当前 61xx、6Cxx 递归没有统一重试次数上限。适配时还需确认读卡回调本身是否处理这些状态，避免重复处理。

cryptokit 提供密码算法基础实现。安全通道、密钥分散、MAC/CBC 组合、填充和 DGI 格式属于制卡业务层，替换算法时也必须保留其语义。当前 SM4 用于相关国密字段解密，未发现当前制卡链直接调用 SM3。Base64 当前纳入构建，但旧调用点主要为注释，不能据此假定所有数据都要做 Base64 解码。

### 4.6 返回和清理

个人化函数返回后，入口断开已连接的 HSM 并清除连接状态。CREADER 析构函数也含连接释放路径，应保持正常路径不会重复释放。

返回失败不代表回滚。已经执行的删除、安装、写数据或密钥更新可能改变卡片，重试应结合实际生命周期决定。

## 5. 返回码和日志

| 场景 | 返回值 |
| --- | --- |
| 成功 | 0 |
| HSM 连接失败 | 2 |
| CARDDATA 无效 | 11 |
| 不支持的芯片类型 | 23 |
| 海大、大唐、复旦安装/电子现金/非接/借贷记失败 | 17 / 18 / 19 / 20 |
| 上述分支 PUT KEY 失败 | 22 |
| 同方安装/电子现金/非接/借贷记失败 | 30 / 31 / 32 / 33 |
| 同方 PUT KEY 失败 | 35 |
| 其他下层错误 | 可能返回内部错误或状态字 |

返回码 2 也用于部分 APDU 错误，需同时查看模块日志。阶段代码可能覆盖下层数值，具体失败指令以回调日志为准。

ErrLog 写入模块目录附近的 hbLog.txt。当前部分日志可能包含个人化数据或密钥相关字段，调试和交付时应控制访问及脱敏，文档不记录真实生产密钥。

## 6. 新旧银行版本适配步骤

1. 固定原版源码、DLL 架构、配置和脱敏样例，确认银行、芯片及版本。
2. 核对入口、回调和结构体真实声明。保持 ABI，缺少定义时先确认。
3. 从入口追踪实际启用分支，核对 CARDDATA、分段、长度单位及文本/二进制表示。
4. 比对默认值、数组尺寸、AID、标签、DGI 顺序、安装参数和生命周期。
5. 比对认证、密钥分散、会话密钥、SM4、DES/3DES、MAC/CBC、填充、HSM 命令和 KeyVault。
6. 同步所有调用方，包括两个 1024 字节输出、回调响应格式和返回码处理。
7. 验证 MSVC x86、MSVC x64、MinGW x64。GCC x86 需有对应工具链后验证。
8. 检查 PE 架构、导出表、运行库依赖及按名称加载。
9. 验证算法向量及可比对的原版行为，再按授权完成实体卡与 HSM 联调。
10. 交付银行版本差异、构建记录和未验证事项，更新本文对应快照。

## 7. 确定的代码规范

- C++11，Windows x86/x64，兼顾 MSVC 与 MinGW。
- 头文件 #pragma once，不使用 include guard、stdafx、预编译头或 MFC。
- AT&T 花括号风格，左花括号同行。
- 使用 uint8_t、uint16_t、uint32_t、int32_t 等定宽整数，不加 std::。
- 文本用 char，空返回用 void，布尔用 bool，去掉 VOID、CHAR、IN、OUT、INOUT 等冗余别名和空标记。
- 保留 Windows API 必需的句柄、SOCKET 和 DLL/回调调用约定。
- memcpy、memcmp 等可直接用原名，std::string、std::vector、std::min 按实际需要保留限定符。
- 接口声明和 Doxygen 注释放 HBW0001.h，实现放 HBW0001.cpp。
- 注释使用 @brief、@param、@return、@date、@author，修改人为 pigzhu，日期按实际变更填写。本次为 2026-11-26。
- 固定默认值放成员声明，例如 char DGI0402[1024] = "7000";，不能把非空字符串默认值改成空。
- 空成员数组使用 {}，标量默认值直接写在成员声明，构造函数保留运行时转换及路径处理。
- 局部数组按首次使用判断。先完整写入的输出数组可不清零，只需空字符串时独立声明后设置 buffer[0] = '\0';。
- {'\0'} 与 {} 都会清零整个数组。运行中重置、部分写入后读取及算法零填充必须保留。
- 字符串、格式化、时间和文件操作使用对应 _s 接口并提供真实容量，不能用 sizeof(pointer) 充当缓冲区大小。
- MakeCard_Run 的 cErrTxt、pDataRecv 各至少 1024 字节，保留原八参数 ABI。
- HexUtil 负责十六进制转换。asc_hex_u 的长度是输出字节数，传 HexUtil 输入字符数时乘 2。
- SM4、DES/3DES、BASE 直接编译复用 cryptokit 源码，不复制算法实现。
- CMake 保持单个 HBW0001 DLL 业务目标，不额外拆算法库或默认测试目标。
- 公开名称由源码声明和必要链接选项控制，不使用 .def。包装入口的导出状态需按第 3.2 节单独核对。
- 改动采用最小完整范围，保持默认值、错误处理和必要验证。缺失源码、接口歧义或权限问题应明确说明。

## 8. 修改持久化与验证范围

会话中曾出现头文件已有默认值、构造函数又出现旧赋值，以及不同时间读盘内容不一致。具体写回来源未查明，不能直接归因于 IDE。修改后应重新读取绝对路径对应文件、确认内容，再构建实际工程。

务必区分原 VS 工程的 READER.cpp/READER.h 与 HBW 的 src/READER.cpp/src/READER.h。同名文件不能混用。

已有一次默认值核对覆盖原构造函数的 99 个字符串、14 个标量、179 个清零数组，以及三组运行时派生密钥和配置路径。该结果属于当时快照，后续改动应重新核对。

当前仍依赖 Windows 模块 API、配置 API、Winsock 和 _s 接口。MSVC/MinGW 编译器兼容不等于 Linux/macOS 平台兼容。

本次文档基于 2026-11-26 源码读取，没有重新运行制卡、硬件联调或全部架构的导出验证。发布时必须针对实际待交付产物重新验证。
