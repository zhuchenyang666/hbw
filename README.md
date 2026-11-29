# HBW0001 制卡流程与银行版本适配规范

更新日期：2026-11-29
维护人：pigzhu  
当前工程：D:/develop/c/clion/hbw  
原始参考工程：D:/develop/c/vs2026/wjj/HBW0001_广西农信UICS2021双算法借记卡(DP中电信科)_交通部版

## 1. 文档用途

以当前源码为依据，记录 MakeCard_Run 的完整主流程和维护规范，供后续更新不同银行、新旧版本 HBW0001.dll 时参考。每个银行的输入格式、芯片、AID、DGI、密钥、安全通道和 HSM 协议都要根据该版本源码或正式文档确认。

本文随源码变更同步更新，以仓库当前代码为准；编译通过不等于实体卡个人化通过。

## 2. 源码分工

| 文件 | 职责 |
| --- | --- |
| src/HBW0001.h | 入口声明和 Doxygen 接口注释 |
| src/HBW0001.cpp | MakeCard_Run 和包装入口 |
| src/READER.h | CREADER 成员和默认值 |
| src/READER.cpp | 个人化主流程、数据分段、标签解析、DGI 组装、认证、安全报文、APDU 和密钥更新 |
| src/DGI_HD175-JAVA.CPP | 海大系列安装及个人化方法 |
| src/DGI_THD88-JAVA.CPP | 同方系列安装及个人化方法 |
| src/DGI_DMT-JAVA.CPP | 大唐系列安装及个人化方法 |
| src/DGI_FM-JAVA.CPP | 复旦系列安装及个人化方法 |
| src/HSMInterface.h、.cpp | 独立的 CHSMInterface 加密机连接、收发、命令封装及 KeyVault 文件读取 |
| src/CardCrypto.h、.cpp | 制卡密码组合流程、转换适配和 qmin/qmax 模板 |
| src/HexUtil.h、.cpp | 十六进制文本和字节串转换 |
| src/CCommFuntion.h、.cpp | 模块句柄与配置路径获取、DGI/TLV 格式化和文件日志 |
| src/CDefineFile.h | 通用声明：WRITECARD_PTR/WRITELOG_PTR 回调、config.ini 文件名与节键常量（固定 ANSI）、芯片编号、日志级别 |
| ../cryptokit | 直接引用的 SM4、DES/3DES、BASE 源码 |

当前 CMake 编译本地 src/HexUtil.cpp。早期曾引用 ../scard/HexUtil.cpp。HBW 的读写卡动作通过外部回调完成，当前没有编译 SCARD 读卡器连接和通信逻辑。

## 3. MakeCard_Run 接口与 ABI

~~~cpp
extern "C" int32_t MakeCard_Run(
    const char *cWorkData, uint64_t nChannelID,
    WRITECARD_PTR pWriteCard, WRITELOG_PTR pWriteLog,
    const char *pData, const char *pDataRFU,
    char *pDataRecv, char *cErrTxt);
~~~

| 参数 | 当前实际约定 |
| --- | --- |
| cWorkData | 保留参数。入口没有把它复制到 Card.WorkData_，CardCommand 透传给回调的正是该成员，实际恒为空字符串 |
| nChannelID | 64 位读写器句柄，保存到 CREADER 和 HSM，传给回调的 mReader。固定 uint64_t 宽度，x86/x64 均为 8 字节；不使用 SCARDCONTEXT，避免把 winscard 类型带进导出接口 |
| pWriteCard | 有效的读写卡回调 |
| pWriteLog | 有效的日志回调 |
| pData | 以空字符结尾的个人化文本，包含 CARDDATA 标签 |
| pDataRFU | 保留参数，当前个人化主流程未读取 |
| pDataRecv | 调用方提供至少 1024 字节，当前主要在 HSM 连接失败时写入地址和端口 |
| cErrTxt | 调用方提供至少 1024 字节，入口置空。配置失败时写入配置错误原因，其他路径可由回调写入失败原因 |

入口参数现为 const char *，const 限定本身不改变参数宽度和名称修饰。

调用约定自 2026-11-28 起统一为 __cdecl，入口和两个回调都不再使用 __stdcall。这是 x86 上的 ABI 变更：按旧 stdcall 声明编译的宿主必须重新编译，否则参数栈的清理方不一致，调用返回后栈指针会偏移。x64 只有一套调用约定，此项无影响。

当前入口没有全面检查空指针。pData、cErrTxt 和两个回调必须满足约定。当前 HSM 失败分支允许 pDataRecv 为空，标准调用方仍应按 1024 字节提供。

必须保持入口的参数数量、顺序、位宽和 C 链接。指针宽度随 x86/x64 改变，不能用 uint32_t 存放模块或套接字句柄。读写器句柄在入口和回调中统一为 uint64_t，x86/x64 均为 8 字节；宿主必须使用同宽类型并重新编译，不能直接传 SCARDCONTEXT。

### 3.1 回调

~~~cpp
typedef int32_t (*WRITECARD_PTR)(
    const char *cWorkData, uint64_t mReader,
    uint32_t iInLen, const char *cInData,
    uint32_t *iOutLen, char *cOutData,
    char *cErrTxt);

typedef int32_t (*WRITELOG_PTR)(
    uint64_t mReader, uint32_t iOutLevel,
    const char *cModuleName, uint32_t iWriteCode,
    const char *cInfo, char *cErrTxt);
~~~

CardCommand 发送的是 APDU 十六进制文本，iInLen 来自 strlen，单位为字符。响应也按十六进制文本处理，iOutLen 表示响应字符数，末尾四个字符对应 SW1/SW2。RESET 是特殊命令文本。回调返回 0 表示执行成功。

CardCommand 的回调响应缓冲区为 1024 字节，回调接口没有容量参数，回调实现必须遵守容量及字符串结尾约定。

日志回调的 `cModuleName` 取自 `__FUNCTION__`（MSVC 下成员函数显示为限定函数名）。`cInfo` 是只读日志正文，`cErrTxt` 供回调写入日志记录失败的原因。`CREADER` 和 `CHSMInterface` 分别保存调用方提供的日志回调、通道号和错误缓冲区指针。

### 3.2 导出表与包装入口

导出统一由 HBW0001.h 的 MAKECARD_EXPORT 控制，展开为 __declspec(dllexport)，不使用 .def，也不再按架构分支。

入口与回调去掉 __stdcall 后，x86 的符号修饰只剩一个前导下划线，下划线不进导出表，因此 x86 和 x64 都能直接导出裸名，不再需要 /EXPORT 别名。原有那条别名链接指令已删除。

当前源码另有包装入口 MakeCard_Run_Local，它接收四个参数，内部用空工作参数、通道 0、空保留参数和空接收缓冲区调用原入口。它不改变配置来源，是否连接 HSM 仍由 config.ini 的 ConnectType 决定，不能仅凭名称假定它一定走本地路径。它不替代原入口 ABI。

导出现为两项：MakeCard_Run 和 MakeCard_Run_Local。MSVC x86、默认 x64 和定义 UNICODE 宏的 x64 DLL 导出表均已核对，两项均为无修饰裸名。

历史基线要求 DLL 仅导出 MakeCard_Run。若需要严格遵守该基线，应单独确认如何处理包装入口。

## 4. 完整调用链

~~~text
MakeCard_Run
  → 在堆上创建本次调用专用的 CREADER，分配失败返回 1
  → 设置读写卡回调、日志回调和通道
  → 读取 config.ini 的 ConnectType、ChipType，并加载 [keys] 密钥
  → 非本地模式按需创建并连接 HSM，分配失败返回 1，连接失败返回 3
  → CREADER::MakeCard_PersonalIC
      → 提取 CARDDATA
      → dwGetCardData_JN 切分七组应用
      → bGetTag_ZY1～bGetTag_ZY7 解析标签和密钥字段
      → bGetDGI 组装写卡数据
      → 按 ChipType 安装应用
      → 电子现金个人化
      → 非接触个人化
      → 借贷记个人化
      → ConnectType 为 2 时执行 dwPutKey
  → 自动析构 CREADER，断开已连接的 HSM 并释放堆内存
  → 返回个人化结果
~~~

### 4.1 CREADER 初始化

固定标量和字符串默认值保存在 READER.h 的成员声明中，例如 DGI0402_ 为 "7000"、DGI8205_ 为 "8205"。默认值在进入构造函数体前生效。

每次调用 MakeCard_Run 都在堆上构造独立的 CREADER，由入口的局部 std::unique_ptr 管理。回调、配置、卡片数据和 HSM 连接状态均归本次调用所有。并发制卡仍需验证宿主回调、读卡设备和同目录文件日志的并发行为。

入口构造 `CREADER` 时传入回调、通道号和宿主错误缓冲区。入口调用 `GetConfigPath` 获取 DLL 同目录的 `config.ini` 路径，再将该路径传给 `CREADER::LoadConfig(const char *)` 加载密钥、连接类型和芯片类型。非本地模式按需在堆上创建 `CHSMInterface`，由 `CREADER` 的 `std::unique_ptr` 管理。`GetCurrentModule` 通过模块内的静态对象地址调用 `GetModuleHandleExA`。

获取 DLL 路径或拼接配置路径失败时，入口将函数名、源码行号和原因写入 `cErrTxt`，返回 `2`。

### 4.2 配置和 HSM

config.ini 位于 DLL 同目录，配置节为 server，密钥节为 keys。交付时约定 DLL 和配置文件所在路径使用 ASCII 字符。`CONFIG_FILE_NAME` 支持文件名前带反斜杠、斜杠或不带分隔符；不带时自动补反斜杠。

项目固定使用多字节字符集，config.ini 的节名、键名和值都只含 ASCII，因此 CDefineFile.h 的常量和路径缓冲固定使用 `const char *` / `char[]`，相关 Win32 API 固定调用 A 版本：`GetModuleFileNameA`、`GetFileAttributesA`、`GetPrivateProfileIntA`、`GetPrivateProfileStringA`。这样即使编译时定义了 `UNICODE` 宏，本模块的行为也不变，不需要宽窄转换或条件编译。KeyVault 的独立 ANSI 文件同样使用 A 版本。DLL 导出入口和两个回调固定使用 `char`，宿主 ABI 保持不变。

| 配置 | 默认值 | 含义 |
| --- | --- | --- |
| ConnectType | 0 | 0 采用本地处理，非 0 连接 HSM，2 还会执行 PUT KEY |
| ChipType | 3 | 芯片分支编号 |
| ip | 127.0.0.1 | HSM 地址 |
| port | 0 | HSM TCP 端口 |

`CHSMInterface` 是独立类，可独立构造和配置。制卡入口将回调、通道号及错误缓冲区传给它，非本地模式下调用 `LoadConfig(const char *)` 读取入口定位的同一份 `config.ini` 中的 `ip` 和 `port`，再调用 `dwHsmConnect` 连接。HSM 使用 Winsock，实际连接保存在 `Socket_` 中，`SockStatus_` 保存连接结果。连接失败时入口返回 3，填写地址和端口信息。

#### keys 节与缺失策略

`config.ini` 的 `keys` 节承载全部内置密钥，程序中不再硬编码任何密钥值（原字面量以注释形式保留在 READER.h）。

| 键 | 用途 | 消费点 |
| --- | --- | --- |
| MKEnc / MKMac / MKDek | 三把主密钥的初始值，仅作派生前的兜底 | CREADER::LoadConfig |
| KMC | 认证时派生卡内子密钥的主密钥 | dwAuthention |
| TranKey | 3DES 传输密钥 | EF02/EF04/EF06/EF08 解密分支 |
| TranGMKey | SM4 传输密钥 | 本地模式的国密解密分支 |

规则：

- 值只能是十六进制字符串，字符集 0-9、A-F、a-f，长度必须为 32 位（16 字节）或 48 位（24 字节）。
- 当前链路按 16 字节（双密钥 3DES）使用；48 位是给三密钥预留的，末 8 字节不能直接当作 K3。
- 读取时机：MakeCard_Run 绑定回调之后调用 CREADER::LoadConfig，每张卡重新读取一次。
- 六个密钥在 `LoadConfig` 中校验并转换成字节。ENC、MAC、DEK 的结果写入卡片密钥成员，KMC 和两把传输密钥的结果供后续认证及字段解密使用。
- 加载成功时，`LoadConfig` 调用一次日志回调。文件或密钥无效时，`LoadConfig` 将函数名、源码行号和具体原因写入宿主的 `cErrTxt`，入口返回 `2`。
- 配置模板见仓库根目录的 config.ini.example，键名以 CDefineFile.h 的常量为准。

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

dwAuthention 通过 INITIALIZE UPDATE 处理协议、挑战数据和卡片密文，生成会话密钥、校验并完成认证。当前主机挑战值固定为 2021222324252627，卡片响应中偏移 11 为协议字节（写入 AlgSCP_），偏移 12～19 为卡片挑战，偏移 20～27 为卡片密文。dwAPDU 根据 IsAuth_、Safe_、AlgSCP_、InitVec_ 等状态组织 MAC、加密和填充，再进入 CardCommand。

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

入口返回时自动析构 CREADER，析构函数负责断开已连接的 HSM。配置错误在连接 HSM 前返回。

返回失败不代表回滚。已经执行的删除、安装、写数据或密钥更新可能改变卡片，重试应结合实际生命周期决定。

## 5. 返回码和日志

| 场景 | 返回值 |
| --- | --- |
| 成功 | 0 |
| CREADER 或 CHSMInterface 堆内存分配失败 | 1 |
| 配置加载失败 | 2 |
| HSM 连接失败 | 3 |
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

- C++14（CMakeLists.txt 的 CXX_STANDARD 14），Windows x86/x64，仅用 MSVC 构建。导出为纯 C 接口（extern "C" + __cdecl），其他编译器按 C 接口调用即可。
- 头文件 #pragma once，不使用 include guard、stdafx、预编译头或 MFC。
- AT&T 花括号风格，左花括号同行。
- 使用 uint8_t、uint16_t、uint32_t、int32_t 等定宽整数，不加 std::。
- 文本用 char，空返回用 void，布尔用 bool，去掉 VOID、CHAR、IN、OUT、INOUT 等冗余别名和空标记。
- 保留 Windows API 必需的句柄与 SOCKET。导入导出和回调统一用 __cdecl，不写 __stdcall。
- memcpy、memcmp 等可直接用原名，std::string、std::vector 按实际需要保留限定符。两数取小、取大统一用 CardCrypto.h 中的 qmin/qmax，不引入 std::min/std::max；同时保持 NOMINMAX 与 WIN32_LEAN_AND_MEAN 编译定义。
- 接口声明和 Doxygen 注释放 HBW0001.h，实现放 HBW0001.cpp。
- 新增或修改函数与回调接口注释时，统一参考 `src/HexUtil.h` 的 Doxygen 格式。用 `@brief` 说明用途，逐项用 `@param[in]`、`@param[out]` 或 `@param[in,out]` 标明参数方向，并写清长度单位、缓冲区容量、字符串结尾等约定。用 `@return` 说明返回值，`@date` 填实际修改日期，`@author` 填 `pigzhu`。
- 固定默认值放成员声明，例如 char DGI0402_[1024] = "7000";，不能把非空字符串默认值改成空。
- 固定标识串（索引号等）用 const char * 直接指向字面量，不拷贝进成员缓冲区；初值写 ""，不能写 nullptr。日志模块名不设成员，调用处直接传 __FUNCTION__。因此 CardCommand、SendDataToHost 这类子函数记录的是自身名称，不再沿用上层操作名。
- 类成员统一使用后缀下划线，与局部变量、函数参数区分（如 Tag5F20_、TranKey_、Socket_）；不再使用 sz、i、b、c、pb、m_ 这类类型前缀。局部变量和参数不带下划线。当前源码中加密机成员名为 Hsm_（大写 H），日志文本局部变量统一为 cInfo，失败原因缓冲由入口传入并保存为 ErrTxt_ 指针。
- 空成员数组使用 {}，标量默认值直接写在成员声明，构造函数保留运行时转换及路径处理。
- 日志文本 `cInfo` 在各函数内声明为局部变量。制卡入口为 `CREADER` 和 `CHSMInterface` 绑定本次调用的宿主失败原因缓冲区。
- 成员已在声明处用 {} 或初值完成默认初始化，构造函数不得再重复 memset 或重复赋零；构造里只保留非零初值、运行时转换和路径处理。
- 局部数组按首次使用判断。先完整写入的输出数组可不清零，只需空字符串时独立声明后设置 buffer[0] = '\0';。
- {'\0'} 与 {} 都会清零整个数组。运行中重置、部分写入后读取及算法零填充必须保留。
- 字符串、格式化、时间和文件操作使用对应 _s 接口并提供真实容量，不能用 sizeof(pointer) 充当缓冲区大小。
- MakeCard_Run 的 cErrTxt、pDataRecv 各至少 1024 字节，保持八参数顺序与宽度。
- 十六进制转换直接调用 HexUtil.h 的 HexUtil_HexToBytes 与 HexUtil_BytesToHex，CardCrypto 不再提供包装函数。两者参数都是输出在前、输入在后，长度语义不同：HexUtil_HexToBytes 的第三个参数是输入十六进制字符数（输出字节数为其一半），HexUtil_BytesToHex 的第三个参数是输入字节数（输出字符数为其两倍）。源缓冲区本身是 uint8_t 时才需要显式转换，char 缓冲区不要加多余的类型转换。
- SM4、DES/3DES、BASE 直接编译复用 cryptokit 源码，不复制算法实现。
- CMake 保持单个 HBW0001 DLL 业务目标，不额外拆算法库或默认测试目标。
- cryptokit 保持 ../cryptokit 相对路径引用，由 CMake 以 CRYPTOKIT_SDK_DIR 变量直接编译 sm4.cpp、des.cpp、base.cpp，不引入包管理器、FetchContent 或网络下载。本工程需要与 cryptokit 目录同级摆放。
- MSVC 使用默认的 /MD，目标机需具备对应 VC 运行库；若要求单文件交付，应改为 /MT 并重新验证。
- 每次 MakeCard_Run 调用在堆上创建独立的 CREADER，由局部 std::unique_ptr 管理。需要跨阶段传递的值保存在该实例中。
- 公开名称由源码的 __declspec(dllexport) 控制，不使用 .def，不按架构分支。x86 与 x64 均导出裸名，发布前按第 3.2 节核对导出表。
- 改动采用最小完整范围，保持默认值、错误处理和必要验证。缺失源码、接口歧义或权限问题应明确说明。

## 8. 修改持久化与验证范围

会话中曾出现头文件已有默认值、构造函数又出现旧赋值，以及不同时间读盘内容不一致。具体写回来源未查明，不能直接归因于 IDE。修改后应重新读取绝对路径对应文件、确认内容，再构建实际工程。

务必区分原 VS 工程的 READER.cpp/READER.h 与 HBW 的 src/READER.cpp/src/READER.h。同名文件不能混用。

已有一次默认值核对覆盖原构造函数的 99 个字符串、14 个标量、179 个清零数组，以及三组运行时派生密钥和配置路径。该结果属于当时快照，后续改动应重新核对。

当前仍依赖 Windows 模块 API、配置 API、Winsock 和 _s 接口，只能在 Windows 上构建和运行。

堆分配改动前，默认多字节和 `-DUNICODE -D_UNICODE` 两套 MSVC x64 构建均通过。尺寸探针实测 `sizeof(CREADER)` 为 147,688，`sizeof(CHSMInterface)` 为 4,288。MinGW 未构建。x86 的调用约定和 `uint64_t` 句柄参数均属于 ABI 变更，需与宿主程序一并重新编译后联调。实体卡和 HSM 联调仍待验证。

CREADER 改为逐次堆分配后，MSVC x86 和默认 x64 Release 均已重新构建，并复核了两种 DLL 的导出表。x64 本地模式用模拟回调连续执行两次嵌套调用，确认内外层分别保留各自的通道号和失败原因缓冲区。

以上构建和测试为对应改动时的历史记录。后续构造函数、按需创建 HSM 和配置路径拼接改动未重新构建或进行硬件联调，交付前应验证实际产物。

## 9. 文档变更记录

| 日期 | 内容 |
| --- | --- |
| 2026-11-29 | 将个人化流程改为 CREADER 成员函数，通过构造函数传入回调和通道；按需创建 HSM；集中获取配置路径并复用 LoadConfig；密钥加载时转换为字节；配置文件名兼容带或不带路径分隔符的写法。 |
| 2026-11-26 | 建立文档，按当时源码记录主流程、接口、返码和代码规范。 |
| 2026-11-28 | 同步 CREADER 单例化改造、入口与回调的 const 参数、包装入口更名为 MakeCard_Run_Local、x64 导出表实测结果，细化 dwGetCardData_JN 的已知越界风险；移除入口与两个回调的 __stdcall，导出统一为 __declspec(dllexport)；CMake 收敛为仅 MSVC 构建；std::min 改为 qmin/qmax 模板；十六进制转换去掉 hex_bytes_u/bytes_hex_u 包装，统一直调 HexUtil_HexToBytes / HexUtil_BytesToHex 并换算长度，加解密接口的只读参数补 const。 |
| 2026-11-29 | 回调 typedef 的 mReader、iInLen、iOutLen、iOutLevel、iWriteCode 统一为 uint32_t；cModuleName 由缓冲区改为 const char * 指针（表示当前操作名，子函数沿用上层名字）；cErrTxt、cErrInfo 由成员下放为各函数局部；CHSMInterface 的只读标识串改为指针、去掉未使用的 szLogFile、m_ip 缩至 64 字节；CREADER 149,624 字节、CHSMInterface 4,280 字节。 |
| 2026-11-29 | 配置文件名由 hsm.ini 改为 config.ini；六把密钥（MKenc/MKmac/MKdek/KMC/TranKey/TranGMKey）移入 keys 节，程序内不再硬编码，原字面量注释保留；新增 CREADER::LoadConfig，配置文件或密钥缺失、格式非法时写日志并 ExitProcess 终止；卡片子密钥缓冲改为 24 字节。 |
| 2026-11-29 | 成员命名统一为后缀下划线并去掉类型前缀：CREADER 287 个、CHSMInterface 19 个成员全部改名（如 szTranKey → TranKey_、m_hsm → hsm_、Tag5F20 → Tag5F20_），入口与回调 typedef 的参数名保持不变。 |
| 2026-11-29 | 删除 CExterFuntion.h，回调声明并入 CDefineFile.h；config.ini 的文件名、节名与键名改为 CDefineFile.h 中的 constexpr 常量，两个类的重复成员与函数内局部常量一并移除。 |
| 2026-11-29 | 日志模块名不再手写，也不再保存为成员，调用处直接传 `__FUNCTION__`（MSVC 输出“类名::函数名”，末尾冒号取消）；子函数日志随之显示自身名称。 |
| 2026-11-29 | 修正日志回调尾部两参的语义与命名：cErrInfo 为日志文本、cErrTxt 为失败原因缓冲，typedef 第 5 参改名 cErrInfo；内部函数两个局部缓冲互换名称，入口新增独立的日志文本缓冲并向宿主 cErrTxt 复制一份。 |
| 2026-11-29 | config.ini 改为固定 ANSI：常量用 `const char *`，路径缓冲用 `char[]`，相关 API 统一显式调用 `GetModuleFileNameA`、`GetFileAttributesA`、`GetPrivateProfileIntA`、`GetPrivateProfileStringA`。项目只跑多字节且配置只含 ASCII，因此不再需要 `TCHAR`/`TEXT`、宽窄转换或条件编译；即使定义 `UNICODE` 宏，本模块行为也不变。补充 `CONFIG_SECTION_KEYS`，修正密钥读取节名；多字节和定义 `UNICODE` 宏两套 MSVC x64 构建均通过，导出表不变。 |
| 2026-11-29 | 读写器句柄由 `uint32_t` 改为 `uint64_t`：入口 `nChannelID`、`CREADER`/`CHSMInterface` 的 `ChannelHandle_`、两个回调的 `mReader` 统一为 `uint64_t`，对外接口不使用 `SCARDCONTEXT`。x86/x64 句柄参数均为 8 字节，属于 ABI 变更，宿主必须使用同宽类型并重新编译；`sizeof(CREADER)` 为 147,672。 |
| 2026-11-29 | 删除将 cErrInfo 复制到 cErrTxt 的冗余代码：MakeCard_Run 进入时仅把 cErrTxt 置空，日志文本只走 cErrInfo；cErrTxt 仅由 fnWriteCard_ / fnWriteLog_ 在调用失败时写入。 |
| 2026-11-29 | cErrTxt 收敛为入口唯一缓冲：CREADER 和 CHSMInterface 新增 `ErrTxt_` 指针，MakeCard_Run 绑定宿主传入的 cErrTxt；删除 READER、HSMInterface、DGI 系列中所有局部 cErrTxt 声明，内部函数只保留局部 cErrInfo。fnWriteCard_ 的失败原因参数同步改为 `ErrTxt_`；`sizeof(CREADER)` 为 147,688，`sizeof(CHSMInterface)` 为 4,288。 |
| 2026-11-29 | 日志回调第 5 参由 `cErrInfo` 改名为 `cInfo`：该参数记录每个函数调用过程的日志信息，不限于错误，`Err` 前缀语义有误。WRITELOG_PTR 形参名与 CREADER、CHSMInterface、HBW0001、DGI 系列中所有对应的日志文本局部变量统一改为 `cInfo`；`cErrTxt` 仍表示失败原因缓冲，语义与命名不变。 |
| 2026-11-29 | 按当前源码逐项核对并同步文档：更新日期改为 2026-11-29；C++ 标准由 C++11 更正为 C++14；成员名统一为后缀下划线形式（WorkData_、DGI0402_/DGI8205_、SockId_、IsAuth_/Safe_/AlgSCP_/InitVec_、Hsm_）；keys 键名按 CDefineFile.h 常量更正为 MKEnc/MKMac/MKDek；补回仓库根目录的 config.ini.example 模板；构造函数取路径失败分支补上 `if (fnWriteLog_)` 判空并删除该分支未使用的局部缓冲；实测 `sizeof(CREADER)`=147,688、`sizeof(CHSMInterface)`=4,288，两套 MSVC x64 构建与导出表复核通过。历史变更记录保留当时命名，仅描述当前状态的部分作同步。 |
