cmake_minimum_required(VERSION 3.20)
project(GeneralsZeroHour LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Platform and backend options ---
option(USE_SDL "Use SDL3 for windowing and input" ON)

# Public / ship build. Mirrors the ReleasePublic MSBuild config: strips
# diagnostic bloat that spams logs or burns CPU (Inspector log window,
# SQLite telemetry writer, DEBUG_LOG). Controlled by a CMake option so
# single-config generators (Ninja, Make) can opt in via -DPUBLIC_BUILD=ON;
# the VS generator users should just pick the ReleasePublic configuration.
option(PUBLIC_BUILD "Strip diagnostic/telemetry bloat (matches ReleasePublic)" OFF)

if(WIN32)
    option(USE_D3D11 "Build with Direct3D 11 backend" ON)
    option(USE_VULKAN "Build with Vulkan backend" OFF)
elseif(APPLE)
    set(USE_D3D11 OFF CACHE BOOL "" FORCE)
    option(USE_VULKAN "Build with Vulkan backend (MoltenVK)" ON)
else()
    set(USE_D3D11 OFF CACHE BOOL "" FORCE)
    option(USE_VULKAN "Build with Vulkan backend" ON)
endif()

# --- External dependencies ---
add_subdirectory(extern/sdl3)

if(USE_D3D11)
    add_subdirectory(extern/d3d11)
endif()

# FFmpeg (audio decoding in SDLAudioManager + Bink cinematics).
# Windows: vendored x64 DLLs in extern/ffmpeg.
# Android: static arm64 build from scripts/android/build_ffmpeg.sh, located
#          through FFMPEG_ANDROID_DIR (install prefix with include/ and lib/).
if(WIN32 OR ANDROID)
    option(USE_FFMPEG "Use FFmpeg for audio/video decoding" ON)
else()
    option(USE_FFMPEG "Use FFmpeg for audio/video decoding" OFF)
endif()
if(USE_FFMPEG)
    if(ANDROID)
        set(FFMPEG_ANDROID_DIR "" CACHE PATH "FFmpeg arm64 install prefix (scripts/android/build_ffmpeg.sh)")
        if(NOT EXISTS "${FFMPEG_ANDROID_DIR}/lib/libavcodec.a")
            message(FATAL_ERROR "FFMPEG_ANDROID_DIR must point at an arm64 FFmpeg build: run scripts/android/build_ffmpeg.sh <dir>")
        endif()
        add_library(ffmpeglibs INTERFACE)
        target_include_directories(ffmpeglibs INTERFACE "${FFMPEG_ANDROID_DIR}/include")
        target_link_libraries(ffmpeglibs INTERFACE
            "${FFMPEG_ANDROID_DIR}/lib/libavformat.a"
            "${FFMPEG_ANDROID_DIR}/lib/libavcodec.a"
            "${FFMPEG_ANDROID_DIR}/lib/libswscale.a"
            "${FFMPEG_ANDROID_DIR}/lib/libswresample.a"
            "${FFMPEG_ANDROID_DIR}/lib/libavutil.a"
            m)
        target_compile_definitions(ffmpeglibs INTERFACE RTS_HAS_FFMPEG)
    else()
        add_subdirectory(extern/ffmpeg)
    endif()
endif()

if(USE_VULKAN)
    if(NOT ANDROID)
        find_package(Vulkan QUIET)
    endif()
    if(NOT Vulkan_FOUND)
        # Fall back to vendored Vulkan headers + system loader
        message(STATUS "Vulkan SDK not found, using vendored headers from extern/vulkan/")
        add_library(Vulkan::Headers INTERFACE IMPORTED)
        set_target_properties(Vulkan::Headers PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/extern/vulkan/include")
        # On macOS with MoltenVK, the loader is provided by the MoltenVK package
        # On Linux, vulkan-1 is provided by the system
        add_library(Vulkan::Vulkan INTERFACE IMPORTED)
        set_target_properties(Vulkan::Vulkan PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/extern/vulkan/include")
        if(APPLE)
            # MoltenVK provides the Vulkan ICD; link the loader
            find_library(MOLTENVK_LIB MoltenVK)
            if(MOLTENVK_LIB)
                set_target_properties(Vulkan::Vulkan PROPERTIES INTERFACE_LINK_LIBRARIES "${MOLTENVK_LIB}")
            endif()
        elseif(WIN32)
            # On Windows, link vulkan-1.lib from the SDK or require it
            find_library(VULKAN_LIB vulkan-1)
            if(VULKAN_LIB)
                set_target_properties(Vulkan::Vulkan PROPERTIES INTERFACE_LINK_LIBRARIES "${VULKAN_LIB}")
            endif()
        elseif(ANDROID)
            # Android: libvulkan.so ships with the OS (NDK stub for linking)
            set_target_properties(Vulkan::Vulkan PROPERTIES INTERFACE_LINK_LIBRARIES "vulkan")
        else()
            # Linux: dynamic load via dlopen at runtime
            set_target_properties(Vulkan::Vulkan PROPERTIES INTERFACE_LINK_LIBRARIES "dl")
        endif()
    endif()
endif()

# --- Shader compilation ---

# Step 1: generate_inc.py — every Renderer/Shaders/VulkanHLSL/*.hlsl becomes
# a sibling *.hlsl.inc that ShaderSource.h / GPUParticleShaders.h consume as
# raw-string-literal initializers for the D3D11 runtime-compile path.
# Uses a custom_target with ALL so it runs every configure; the script itself
# skips unchanged files.
find_program(PYTHON_EXECUTABLE NAMES python3 python)
if(PYTHON_EXECUTABLE)
    add_custom_target(generate_shader_includes ALL
        COMMAND "${PYTHON_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/Renderer/Shaders/scripts/generate_inc.py"
                "${CMAKE_CURRENT_SOURCE_DIR}/Renderer/Shaders/VulkanHLSL"
        COMMENT "Generating shader .inc files from .hlsl sources"
        VERBATIM
    )
else()
    message(WARNING "Python not found — shader .inc files will not be regenerated automatically. Edit .hlsl files and run Renderer/Shaders/scripts/generate_inc.py manually.")
endif()

# Step 2: compile_shaders.cmake — dxc invocations that produce the Vulkan
# SPIR-V blobs. Separate from step 1 because DX11 builds also need step 1
# to keep ShaderSource.h's includes fresh.
find_program(DXC_EXECUTABLE dxc HINTS "${VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/Bin")
if(DXC_EXECUTABLE)
    include(Renderer/Shaders/compile_shaders.cmake)
endif()

# --- Source files (extracted from vcxproj) ---
include(cmake/sources.cmake)

if(NOT USE_FFMPEG)
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*/VideoDevice/FFmpeg/.*")
endif()

# On non-Windows, filter out Win32-only sources
if(NOT WIN32)
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*MilesAudioDevice.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*VideoEnhancer.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*WOLBrowser.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*AudioVideoStubs.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*WWAudio.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX ".*wwmemlog.*")
    # Win32-only subsystems with no POSIX equivalent in this port:
    # Windows debug/profile libraries, registry, WWDownload (FTP patcher),
    # DbgHelp symbolication, COM helpers, MPU timer, version-resource
    # checks, WinHTTP REST client and the D3D11 ImGui backend.
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Core/Libraries/Source/debug/.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Core/Libraries/Source/profile/.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Core/Libraries/Source/WWVegas/WWDownload/.*")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "WWLib/(DbgHelpGuard|DbgHelpLoader|WWCOMUtil|mpu|rcfile|registry|verchk)\\.cpp$")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "GameNetwork/RestClient\\.cpp$")
    # SDLMouse replaces Win32Mouse (HCURSOR / WndProc cursor code).
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Win32Device/GameClient/Win32Mouse\\.cpp$")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "imgui_impl_dx11\\.cpp$")
    # SDL-backed implementations of the remaining Win32 calls.
    list(APPEND GAME_SOURCES Platform/Compat/Runtime/G64Runtime.cpp)
    list(APPEND GAME_SOURCES Platform/Compat/Runtime/G64LinkStubs.cpp)
    if(USE_FFMPEG)
        # FFmpegVideoPlayer plays .bik cinematics; the RAD Bink SDK is Windows-only.
        list(FILTER GAME_SOURCES EXCLUDE REGEX "VideoDevice/Bink/BinkVideoPlayer\\.cpp$")
    endif()
endif()

# Inspector panels are ImGui-dependent and assume the D3D11 ImGui backend.
# In a pure-Vulkan build (USE_D3D11=OFF), Inspector.cpp's #else branch
# compiles to no-op stubs, so we drop the panel sources too (they'd
# collide with the stubs at link time). Mirrors the ExcludedFromBuild
# conditions on these files in the DebugVK/ReleaseVK vcxproj configs.
if(NOT USE_D3D11)
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Inspector/Panels\\.cpp$")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Inspector/HudPanels\\.cpp$")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Inspector/AIPanels\\.cpp$")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Inspector/ScriptPanel\\.cpp$")
    list(FILTER GAME_SOURCES EXCLUDE REGEX "Inspector/DestructionTimeline\\.cpp$")
endif()

# --- Win32 compatibility layer (Linux/macOS/Android) ---
# Platform/Compat provides a POSIX implementation of the Win32/MSVC surface the
# engine relies on (windows.h shim, string/time/thread helpers, COM types).
# Adapted from GeneralsX CompatLib (GPL-3.0) and DXVK native headers (zlib).
if(NOT WIN32)
    # Built as its own library: these sources must not see the game PCH.
    file(GLOB COMPAT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Compat/Source/*.cpp")
    add_library(g64compat STATIC ${COMPAT_SOURCES})
    set_target_properties(g64compat PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_include_directories(g64compat PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Platform/Compat/Include
        ${CMAKE_CURRENT_SOURCE_DIR}/Platform/Compat/Include/dxvk
        ${CMAKE_CURRENT_SOURCE_DIR}/Core/Libraries/Source/WWVegas/WWLib)
    target_compile_options(g64compat PRIVATE -fms-extensions -w)
    target_link_libraries(g64compat PRIVATE sdl3lib)
endif()

# --- Create executable (shared library "main" on Android, loaded by SDLActivity) ---
if(ANDROID)
    add_library(generalszh SHARED ${GAME_SOURCES})
else()
    add_executable(generalszh ${GAME_SOURCES})
endif()

if(NOT WIN32)
    target_include_directories(generalszh BEFORE PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Platform/Compat/Include
    )
    target_include_directories(generalszh PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Platform/Compat/Include/dxvk
        ${CMAKE_CURRENT_SOURCE_DIR}/extern/DirectXMath/Inc
    )
    # MSVC language extensions used throughout the 2003 code base
    # (__int64, __declspec, anonymous structs, etc.).
    target_compile_options(generalszh PRIVATE
        -fms-extensions -fdeclspec -fno-strict-aliasing -fsigned-char
        -w -Wno-error=format-security
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-c++11-narrowing -fno-delayed-template-parsing>
    )
    target_compile_definitions(generalszh PRIVATE HAVE_STRLCPY HAVE_STRLCAT)
endif()

# Precompiled header (C++ only — C files like zlib don't use it)
target_precompile_headers(generalszh PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:pch.h>")

if(TARGET compile_shaders)
    add_dependencies(generalszh compile_shaders)
endif()
if(TARGET generate_shader_includes)
    add_dependencies(generalszh generate_shader_includes)
endif()

# --- Include directories ---
target_include_directories(generalszh PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    extern/imgui
    extern/imgui/backends
    GeneralsMD/Code/Main
    GeneralsMD/Code/GameEngine/Include
    GeneralsMD/Code/GameEngine/Include/Precompiled
    GeneralsMD/Code/GameEngineDevice/Include
    GeneralsMD/Code/GameEngineDevice/Include/Stubs
    GeneralsMD/Code/GameEngineDevice/Include/Stubs/mss
    GeneralsMD/Code/Libraries/Source/WWVegas
    GeneralsMD/Code/Libraries/Source/WWVegas/WW3D2
    Core/GameEngine/Include
    Core/GameEngineDevice/Include
    Core/Libraries/Include
    Core/Libraries/Source/debug
    Core/Libraries/Source/profile
    Core/Libraries/Source/WWVegas
    Core/Libraries/Source/WWVegas/WW3D2
    Core/Libraries/Source/WWVegas/WWAudio
    Core/Libraries/Source/WWVegas/WWDebug
    Core/Libraries/Source/WWVegas/WWLib
    Core/Libraries/Source/WWVegas/WWMath
    Core/Libraries/Source/WWVegas/WWSaveLoad
    Core/Libraries/Source/Compression
    Core/Libraries/Source/EABrowserDispatch/stub
    Core/Libraries/Source/EABrowserEngine/stub
    Core/Main
    Platform
    Renderer
    Renderer/Core
    extern/d3d11
    extern/vulkan/include
    extern/json
    extern/zlib
    extern/sqlite3
    extern/bink
    extern/lzhl_wrapper
    extern/lzhl_wrapper/CompLibHeader
    $<$<NOT:$<BOOL:${ANDROID}>>:${CMAKE_CURRENT_SOURCE_DIR}/extern/ffmpeg/include>
    resources/gitinfo
)

# ATL headers (required by PreRTS.h on Windows)
if(WIN32)
    # Search all installed MSVC toolset versions for ATL
    file(GLOB MSVC_VERSIONS "$ENV{VCToolsInstallDir}/atlmfc/include"
                            "C:/Program Files/Microsoft Visual Studio/*/Community/VC/Tools/MSVC/*/atlmfc/include"
                            "C:/Program Files/Microsoft Visual Studio/*/Enterprise/VC/Tools/MSVC/*/atlmfc/include"
                            "C:/Program Files/Microsoft Visual Studio/*/Professional/VC/Tools/MSVC/*/atlmfc/include"
                            "C:/Program Files (x86)/Microsoft Visual Studio/*/Community/VC/Tools/MSVC/*/atlmfc/include"
    )
    if(MSVC_VERSIONS)
        list(GET MSVC_VERSIONS -1 ATL_INCLUDE)
        target_include_directories(generalszh PRIVATE "${ATL_INCLUDE}")
        # Also add ATL lib directory
        get_filename_component(ATL_BASE "${ATL_INCLUDE}" DIRECTORY)
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            target_link_directories(generalszh PRIVATE "${ATL_BASE}/lib/x64")
        else()
            target_link_directories(generalszh PRIVATE "${ATL_BASE}/lib/x86")
        endif()
        message(STATUS "ATL: ${ATL_BASE}")
    endif()
endif()

# --- Compile definitions ---
target_compile_definitions(generalszh PRIVATE
    RTS_RELEASE
    NDEBUG
    DEBUG_LOGGING=1
    DISABLE_DEBUG_CRASHING=1
    DISABLE_DEBUG_STACKTRACE=1
    DISABLE_MEMORYPOOL_CHECKPOINTING=1
    DISABLE_MEMORYPOOL_STACKTRACE=1
    IG_DEBUG_STACKTRACE
    RTS_ZEROHOUR=1
    Z_PREFIX
    _SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS
    _CRT_NONSTDC_NO_WARNINGS
    _CRT_SECURE_NO_WARNINGS
)

# MiniDumper relies on DbgHelp (Windows only).
if(WIN32)
    target_compile_definitions(generalszh PRIVATE RTS_ENABLE_CRASHDUMP=1)
endif()

if(USE_SDL)
    target_compile_definitions(generalszh PRIVATE USE_SDL)
endif()

if(PUBLIC_BUILD)
    target_compile_definitions(generalszh PRIVATE
        RTS_PUBLIC=1
        GENERALS_TELEMETRY=0
        DISABLE_DEBUG_LOGGING=1
    )
endif()

if(USE_D3D11)
    target_compile_definitions(generalszh PRIVATE BUILD_WITH_D3D11)
endif()

if(USE_VULKAN)
    target_compile_definitions(generalszh PRIVATE BUILD_WITH_VULKAN)
endif()

# --- Link libraries ---
target_link_libraries(generalszh PRIVATE sdl3lib)
if(NOT WIN32)
    target_link_libraries(generalszh PRIVATE g64compat)
endif()

if(USE_D3D11)
    target_link_libraries(generalszh PRIVATE d3d11lib)
endif()

if(USE_VULKAN)
    target_link_libraries(generalszh PRIVATE Vulkan::Vulkan)
endif()

if(USE_FFMPEG)
    target_link_libraries(generalszh PRIVATE ffmpeglibs)
    target_compile_definitions(generalszh PRIVATE RTS_HAS_FFMPEG)
endif()

if(WIN32)
    target_link_libraries(generalszh PRIVATE
        comctl32 imm32 vfw32 winmm version
        xaudio2 comsuppw ws2_32
        kernel32 user32 gdi32 shell32
        ole32 oleaut32 uuid comdlg32 advapi32
    )
endif()

if(APPLE)
    find_library(COCOA_FRAMEWORK Cocoa)
    find_library(IOKIT_FRAMEWORK IOKit)
    target_link_libraries(generalszh PRIVATE
        ${COCOA_FRAMEWORK}
        ${IOKIT_FRAMEWORK}
    )
endif()

# --- Output ---
set_target_properties(generalszh PROPERTIES
    OUTPUT_NAME "generalszh"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/GameData"
)

if(ANDROID)
    # SDLActivity loads libmain.so and calls SDL_main.
    set_target_properties(generalszh PROPERTIES OUTPUT_NAME "main")
    target_link_libraries(generalszh PRIVATE android log)
    # -Bsymbolic: FFmpeg's static aarch64 NEON code references its own tables
    # with non-preemptible relocations, which a shared object only allows
    # when symbols bind locally.
    target_link_options(generalszh PRIVATE -Wl,--no-undefined -Wl,-Bsymbolic -Wl,--error-limit=0)
endif()

if(WIN32)
    set_target_properties(generalszh PROPERTIES WIN32_EXECUTABLE TRUE)

    # Copy runtime DLLs
    if(DEFINED SDL3_DLL_PATH AND EXISTS "${SDL3_DLL_PATH}")
        add_custom_command(TARGET generalszh POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_DLL_PATH}" $<TARGET_FILE_DIR:generalszh>
            COMMENT "Copying SDL3.dll...")
    endif()
endif()
