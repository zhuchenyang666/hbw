cmake_minimum_required(VERSION 3.16)
project(hbw LANGUAGES CXX)

# cryptokit 与本工程同级摆放，直接编译其源码，不引入包管理器或网络下载。
set(CRYPTOKIT_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../cryptokit")

add_library(HBW0001 SHARED
        src/HBW0001.cpp
        src/READER.cpp
        src/HSMInterface.cpp
        src/CCommFuntion.cpp
        src/CardCrypto.cpp
        src/DGI_DMT-JAVA.CPP
        src/DGI_FM-JAVA.CPP
        src/DGI_HD175-JAVA.CPP
        src/DGI_THD88-JAVA.CPP
        src/HexUtil.cpp
        ${CRYPTOKIT_SDK_DIR}/symmetry/sm4.cpp
        ${CRYPTOKIT_SDK_DIR}/symmetry/des.cpp
        ${CRYPTOKIT_SDK_DIR}/base/base.cpp
)

set_target_properties(HBW0001 PROPERTIES
        CXX_STANDARD 14
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
)

# 头文件搜索目录
target_include_directories(HBW0001 PRIVATE "${CRYPTOKIT_SDK_DIR}")

target_compile_definitions(HBW0001 PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX) # 不拉 winsock.h/ole/rpc 等子头 不使用min max宏

target_link_libraries(HBW0001 PRIVATE ws2_32)

# MSVC 没有 /std:c++11 开关，CXX_STANDARD 11 在 MSVC 上不产生任何参数。
# 用 /permissive- 关闭 MS 扩展、逼近标准行为，这是 MSVC 下最接近"严格 C++11"的手段。
target_compile_options(HBW0001 PRIVATE /utf-8 /wd4477 /permissive-)
