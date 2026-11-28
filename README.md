# HBW0001 制卡流程与银行版本适配规范

更新日期：2026-11-28  
维护人：pigzhu  
当前工程：D:/develop/c/clion/hbw  
原始参考工程：D:/develop/c/vs2026/wjj/HBW0001_广西农信UICS2021双算法借记卡(DP中电信科)_交通部版

## 1. 文档用途

以当前源码为依据，记录 MakeCard_Run 的完整主流程和维护规范，供后续更新不同银行、新旧版本 HBW0001.dll 时参考。每个银行的输入格式、芯片、AID、DGI、密钥、安全通道和 HSM 协议都要根据该版本源码或正式文档确认。

本次同步文档，并移除入口与两个回调的 __stdcall。编译通过不等于实体卡个人化通过。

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
| src/CardCrypto.h、.cpp | 制卡密码组合流程、转换适配、模块句柄获取和 qmin/qmax 模板 |
| src/HexUtil.h、.cpp | 十六进制文本和字节串转换 |
| src/CCommFuntion.h、.cpp | DGI、TLV 格式化和文件日志 |
| src/CDefineFile.h | 芯片编号、日志级别和常量 |
| ../cryptokit | 直接引用的 SM4、DES/3DES、BASE 源码 |

当前 CMake 编译本地 src/HexUtil.cpp。早期曾引用 ../scard/HexUtil.cpp。HBW 的读写卡动作通过外部回调完成，当前没有编译 SCARD 读卡器连接和通信逻辑。

## 3. MakeCard_Run 接口与 ABI

~~~cpp
extern "C" int32_t MakeCard_Run(
    const char *cWorkData, int32_t nChannelID,
    WRITECARDTYPE pWriteCard, WRITELOGTYPE pWriteLog,
    const char *pData, const char *pDataRFU,
    char *pDataRecv, char *cErrTxt);
~~~

| 参数 | 当前实际约定 |
| --- | --- |
| cWorkData | 保留参数。入口没有把它复制到 Card.cWorkData，CardCommand 透传给回调的正是该成员，实际恒为空字符串 |
| nChannelID | 32 位通道号，保存到 CREADER 和 HSM，传给回调的 mReader。x64 下若宿主传 HANDLE（8 字节）会被截断，见 HBW0001.h 的 @bug 注记 |
| pWriteCard | 有效的读写卡回调 |
| pWriteLog | 有效的日志回调 |
| pData | 以空字符结尾的个人化文本，包含 CARDDATA 标签 |
| pDataRFU | 保留参数，当前个人化主流程未读取 |
| pDataRecv | 调用方提供至少 1024 字节，当前主要在 HSM 连接失败时写入地址和端口 |
| cErrTxt | 调用方提供至少 1024 字节，输出以空字符结尾的执行信息 |

入口参数现为 const char *，const 限定本身不改变参数宽度和名称修饰。

调用约定自 2026-11-28 起统一为 __cdecl，入口和两个回调都不再使用 __stdcall。这是 x86 上的 ABI 变更：按旧 stdcall 声明编译的宿主必须重新编译，否则参数栈的清理方不一致，调用返回后栈指针会偏移。x64 只有一套调用约定，此项无影响。

当前入口没有全面检查空指针。pData、cErrTxt 和两个回调必须满足约定。当前 HSM 失败分支允许 pDataRecv 为空，标准调用方仍应按 1024 字节提供。

必须保持入口的参数数量、顺序、位宽和 C 链接。指针宽度随 x86/x64 改变，不能用 uint32_t 存放模块或套接字句柄。

### 3.1 回调

~~~cpp
typedef int32_t (*WRITECARDTYPE)(
    const char *cWorkData, uint32_t mReader,
    uint32_t iInLen, const char *cInData,
    uint32_t *iOutLen, char *cOutData,
    char *cErrTxt);

typedef int32_t (*WRITELOGTYPE)(
    uint32_t mReader, uint32_t iOutLevel,
    const char *cModuleName, uint32_t iWriteCode,
    const char *cWriteInfo, char *cErrTxt);
~~~

CardCommand 发送的是 APDU 十六进制文本，iInLen 来自 strlen，单位为字符。响应也按十六进制文本处理，iOutLen 表示响应字符数，末尾四个字符对应 SW1/SW2。RESET 是特殊命令文本。回调返回 0 表示执行成功。

CardCommand 的回调响应缓冲区为 1024 字节，回调接口没有容量参数，回调实现必须遵守容量及字符串结尾约定。

日志回调的 cModuleName 是 const char *，指向字面量或成员中保存的“当前操作名”，不再占用缓冲区；cErrTxt 与 cErrInfo 由各函数在栈上声明，容量为 512 或 1024 字节，入口输出缓冲区的 1024 字节约定不能直接套到所有日志回调。

### 3.2 导出表与包装入口

导出统一由 HBW0001.h 的 MAKECARD_EXPORT 控制，展开为 __declspec(dllexport)，不使用 .def，也不再按架构分支。

入口与回调去掉 __stdcall 后，x86 的符号修饰只剩一个前导下划线，下划线不进导出表，因此 x86 和 x64 都能直接导出裸名，不再需要 /EXPORT 别名。原有那条别名链接指令已删除。

当前源码另有包装入口 MakeCard_Run_Local，它接收四个参数，内部用空工作参数、通道 0、空保留参数和空接收缓冲区调用原入口。它不改变配置来源，是否连接 HSM 仍由 Hsm.ini 的 ConnectType 决定，不能仅凭名称假定它一定走本地路径。它不替代原入口 ABI。

导出现为两项：MakeCard_Run 和 MakeCard_Run_Local。x64 已按 out/msvc_amd64_release/HBW0001.dll 的实际导出表核对，x86 未实测。

历史基线要求 DLL 仅导出 MakeCard_Run。若需要严格遵守该基线，应单独确认如何处理包装入口。

## 4. 完整调用链

~~~text
MakeCard_Run
  → CREADER::Instance() 取单例，非首次调用先 ResetData 原地重建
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
  → 返回个人化结果
~~~

### 4.1 CREADER 初始化

固定标量和字符串默认值保存在 READER.h 的成员声明中，例如 DGI0402 为 "7000"、DGI8205 为 "8205"。默认值在进入构造函数体前生效。

CREADER 现为单例。Instance() 首次调用构造静态实例，后续调用先执行 this->~CREADER()，再用 ::new(this) CREADER() 在原地址重建，因此每次制卡从干净的成员状态开始。析构只在 ResetData 和 DLL 卸载时发生，正常流程不会析构局部对象。

该设计只适用于串行制卡。firstCall 与单例实例都没有同步保护，多线程同时进入会重复重建或改写同一份数据。调用方必须保证 MakeCard_Run 不并发调用。

构造函数执行三组文本主密钥到字节串的转换，并以当前 DLL 所在目录拼出 Hsm.ini。GetCurrentModule 使用 GetModuleHandleExA，传入模块内静态对象地址及 FROM_ADDRESS、UNCHANGED_REFCOUNT 标志。若改用链接器符号方案，符号必须准确命名为 __ImageBase。

入口在绑定日志回调之前调用 Instance()。ResetData 重建后 fnWriteLogType 为空，构造函数取路径失败的分支已按此判空（if (fnWriteLogType)）。因此该异常路径不会崩溃，但错误信息不会写进日志，只能靠返回码判断。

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

当前分段器未完成通用长度和标记验证，具体表现有三处。一是 [99] 之后的尾部被整段拷贝进 uint8_t pData8[100]，尾部超过 100 字符会越界写栈。二是七段 memcpy 的长度取自相邻标记下标之差，没有任何上限校验，标记缺失或乱序时差值可能超出 10000 字节缓冲区。三是 dwGetCardData_JN 恒返回 0，入口的 dwRet != 0 分支实际不可达。适配其他银行时必须核对标记、顺序和长度。

标签解析会更新 CREADER 成员，bGetDGI 根据这些字段拼装 DGI。当前入口未检查七个标签解析方法及 bGetDGI 的返回值。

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

dwAuthention 通过 INITIALIZE UPDATE 处理协议、挑战数据和卡片密文，生成会话密钥、校验并完成认证。当前主机挑战值固定为 2021222324252627，卡片响应中偏移 11 为协议字节（写入 bAlgSCP），偏移 12～19 为卡片挑战，偏移 20～27 为卡片密文。dwAPDU 根据 bIsAuth、bSafe、bAlgSCP、pbInitVec 等状态组织 MAC、加密和填充，再进入 CardCommand。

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

个人化函数返回后，入口断开已连接的 HSM 并清除连接状态。CREADER 析构函数也含连接释放路径，单例又只在 ResetData 时析构，应保持正常路径先断开并把 iSockId 置 0，避免重建时重复释放。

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
7. 验证 MSVC x86 与 MSVC x64。构建只用 MSVC，不要求 MinGW/GCC 兼容。
8. 检查 PE 架构、导出表、运行库依赖及按名称加载。
9. 验证算法向量及可比对的原版行为，再按授权完成实体卡与 HSM 联调。
10. 交付银行版本差异、构建记录和未验证事项，更新本文对应快照。

## 7. 确定的代码规范

- C++11，Windows x86/x64，仅用 MSVC 构建。导出为纯 C 接口（extern "C" + __cdecl），其他编译器按 C 接口调用即可。
- 头文件 #pragma once，不使用 include guard、stdafx、预编译头或 MFC。
- AT&T 花括号风格，左花括号同行。
- 使用 uint8_t、uint16_t、uint32_t、int32_t 等定宽整数，不加 std::。
- 文本用 char，空返回用 void，布尔用 bool，去掉 VOID、CHAR、IN、OUT、INOUT 等冗余别名和空标记。
- 保留 Windows API 必需的句柄与 SOCKET。导入导出和回调统一用 __cdecl，不写 __stdcall。
- memcpy、memcmp 等可直接用原名，std::string、std::vector 按实际需要保留限定符。两数取小、取大统一用 CardCrypto.h 中的 qmin/qmax，不引入 std::min/std::max；同时保持 NOMINMAX 与 WIN32_LEAN_AND_MEAN 编译定义。
- 接口声明和 Doxygen 注释放 HBW0001.h，实现放 HBW0001.cpp。
- 注释使用 @brief、@param、@return、@date、@author，修改人为 pigzhu，日期按实际变更填写。本次为 2026-11-28。
- 固定默认值放成员声明，例如 char DGI0402[1024] = "7000";，不能把非空字符串默认值改成空。
- 固定标识串（模块名、索引号等）用 const char * 直接指向字面量，不拷贝进成员缓冲区；初值写 ""，不能写 nullptr。cModuleName 表示"当前操作名"，由业务入口赋值，CardCommand、SendDataToHost 等子函数沿用上层名字，供日志归属使用，因此它必须是成员而非局部变量。
- 空成员数组使用 {}，标量默认值直接写在成员声明，构造函数保留运行时转换及路径处理。
- 日志用的擦写缓冲（cErrTxt、cErrInfo）在各函数内声明为局部变量，不挂在 CREADER 或 CHSMInterface 上，避免单例常驻无用的大缓冲。
- 成员已在声明处用 {} 或初值完成默认初始化，构造函数不得再重复 memset 或重复赋零；构造里只保留非零初值、运行时转换和路径处理。
- 局部数组按首次使用判断。先完整写入的输出数组可不清零，只需空字符串时独立声明后设置 buffer[0] = '\0';。
- {'\0'} 与 {} 都会清零整个数组。运行中重置、部分写入后读取及算法零填充必须保留。
- 字符串、格式化、时间和文件操作使用对应 _s 接口并提供真实容量，不能用 sizeof(pointer) 充当缓冲区大小。
- MakeCard_Run 的 cErrTxt、pDataRecv 各至少 1024 字节，保持八参数顺序与宽度。
- 十六进制转换直接调用 HexUtil.h 的 HexUtil_HexToBytes 与 HexUtil_BytesToHex，CardCrypto 不再提供包装函数。两者参数都是输出在前、输入在后，长度语义不同：HexUtil_HexToBytes 的第三个参数是输入十六进制字符数（输出字节数为其一半），HexUtil_BytesToHex 的第三个参数是输入字节数（输出字符数为其两倍）。源缓冲区本身是 uint8_t 时才需要显式转换，char 缓冲区不要加多余的类型转换。
- SM4、DES/3DES、BASE 直接编译复用 cryptokit 源码，不复制算法实现。
- CMake 保持单个 HBW0001 DLL 业务目标，不额外拆算法库或默认测试目标。
- cryptokit 保持 ../cryptokit 相对路径引用，由 CMake 以 CRYPTOKIT_DIR 变量直接编译 sm4.cpp、des.cpp、base.cpp，不引入包管理器、FetchContent 或网络下载；configure 阶段校验该目录存在，缺失时直接报错。代价是本工程不能单独检出构建，必须与 cryptokit 目录同级摆放。
- MSVC 使用默认的 /MD，目标机需具备对应 VC 运行库；若要求单文件交付，应改为 /MT 并重新验证。
- CREADER 为单例，只支持串行制卡。不要依赖两次调用之间保留的成员状态，需要跨阶段传递的值由入口显式赋值。
- 公开名称由源码的 __declspec(dllexport) 控制，不使用 .def，不按架构分支。x86 与 x64 均导出裸名，发布前按第 3.2 节核对导出表。
- 改动采用最小完整范围，保持默认值、错误处理和必要验证。缺失源码、接口歧义或权限问题应明确说明。

## 8. 修改持久化与验证范围

会话中曾出现头文件已有默认值、构造函数又出现旧赋值，以及不同时间读盘内容不一致。具体写回来源未查明，不能直接归因于 IDE。修改后应重新读取绝对路径对应文件、确认内容，再构建实际工程。

务必区分原 VS 工程的 READER.cpp/READER.h 与 HBW 的 src/READER.cpp/src/READER.h。同名文件不能混用。

已有一次默认值核对覆盖原构造函数的 99 个字符串、14 个标量、179 个清零数组，以及三组运行时派生密钥和配置路径。该结果属于当时快照，后续改动应重新核对。

当前仍依赖 Windows 模块 API、配置 API、Winsock 和 _s 接口，只能在 Windows 上构建和运行。

本次文档基于 2026-11-29 源码读取。已重新构建 MSVC x64，导出表仍为 MakeCard_Run、MakeCard_Run_Local，均为无修饰名称；sizeof(CREADER) 为 149,624，sizeof(CHSMInterface) 为 4,280（编译期模板探针核对）。x86 与 MinGW 未构建；x86 的调用约定变更属于 ABI 变更，需与宿主程序一并重新编译后联调。也没有重新运行制卡或硬件联调，发布时必须针对实际待交付产物重新验证。

## 9. 文档变更记录

| 日期 | 内容 |
| --- | --- |
| 2026-11-26 | 建立文档，按当时源码记录主流程、接口、返码和代码规范。 |
| 2026-11-28 | 同步 CREADER 单例化改造、入口与回调的 const 参数、包装入口更名为 MakeCard_Run_Local、x64 导出表实测结果，细化 dwGetCardData_JN 的已知越界风险；移除入口与两个回调的 __stdcall，导出统一为 __declspec(dllexport)；CMake 收敛为仅 MSVC 构建；std::min 改为 qmin/qmax 模板；十六进制转换去掉 hex_bytes_u/bytes_hex_u 包装，统一直调 HexUtil_HexToBytes / HexUtil_BytesToHex 并换算长度，加解密接口的只读参数补 const。 |
| 2026-11-29 | 回调 typedef 的 mReader、iInLen、iOutLen、iOutLevel、iWriteCode 统一为 uint32_t；cModuleName 由缓冲区改为 const char * 指针（表示当前操作名，子函数沿用上层名字）；cErrTxt、cErrInfo 由成员下放为各函数局部；CHSMInterface 的只读标识串改为指针、去掉未使用的 szLogFile、m_ip 缩至 64 字节；CREADER 149,624 字节、CHSMInterface 4,280 字节。 |
