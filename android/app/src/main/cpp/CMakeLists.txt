cmake_minimum_required(VERSION 3.22.1)
project(projetdev C CXX ASM)

# The shared code base targets newlib/gcc, not clang: do not let clang warnings
# (format-security, function pointer types, ...) stop the Android build.
add_compile_options(-Wno-format-security -Wno-error)

# android/app/src/main/cpp -> repository root is five levels up.
set(ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../..")
set(ANDROID_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(APP_VERSION "1.3.1-android")

# The whole shared app (menus, settings, network, streaming), except the
# unfinished webrtc_peer.c. The phone's single-screen layout reuses the
# Vita's screens.c, drawn by source/android/ui.c.
file(GLOB SHARED_APP_SOURCES "${ROOT}/source/*.c")
list(FILTER SHARED_APP_SOURCES EXCLUDE REGEX "webrtc_peer\\.c$")
list(APPEND SHARED_APP_SOURCES "${ROOT}/source/vita/screens.c")

# jansson, from the vendored source (as the Vita build does).
file(GLOB JANSSON_SOURCES "${ROOT}/vendor/jansson/src/*.c")
set_source_files_properties(${JANSSON_SOURCES} PROPERTIES COMPILE_DEFINITIONS "HAVE_CONFIG_H=1")

# WebRTC's echo canceller (the subset TriCord ships, as tools/build-aecm.sh).
file(GLOB_RECURSE AECM_SOURCES "${ROOT}/vendor/webrtc-aecm/*.c" "${ROOT}/vendor/webrtc-aecm/*.cpp")
add_library(aecm STATIC ${AECM_SOURCES})
target_include_directories(aecm PUBLIC "${ROOT}/vendor/webrtc-aecm")
target_compile_options(aecm PRIVATE -w -fno-exceptions -fno-rtti)

# DTLS/SRTP/libpeer/mbedTLS: the same transport the 3DS and Vita builds use.
add_subdirectory("${ROOT}/transport" transport_build)

# Real libcurl (built with the vendored mbedTLS) when CI downloaded its source
# into android/third_party/curl-src; otherwise the stand-in stub.
set(REAL_CURL OFF)
if(EXISTS "${ANDROID_DIR}/third_party/curl-src/CMakeLists.txt")
  set(REAL_CURL ON)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
  set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
  set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_LIBCURL_DOCS OFF CACHE BOOL "" FORCE)
  set(ENABLE_CURL_MANUAL OFF CACHE BOOL "" FORCE)
  set(CURL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
  set(CURL_ENABLE_EXPORT_TARGET OFF CACHE BOOL "" FORCE)
  set(CURL_DISABLE_LDAP ON CACHE BOOL "" FORCE)
  set(CURL_DISABLE_LDAPS ON CACHE BOOL "" FORCE)
  set(USE_LIBIDN2 OFF CACHE BOOL "" FORCE)
  set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
  set(CURL_BROTLI OFF CACHE BOOL "" FORCE)
  set(USE_NGHTTP2 OFF CACHE BOOL "" FORCE)
  set(CURL_USE_MBEDTLS ON CACHE BOOL "" FORCE)
  set(MBEDTLS_INCLUDE_DIRS "${ROOT}/vendor/mbedtls/include" CACHE PATH "" FORCE)
  set(MBEDTLS_LIBRARY mbedtls CACHE FILEPATH "" FORCE)
  set(MBEDX509_LIBRARY mbedx509 CACHE FILEPATH "" FORCE)
  set(MBEDCRYPTO_LIBRARY mbedcrypto CACHE FILEPATH "" FORCE)
  add_subdirectory("${ANDROID_DIR}/third_party/curl-src" curl_build EXCLUDE_FROM_ALL)
  message(STATUS "Worry Android: building real libcurl with mbedTLS")
endif()

# Temporary stand-in for Opus until its source is built for Android
# (android/stubs): the stream's sound fails cleanly.
file(GLOB STUB_SOURCES "${ANDROID_DIR}/stubs/*/stub.c")
if(REAL_CURL)
  list(FILTER STUB_SOURCES EXCLUDE REGEX "curl/stub\\.c$")
endif()
add_library(dev_stubs STATIC ${STUB_SOURCES})
target_include_directories(dev_stubs PUBLIC "${ANDROID_DIR}/stubs")

set(ANDROID_SOURCES
    "${ROOT}/source/android/entry.c"
    "${ROOT}/source/android/platform.c"
    "${ROOT}/source/android/system.c"
    "${ROOT}/source/android/input.c"
    "${ROOT}/source/android/audio.c"
    "${ROOT}/source/android/keyboard.c"
    "${ROOT}/source/android/ui.c"
    "${ROOT}/source/android/ui_art.c"
    "${ROOT}/source/android/render.c"
    "${ROOT}/source/android/video.c"
    "${ROOT}/source/android/package.c"
    "${ROOT}/source/android/shortcut.c")

add_library(projetdev SHARED
    ${SHARED_APP_SOURCES}
    ${ANDROID_SOURCES}
    ${JANSSON_SOURCES}
    "${CMAKE_CURRENT_LIST_DIR}/generated/assets.S")

# The shared main() runs on its own thread, called from entry.c.
set_source_files_properties("${ROOT}/source/main.c" PROPERTIES COMPILE_DEFINITIONS "main=projetdev_main")

target_compile_definitions(projetdev PRIVATE APP_VERSION="${APP_VERSION}")
target_compile_options(projetdev PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare
    -Wno-unused-function -Wno-format-security -Wno-error)
target_include_directories(projetdev PRIVATE
    "${ROOT}/include"
    "${ROOT}/android"
    "${ROOT}/vendor/jansson/src"
    "${ROOT}/vendor/libpeer/src"
    "${ROOT}/vendor/mbedtls/include"
    "${ROOT}/vendor/libsrtp/include"
    "${ROOT}/vendor/stb"
    "${ANDROID_DIR}/third_party"
    "${CMAKE_BINARY_DIR}/transport_build/include")
target_link_libraries(projetdev PRIVATE
    peer srtp2 mbedtls mbedx509 mbedcrypto aecm)
if(REAL_CURL)
  target_link_libraries(projetdev PRIVATE libcurl)
endif()
target_link_libraries(projetdev PRIVATE dev_stubs log android OpenSLES mediandk z m)
