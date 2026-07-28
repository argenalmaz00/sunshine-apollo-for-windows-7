# windows specific compile definitions

add_compile_definitions(SUNSHINE_PLATFORM="windows")

enable_language(RC)
set(CMAKE_RC_COMPILER windres)
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")

if(APOLLO_WINDOWS7_PORT)
    add_compile_definitions(APOLLO_WINDOWS7_PORT=1 WINVER=0x0601 _WIN32_WINNT=0x0601 NTDDI_VERSION=0x06010000)
else()
    add_compile_definitions(WINVER=0x0A00 _WIN32_WINNT=0x0A00)
endif()

# gcc complains about misleading indentation in some mingw includes
list(APPEND SUNSHINE_COMPILE_OPTIONS -Wno-misleading-indentation)

# see gcc bug 98723
add_definitions(-DUSE_BOOST_REGEX)

# curl
add_definitions(-DCURL_STATICLIB)
include_directories(SYSTEM ${CURL_STATIC_INCLUDE_DIRS})
link_directories(${CURL_STATIC_LIBRARY_DIRS})

# miniupnpc
add_definitions(-DMINIUPNP_STATICLIB)

# extra tools/binaries for audio/display devices
add_subdirectory(tools)  # todo - this is temporary, only tools for Windows are needed, for now

# nvidia
include_directories(SYSTEM "${CMAKE_SOURCE_DIR}/third-party/nvapi-open-source-sdk")
file(GLOB NVPREFS_FILES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/third-party/nvapi-open-source-sdk/*.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/nvprefs/*.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/nvprefs/*.h")

# vigem
include_directories(SYSTEM "${CMAKE_SOURCE_DIR}/third-party/ViGEmClient/include")

# apollo icon
if(NOT DEFINED PROJECT_ICON_PATH)
    set(PROJECT_ICON_PATH "${CMAKE_SOURCE_DIR}/apollo.ico")
endif()

# Create a separate object library for the RC file with minimal includes
add_library(sunshine_rc_object OBJECT "${CMAKE_SOURCE_DIR}/src/platform/windows/windows.rc")

# Set minimal properties for RC compilation - only what's needed for the resource file
# Otherwise compilation can fail due to "line too long" errors
set_target_properties(sunshine_rc_object PROPERTIES
    COMPILE_DEFINITIONS "PROJECT_ICON_PATH=${PROJECT_ICON_PATH};PROJECT_NAME=${PROJECT_NAME};PROJECT_VENDOR=${SUNSHINE_PUBLISHER_NAME};PROJECT_VERSION=${PROJECT_VERSION};PROJECT_VERSION_MAJOR=${PROJECT_VERSION_MAJOR};PROJECT_VERSION_MINOR=${PROJECT_VERSION_MINOR};PROJECT_VERSION_PATCH=${PROJECT_VERSION_PATCH}"  # cmake-lint: disable=C0301
    INCLUDE_DIRECTORIES ""
)

set(PLATFORM_TARGET_FILES
        "${CMAKE_SOURCE_DIR}/src/platform/windows/publish.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/misc.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/misc.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/display.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/display_base.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/display_vram.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/display_ram.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/audio.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/utils.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/utils.cpp"
        "${CMAKE_SOURCE_DIR}/third-party/ViGEmClient/src/ViGEmClient.cpp"
        "${CMAKE_SOURCE_DIR}/third-party/ViGEmClient/include/ViGEm/Client.h"
        "${CMAKE_SOURCE_DIR}/third-party/ViGEmClient/include/ViGEm/Common.h"
        "${CMAKE_SOURCE_DIR}/third-party/ViGEmClient/include/ViGEm/Util.h"
        "${CMAKE_SOURCE_DIR}/third-party/ViGEmClient/include/ViGEm/km/BusShared.h"
        ${NVPREFS_FILES})

list(APPEND PLATFORM_TARGET_FILES
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_backend.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_backend.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_mouse.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_mouse.cpp"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_hid_protocol.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_hid.h"
        "${CMAKE_SOURCE_DIR}/src/platform/windows/input_touch_hid.cpp")

if(APOLLO_WINDOWS7_PORT)
    list(APPEND PLATFORM_TARGET_FILES
            "${CMAKE_SOURCE_DIR}/src/platform/windows/win7_compat.h"
            "${CMAKE_SOURCE_DIR}/src/platform/windows/win7_compat.cpp"
            "${CMAKE_SOURCE_DIR}/src/platform/windows/display_gdi.cpp"
            "${CMAKE_SOURCE_DIR}/src/platform/windows/virtual_display.h"
            "${CMAKE_SOURCE_DIR}/src/platform/windows/virtual_display_win7_stub.cpp")
else()
    list(APPEND PLATFORM_TARGET_FILES
            "${CMAKE_SOURCE_DIR}/src/platform/windows/display_wgc.cpp"
            "${CMAKE_SOURCE_DIR}/src/platform/windows/virtual_display.h"
            "${CMAKE_SOURCE_DIR}/src/platform/windows/virtual_display.cpp"
            "${CMAKE_SOURCE_DIR}/third-party/sudovda/sudovda-ioctl.h"
            "${CMAKE_SOURCE_DIR}/third-party/sudovda/sudovda.h")
endif()

# Wine invokes the native Windows Ninja through cmd.exe. CMake otherwise emits
# POSIX single quotes around absolute Z:/ paths; cmd.exe treats those quotes as
# literal filename characters and GCC silently creates empty COFF objects.
if(APOLLO_WINDOWS7_PORT)
    set(_apollo_win7_relative_sources)
    foreach(_apollo_source IN LISTS PLATFORM_TARGET_FILES)
        if(IS_ABSOLUTE "${_apollo_source}")
            file(RELATIVE_PATH _apollo_source "${CMAKE_SOURCE_DIR}" "${_apollo_source}")
        endif()
        list(APPEND _apollo_win7_relative_sources "${_apollo_source}")
    endforeach()
    set(PLATFORM_TARGET_FILES "${_apollo_win7_relative_sources}")
    unset(_apollo_win7_relative_sources)
    unset(_apollo_source)
endif()

set(OPENSSL_LIBRARIES
        libssl.a
        libcrypto.a)

list(PREPEND PLATFORM_LIBRARIES
        ${CURL_STATIC_LIBRARIES}
        avrt
        d3d11
        D3DCompiler
        dwmapi
        dxgi
        iphlpapi
        ksuser
        libssp.a
        libstdc++.a
        libwinpthread.a
        minhook::minhook
        ntdll
        setupapi
        shlwapi
        userenv
        ws2_32
        wsock32
)

if(NOT APOLLO_WINDOWS7_PORT)
    list(APPEND PLATFORM_LIBRARIES synchronization.lib)
endif()

if(SUNSHINE_ENABLE_TRAY)
    # Force the compile definition as well as the source file. Some cached Win7
    # configurations retained SUNSHINE_TRAY=0 even when the option was enabled.
    set(SUNSHINE_TRAY 1)
    list(APPEND PLATFORM_TARGET_FILES
            "${CMAKE_SOURCE_DIR}/third-party/tray/src/tray_windows.c")
else()
    # Keep system_tray.cpp and the platform source list in agreement.
    set(SUNSHINE_TRAY 0)
endif()
