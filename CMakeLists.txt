cmake_minimum_required(VERSION 3.21)

project(IntelQuickSyncDecoder LANGUAGES CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "IntelQuickSyncDecoder is a Windows DLL and must be built on Windows.")
endif()

if(NOT MSVC)
    message(FATAL_ERROR "IntelQuickSyncDecoder requires MSVC or clang-cl.")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(QS_ARCH "x64")
    set(QS_MSDK_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/MSDK/lib/x64")
else()
    set(QS_ARCH "x86")
    set(QS_MSDK_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/MSDK/lib/win32")
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(QS_COMPILER "clang-cl")
else()
    set(QS_COMPILER "MSVC")
endif()

message(STATUS "Building IntelQuickSyncDecoder with ${QS_COMPILER} for ${QS_ARCH}")

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Match the Visual Studio project: /MDd in Debug, /MT otherwise.
set(CMAKE_MSVC_RUNTIME_LIBRARY "$<IF:$<CONFIG:Debug>,MultiThreadedDebugDLL,MultiThreaded>")
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,Release,RelWithDebInfo,MinSizeRel>:ProgramDatabase>")

add_library(IntelQuickSyncDecoder SHARED
    base_alllocator.cpp
    d3d11_allocator.cpp
    d3d11_device.cpp
    d3d_allocator.cpp
    d3d_device.cpp
    frame_constructors.cpp
    H264Nalu.cpp
    QuickSync.cpp
    QuickSyncDecoder.cpp
    QuickSyncExports.cpp
    QuickSyncUtils.cpp
    QuickSyncVPP.cpp
    stdafx.cpp
    sysmem_allocator.cpp
    TimeManager.cpp
    IntelQuickSyncDecoder.rc
    IntelQuickSyncDecoder.def
    base_allocator.h
    CodecInfo.h
    d3d11_allocator.h
    d3d11_device.h
    d3d_allocator.h
    d3d_device.h
    frame_constructors.h
    H264Nalu.h
    hw_device.h
    IQuickSyncDecoder.h
    QuickSync.h
    QuickSyncDecoder.h
    QuickSyncUtils.h
    QuickSyncVPP.h
    QuickSync_defs.h
    resource.h
    stdafx.h
    sysmem_allocator.h
    TimeManager.h
)

target_include_directories(IntelQuickSyncDecoder
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/MSDK/include"
)

target_compile_definitions(IntelQuickSyncDecoder
    PRIVATE
        WIN32
        _WINDOWS
        _USRDLL
        QUICKSYNC_EXPORTS
        UNICODE
        _UNICODE
        $<$<CONFIG:Debug>:DEBUG>
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
        $<$<NOT:$<CONFIG:Debug>>:_CRT_SECURE_NO_WARNINGS>
)

target_compile_options(IntelQuickSyncDecoder
    PRIVATE
        /W4
        $<$<NOT:$<CONFIG:Debug>>:/Oi>
        $<$<NOT:$<CONFIG:Debug>>:/Ot>
        $<$<NOT:$<CONFIG:Debug>>:/Oy>
        $<$<NOT:$<CONFIG:Debug>>:/GS->
        $<$<NOT:$<CONFIG:Debug>>:/Gy>
        $<$<NOT:$<CONFIG:Debug>>:/Zi>
)

if(QS_ARCH STREQUAL "x86")
    target_compile_options(IntelQuickSyncDecoder PRIVATE $<$<NOT:$<CONFIG:Debug>>:/arch:SSE>)
endif()

target_precompile_headers(IntelQuickSyncDecoder PRIVATE stdafx.h)

target_link_libraries(IntelQuickSyncDecoder
    PRIVATE
        winmm
        uuid
        D3D9
        Dxva2
        strmiids
        d3d11
        dxgi
        $<$<CONFIG:Debug>:${QS_MSDK_LIB_DIR}/libmfx_d.lib>
        $<$<NOT:$<CONFIG:Debug>>:${QS_MSDK_LIB_DIR}/libmfx.lib>
)

target_link_options(IntelQuickSyncDecoder
    PRIVATE
        /SUBSYSTEM:WINDOWS
        /DEBUG
        /IGNORE:4099
        $<$<CONFIG:Debug>:/NODEFAULTLIB:LIBCMT>
        $<$<NOT:$<CONFIG:Debug>>:/NODEFAULTLIB:LIBCMTD>
        $<$<NOT:$<CONFIG:Debug>>:/OPT:REF>
        $<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>
)

set_target_properties(IntelQuickSyncDecoder PROPERTIES
    OUTPUT_NAME "IntelQuickSyncDecoder"
    PDB_NAME "IntelQuickSyncDecoder"
)

source_group("Source Files" FILES
    frame_constructors.cpp
    H264Nalu.cpp
    QuickSync.cpp
    QuickSyncDecoder.cpp
    QuickSyncExports.cpp
    QuickSyncVPP.cpp
    stdafx.cpp
    TimeManager.cpp
)
source_group("Source Files\\Allocators" FILES
    base_alllocator.cpp
    d3d11_allocator.cpp
    d3d11_device.cpp
    d3d_allocator.cpp
    d3d_device.cpp
    sysmem_allocator.cpp
)
source_group("Source Files\\Utility" FILES
    QuickSyncUtils.cpp
)
source_group("Header Files" FILES
    CodecInfo.h
    frame_constructors.h
    H264Nalu.h
    IQuickSyncDecoder.h
    QuickSync.h
    QuickSyncDecoder.h
    QuickSyncVPP.h
    QuickSync_defs.h
    TimeManager.h
    resource.h
    stdafx.h
)
source_group("Header Files\\Allocators" FILES
    base_allocator.h
    d3d11_allocator.h
    d3d11_device.h
    d3d_allocator.h
    d3d_device.h
    hw_device.h
    sysmem_allocator.h
)
source_group("Header Files\\Utility" FILES
    QuickSyncUtils.h
)
source_group("Resource Files" FILES
    IntelQuickSyncDecoder.rc
    IntelQuickSyncDecoder.def
)
