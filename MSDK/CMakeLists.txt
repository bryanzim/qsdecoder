# Intel Media SDK 23.2.2 Windows dispatcher (static libmfx).

set(QS_MSDK_DISPATCH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/mfx_dispatch/windows")

add_library(libmfx STATIC
    "${QS_MSDK_DISPATCH_DIR}/src/main.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_critical_section.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_dispatcher.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_dispatcher_log.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_driver_store_loader.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_dxva2_device.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_function_table.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_library_iterator.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_load_dll.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_load_plugin.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_plugin_hive.cpp"
    "${QS_MSDK_DISPATCH_DIR}/src/mfx_win_reg_key.cpp"
)

target_include_directories(libmfx
    BEFORE
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/directx/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${QS_MSDK_DISPATCH_DIR}/include"
)

target_compile_definitions(libmfx
    PRIVATE
        WIN32
        _LIB
        UNICODE
        _UNICODE
        MFX_D3D11_ENABLED
        MFX_DEPRECATED_OFF
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
)

target_compile_options(libmfx
    PRIVATE
        /W3
        /EHa
)

set_target_properties(libmfx PROPERTIES
    OUTPUT_NAME "libmfx"
    DEBUG_POSTFIX "_d"
    PREFIX ""
)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(QS_MSDK_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/x64")
else()
    set(QS_MSDK_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/win32")
endif()

add_custom_command(TARGET libmfx POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${QS_MSDK_LIB_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:libmfx>"
        "${QS_MSDK_LIB_DIR}/$<IF:$<CONFIG:Debug>,libmfx_d.lib,libmfx.lib>"
    COMMENT "Updating vendored MSDK dispatcher library"
)
