cmake_minimum_required(VERSION 3.16)
project(hbw LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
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
        ../cryptokit/symmetry/sm4.cpp
        ../cryptokit/symmetry/des.cpp
        ../cryptokit/base/base.cpp
)


#设置头文件搜索目录
target_include_directories(HBW0001 PRIVATE ../cryptokit)
target_compile_definitions(HBW0001 PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(HBW0001 PRIVATE ws2_32)
if (MSVC)
    target_compile_options(HBW0001 PRIVATE /utf-8 /wd4477)
elseif (MINGW)
    target_compile_options(HBW0001 PRIVATE)
    target_link_options(HBW0001 PRIVATE -Wl,--kill-at)
endif ()
set_target_properties(HBW0001 PROPERTIES PREFIX "")


