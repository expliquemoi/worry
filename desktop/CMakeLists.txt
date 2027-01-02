cmake_minimum_required(VERSION 3.16)
project(worry_desktop C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
  set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)
endif()

add_compile_options(-Wno-format-security -Wno-error -Wno-error=incompatible-pointer-types -Wno-error=int-conversion)

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(WORRY_DESKTOP ON CACHE BOOL "" FORCE)

include(FetchContent)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glfw)
find_package(OpenGL REQUIRED)

set(OPUS_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(OPUS_BUILD_PROGRAMS OFF CACHE BOOL "" FORCE)
set(OPUS_BUILD_SHARED_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  opus
  URL https://github.com/xiph/opus/releases/download/v1.5.2/opus-1.5.2.tar.gz
)
FetchContent_MakeAvailable(opus)
find_package(Threads REQUIRED)

execute_process(
  COMMAND python3 "${CMAKE_CURRENT_LIST_DIR}/tools/embed_assets.py" "${CMAKE_CURRENT_BINARY_DIR}/generated/assets.S"
  RESULT_VARIABLE ASSETS_RESULT
)
if(NOT ASSETS_RESULT EQUAL 0)
  message(FATAL_ERROR "embed_assets.py failed: ${ASSETS_RESULT}")
endif()

file(GLOB SHARED_APP_SOURCES "${ROOT}/source/*.c")
list(FILTER SHARED_APP_SOURCES EXCLUDE REGEX "webrtc_peer\\.c$")

file(GLOB JANSSON_SOURCES "${ROOT}/vendor/jansson/src/*.c")
set_source_files_properties(${JANSSON_SOURCES} PROPERTIES COMPILE_DEFINITIONS "HAVE_CONFIG_H=1")

file(GLOB_RECURSE AECM_SOURCES "${ROOT}/vendor/webrtc-aecm/*.c" "${ROOT}/vendor/webrtc-aecm/*.cpp")
add_library(aecm STATIC ${AECM_SOURCES})
target_include_directories(aecm PUBLIC "${ROOT}/vendor/webrtc-aecm")
target_compile_options(aecm PRIVATE -w -fno-exceptions -fno-rtti)

if(WIN32)
  # The libpeer network stack is POSIX-only for now: build Worry with a clean
  # transport stub so the menus, sound and input work; streams stay unavailable.
  set(WORRY_STUB_TRANSPORT ON CACHE BOOL "" FORCE)
  list(FILTER SHARED_APP_SOURCES EXCLUDE REGEX "webrtc_transport\\.c$")
  list(FILTER SHARED_APP_SOURCES EXCLUDE REGEX "xcloud_stream\\.c$")
  list(FILTER SHARED_APP_SOURCES EXCLUDE REGEX "net_probe\\.c$")
  list(FILTER SHARED_APP_SOURCES EXCLUDE REGEX "phone_keyboard\\.c$")
endif()

add_subdirectory("${ROOT}/transport" transport_build)

set(DESKTOP_SOURCES
    "${CMAKE_CURRENT_LIST_DIR}/main.c"
    "${CMAKE_CURRENT_LIST_DIR}/window.c"
    "${CMAKE_CURRENT_LIST_DIR}/platform.c"
    "${CMAKE_CURRENT_LIST_DIR}/system.c"
    "${CMAKE_CURRENT_LIST_DIR}/input.c"
    "${CMAKE_CURRENT_LIST_DIR}/audio.c"
    "${CMAKE_CURRENT_LIST_DIR}/render.c"
    "${CMAKE_CURRENT_LIST_DIR}/keyboard.c"
    "${CMAKE_CURRENT_LIST_DIR}/package.c"
    "${CMAKE_CURRENT_LIST_DIR}/shortcut.c"
    "${CMAKE_CURRENT_LIST_DIR}/video.c")
if(WIN32)
  list(APPEND DESKTOP_SOURCES
      "${CMAKE_CURRENT_LIST_DIR}/transport_stub_win.c"
      "${CMAKE_CURRENT_LIST_DIR}/win_stubs.c")
endif()

add_executable(worry_desktop
    ${SHARED_APP_SOURCES}
    ${JANSSON_SOURCES}
    ${DESKTOP_SOURCES}
    "${ROOT}/source/vita/screens.c"
    "${ROOT}/source/android/ui.c"
    "${ROOT}/source/android/ui_art.c"
    "${ROOT}/android/stubs/curl/stub.c"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/assets.S"
)

set_source_files_properties("${ROOT}/source/main.c" PROPERTIES COMPILE_DEFINITIONS "main=worry_app_main")

target_compile_definitions(worry_desktop PRIVATE WORRY_DESKTOP=1 APP_VERSION="0.3-desktop")
target_compile_options(worry_desktop PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
    -Wno-unused-function -Wno-format-security -Wno-error -Wno-error=incompatible-pointer-types)
if(WIN32)
  target_compile_options(worry_desktop PRIVATE
      "$<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:-include>"
      "$<$<OR:$<COMPILE_LANGUAGE:C>,$<COMPILE_LANGUAGE:CXX>>:${CMAKE_CURRENT_LIST_DIR}/compat/win_prefix.h>")
endif()
target_include_directories(worry_desktop PRIVATE
    "${ROOT}/include"
    "${ROOT}/android"
    "${ROOT}/android/third_party"
    "${ROOT}/android/stubs"
    "${CMAKE_CURRENT_LIST_DIR}/compat"
    "${ROOT}/vendor/jansson/src"
    "${ROOT}/vendor/libpeer/src"
    "${ROOT}/vendor/mbedtls/include"
    "${ROOT}/vendor/libsrtp/include"
    "${ROOT}/vendor/stb"
    "${CMAKE_BINARY_DIR}/transport_build/include")
if(APPLE)
  target_link_libraries(worry_desktop PRIVATE
      glfw OpenGL::GL opus peer srtp2 mbedtls mbedx509 mbedcrypto aecm Threads::Threads z m
      "-framework AudioToolbox")
endif()
if(WIN32)
  target_link_libraries(worry_desktop PRIVATE
      glfw OpenGL::GL opus mbedtls mbedx509 mbedcrypto aecm Threads::Threads z m
      ws2_32 winmm advapi32 bcrypt)
  target_link_options(worry_desktop PRIVATE -static)
  set_target_properties(worry_desktop PROPERTIES WIN32_EXECUTABLE TRUE OUTPUT_NAME "Worry")
endif()
