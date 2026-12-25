# sherpa-onnx (Apache-2.0): the speech engine NowCaption's models run on, as k2-fsa's prebuilt libraries (its C API
# and the ONNX Runtime it uses), pinned to the version the NowCaption app uses. The C API header is in
# third_party/sherpa-onnx (the -lib packages have no headers).
#
# By default both are linked statically into the plugin (SHERPA_ONNX_STATIC). Other OBS plugins bring their own
# ONNX Runtime, of other versions, as onnxruntime.dll or libonnxruntime.so/.dylib: a process holds one library of a
# name, so whichever plugin loads second would get the first one's. Linked in, ours has no name to clash with (and
# on Linux its symbols are hidden, see CMakeLists.txt).
#
# SHERPA_ONNX_ROOT: a folder whose lib/ has the libraries already, instead of downloading them.

include_guard(GLOBAL)

set(SHERPA_ONNX_VERSION 2.0.1)
option(SHERPA_ONNX_STATIC "Link sherpa-onnx and ONNX Runtime into the plugin" ON)
set(SHERPA_ONNX_ROOT "" CACHE PATH "Folder with sherpa-onnx's prebuilt libraries in lib/ (empty: download)")

if(SHERPA_ONNX_STATIC)
  if(WIN32)
    set(_sherpa_name "sherpa-onnx-v${SHERPA_ONNX_VERSION}-win-x64-static-MD-Release-no-tts-lib")
    set(_sherpa_sha256 4363edb91a5ece5ef2c679cb40a9aa6d318123641de2c9e2cf561dd8c61bb48e)
  elseif(APPLE)
    set(_sherpa_name "sherpa-onnx-v${SHERPA_ONNX_VERSION}-osx-universal2-static-no-tts-lib")
    set(_sherpa_sha256 bd4cdc1c4122d249c46187fb36528733186f7bf52e8ceae716bd37255550a567)
  elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set(_sherpa_name "sherpa-onnx-v${SHERPA_ONNX_VERSION}-linux-x64-static-no-tts-lib")
    set(_sherpa_sha256 4b4c36e5560696e2864da3d9a7cdbb1fc1f0ce7af3509e19a659341debda009a)
  else()
    message(FATAL_ERROR "No prebuilt sherpa-onnx for ${CMAKE_SYSTEM_PROCESSOR}: set SHERPA_ONNX_ROOT")
  endif()
else()
  if(WIN32)
    set(_sherpa_name "sherpa-onnx-v${SHERPA_ONNX_VERSION}-win-x64-shared-MD-Release-no-tts-lib")
    set(_sherpa_sha256 3aea6fc2360ac67b349f61b5cbe237f34b2bb53dc805aa4b3df7ab23ba7ab35c)
  elseif(APPLE)
    set(_sherpa_name "sherpa-onnx-v${SHERPA_ONNX_VERSION}-osx-universal2-shared-no-tts-lib")
    set(_sherpa_sha256 242b0593a033456e9344a76a11713d1c55da794d0e37eabf6acabaf7beeb2b36)
  elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set(_sherpa_name "sherpa-onnx-v${SHERPA_ONNX_VERSION}-linux-x64-shared-no-tts-lib")
    set(_sherpa_sha256 ce437357915491e6f2754b52bec7dcf62ff6fc6aaed9cdcd66f17807bbaef374)
  else()
    message(FATAL_ERROR "No prebuilt sherpa-onnx for ${CMAKE_SYSTEM_PROCESSOR}: set SHERPA_ONNX_ROOT")
  endif()
endif()

if(NOT SHERPA_ONNX_ROOT)
  set(_sherpa_deps "${CMAKE_SOURCE_DIR}/.deps")
  set(_sherpa_archive "${_sherpa_deps}/${_sherpa_name}.tar.bz2")
  if(NOT EXISTS "${_sherpa_deps}/${_sherpa_name}/lib")
    message(STATUS "Downloading ${_sherpa_name}")
    file(
      DOWNLOAD
        "https://github.com/k2-fsa/sherpa-onnx/releases/download/v${SHERPA_ONNX_VERSION}/${_sherpa_name}.tar.bz2"
        "${_sherpa_archive}"
      EXPECTED_HASH SHA256=${_sherpa_sha256}
      TLS_VERIFY ON
      STATUS _sherpa_status
    )
    list(GET _sherpa_status 0 _sherpa_code)
    if(NOT _sherpa_code EQUAL 0)
      message(FATAL_ERROR "Could not download sherpa-onnx: ${_sherpa_status}")
    endif()
    file(ARCHIVE_EXTRACT INPUT "${_sherpa_archive}" DESTINATION "${_sherpa_deps}")
    file(REMOVE "${_sherpa_archive}")
  endif()
  set(SHERPA_ONNX_ROOT "${_sherpa_deps}/${_sherpa_name}")
endif()

# ONNX Runtime's own list of the code inside it goes in data/licences, so in every package (not kept in git).
set(_onnxruntime_notices "${CMAKE_SOURCE_DIR}/data/licences/onnxruntime-ThirdPartyNotices.txt")
file(
  DOWNLOAD
    "https://raw.githubusercontent.com/microsoft/onnxruntime/v1.28.2/ThirdPartyNotices.txt"
    "${_onnxruntime_notices}"
  EXPECTED_HASH SHA256=0e07b95f3a8d6230037707c5c4a2b554d12c4cb67369669ac255635528ffcee2
  TLS_VERIFY ON
)

set(_sherpa_lib "${SHERPA_ONNX_ROOT}/lib")
set(SHERPA_ONNX_RUNTIME_FILES "")

if(SHERPA_ONNX_STATIC)
  add_library(sherpa-onnx::c-api INTERFACE IMPORTED GLOBAL)
  # in link order: each before what it uses
  set(
    _sherpa_parts
    sherpa-onnx-c-api
    sherpa-onnx-core
    kaldi-decoder-core
    sherpa-onnx-kaldifst-core
    sherpa-onnx-fstfar
    sherpa-onnx-fst
    kaldi-native-fbank-core
    kissfft-float
    ssentencepiece_core
    utf8proc
    onnxruntime
  )
  set(_sherpa_archives "")
  foreach(_part IN LISTS _sherpa_parts)
    if(WIN32)
      list(APPEND _sherpa_archives "${_sherpa_lib}/${_part}.lib")
    else()
      list(APPEND _sherpa_archives "${_sherpa_lib}/lib${_part}.a")
    endif()
  endforeach()
  if(WIN32)
    # what ONNX Runtime uses of Windows: event tracing and the registry, device lists, stack traces, paths
    set(_sherpa_system advapi32 setupapi dbghelp pathcch)
  elseif(APPLE)
    set(_sherpa_system "-framework Foundation" "-framework CoreFoundation")
  else()
    find_package(Threads REQUIRED)
    set(_sherpa_system Threads::Threads ${CMAKE_DL_LIBS} m)
  endif()
  set_target_properties(
    sherpa-onnx::c-api
    PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/third_party/sherpa-onnx/include"
      INTERFACE_LINK_LIBRARIES "${_sherpa_archives};${_sherpa_system}"
  )
  return()
endif()

add_library(sherpa-onnx::c-api SHARED IMPORTED GLOBAL)
set_target_properties(
  sherpa-onnx::c-api
  PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/third_party/sherpa-onnx/include"
)

if(WIN32)
  set_target_properties(
    sherpa-onnx::c-api
    PROPERTIES
      IMPORTED_LOCATION "${_sherpa_lib}/sherpa-onnx-c-api.dll"
      IMPORTED_IMPLIB "${_sherpa_lib}/sherpa-onnx-c-api.lib"
      INTERFACE_COMPILE_DEFINITIONS SHERPA_ONNX_BUILD_SHARED_LIBS
  )
  set(
    SHERPA_ONNX_RUNTIME_FILES
    "${_sherpa_lib}/sherpa-onnx-c-api.dll"
    "${_sherpa_lib}/onnxruntime.dll"
    "${_sherpa_lib}/onnxruntime_providers_shared.dll"
  )
elseif(APPLE)
  set_target_properties(sherpa-onnx::c-api PROPERTIES IMPORTED_LOCATION "${_sherpa_lib}/libsherpa-onnx-c-api.dylib")
  set(SHERPA_ONNX_RUNTIME_FILES "${_sherpa_lib}/libsherpa-onnx-c-api.dylib" "${_sherpa_lib}/libonnxruntime.dylib")
else()
  set_target_properties(
    sherpa-onnx::c-api
    PROPERTIES
      IMPORTED_LOCATION "${_sherpa_lib}/libsherpa-onnx-c-api.so"
      IMPORTED_SONAME libsherpa-onnx-c-api.so
      INTERFACE_LINK_OPTIONS "LINKER:-rpath-link,${_sherpa_lib}"
  )
  set(SHERPA_ONNX_RUNTIME_FILES "${_sherpa_lib}/libsherpa-onnx-c-api.so" "${_sherpa_lib}/libonnxruntime.so")
endif()
