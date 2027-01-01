cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" ON)
option(ENABLE_QT "Use Qt functionality" ON)
option(BUILD_PLUGIN "Build the OBS plugin (off: only the speech engine and its test tools)" ON)
option(BUILD_TESTS "Build the command-line test tools (tests/)" OFF)

include(compilerconfig)
include(defaults)
include(helpers)
include(sherpa-onnx)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for clangd and other editors

find_package(CURL REQUIRED)
find_package(ZLIB QUIET)
if(NOT ZLIB_FOUND)
  # Not every platform's OBS dependencies have zlib: build it (static) from its source.
  include(FetchContent)
  FetchContent_Declare(
    zlib
    URL https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz
    URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
  )
  set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(zlib)
  set_property(TARGET zlibstatic PROPERTY POSITION_INDEPENDENT_CODE ON)
  target_include_directories(zlibstatic INTERFACE "${zlib_SOURCE_DIR}" "${zlib_BINARY_DIR}")
  add_library(ZLIB::ZLIB ALIAS zlibstatic)
endif()

# Everything that needs neither OBS nor Qt: the speech engine, the languages and their downloads, the caption
# worker, the outputs' text and timing, and the style's maths. The tests run it on its own.
add_library(nowcaption-core STATIC)
target_sources(
  nowcaption-core
  PRIVATE
    src/platform/platform.cpp
    src/util/files.cpp
    src/util/json.cpp
    src/engine/captioner.cpp
    src/engine/captioner-lines.cpp
    src/engine/captioner-watch.cpp
    src/engine/sherpa.cpp
    src/engine/steady.cpp
    src/engine/text.cpp
    src/engine/tokens.cpp
    src/engine/word-fixes.cpp
    src/engine/words.cpp
    src/packs/catalogue.cpp
    src/packs/download.cpp
    src/packs/install.cpp
    src/packs/languages.cpp
    src/packs/locale-language.cpp
    src/packs/manifest.cpp
    src/packs/models.cpp
    src/packs/names.cpp
    src/packs/sha256.cpp
    src/packs/tar.cpp
    src/audio/caption-worker.cpp
    src/audio/input-buffer.cpp
    src/audio/output-gate.cpp
    src/outputs/arabic-shaping.cpp
    src/outputs/caption-feed.cpp
    src/outputs/caption-rows.cpp
    src/outputs/caption-track.cpp
    src/outputs/profanity.cpp
    src/outputs/rtl-rows.cpp
    src/outputs/srt.cpp
    src/style/bidi.cpp
    src/style/caption-style.cpp
    src/style/layout.cpp
    src/style/motion.cpp
    src/style/word-tracker.cpp
)
target_include_directories(nowcaption-core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(nowcaption-core PUBLIC sherpa-onnx::c-api PRIVATE CURL::libcurl ZLIB::ZLIB)
set_target_properties(nowcaption-core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The caption source's drawing: Qt, but no OBS.
if(ENABLE_QT)
  find_package(Qt6 REQUIRED COMPONENTS Core Gui)
  add_library(nowcaption-render STATIC src/style/render.cpp src/style/blur.cpp)
  target_link_libraries(nowcaption-render PUBLIC nowcaption-core Qt6::Core Qt6::Gui)
  set_target_properties(nowcaption-render PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

if(BUILD_PLUGIN)
  add_library(${CMAKE_PROJECT_NAME} MODULE)

  find_package(libobs REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs nowcaption-core)

  if(ENABLE_FRONTEND_API)
    find_package(obs-frontend-api REQUIRED)
    target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE HAVE_FRONTEND_API)
  endif()

  if(ENABLE_QT)
    target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE nowcaption-render)
    target_compile_options(
      ${CMAKE_PROJECT_NAME}
      PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
    )
  else()
    message(FATAL_ERROR "NowCaption's caption source draws its text with Qt: ENABLE_QT must be on")
  endif()

  target_sources(
    ${CMAKE_PROJECT_NAME}
    PRIVATE
      src/obs/plugin-main.cpp
      src/obs/filter.cpp
      src/obs/output-tap.cpp
      src/obs/source.cpp
      src/audio/resampler-obs.cpp
      src/outputs/live.cpp
      src/outputs/stream-captions.cpp
      src/outputs/text-source.cpp
      src/ui/filter-properties.cpp
      src/ui/source-properties.cpp
      src/ui/status-text.cpp
  )

  target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE PLUGIN_VERSION_STRING="${PLUGIN_VERSION}")
  set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})

  # sherpa-onnx and ONNX Runtime are inside the plugin: their symbols stay inside it too, so another plugin's
  # ONNX Runtime can neither take their place nor be taken over by them (on macOS, dyld would otherwise merge
  # the two versions' weak C++ definitions). Windows exports only what the plugin marks for export.
  if(SHERPA_ONNX_STATIC AND APPLE)
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE "LINKER:-exported_symbol,_obs_module_*")
  elseif(SHERPA_ONNX_STATIC AND NOT WIN32)
    # noexecstack: an assembly file in ONNX Runtime's archive says nothing about the stack, so the linker would
    # ask for an executable one, and newer glibc (Ubuntu 26.04's) then refuses to load the plugin at all
    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE "LINKER:--exclude-libs,ALL" "LINKER:-z,noexecstack")
  endif()

  # With SHERPA_ONNX_STATIC off: sherpa-onnx's libraries go beside the plugin (Linux, Windows) or in its bundle
  # (macOS).
  if(SHERPA_ONNX_RUNTIME_FILES AND WIN32)
    install(FILES ${SHERPA_ONNX_RUNTIME_FILES} DESTINATION "${CMAKE_PROJECT_NAME}/bin/64bit")
    add_custom_command(
      TARGET ${CMAKE_PROJECT_NAME}
      POST_BUILD
      COMMAND
        "${CMAKE_COMMAND}" -E copy_if_different ${SHERPA_ONNX_RUNTIME_FILES}
        "${CMAKE_CURRENT_BINARY_DIR}/rundir/$<CONFIG>"
    )
  elseif(SHERPA_ONNX_RUNTIME_FILES AND APPLE)
    set_target_properties(
      ${CMAKE_PROJECT_NAME}
      PROPERTIES
        INSTALL_RPATH "@loader_path/../Frameworks"
        BUILD_WITH_INSTALL_RPATH TRUE
        XCODE_EMBED_FRAMEWORKS "${SHERPA_ONNX_RUNTIME_FILES}"
        XCODE_EMBED_FRAMEWORKS_CODE_SIGN_ON_COPY YES
    )
  elseif(SHERPA_ONNX_RUNTIME_FILES)
    # $ORIGIN: the libraries beside the plugin (a user's plugins folder); $ORIGIN/nowcaption-obs: a
    # system install, where the folder of plugins must hold only plugins.
    set_target_properties(
      ${CMAKE_PROJECT_NAME}
      PROPERTIES INSTALL_RPATH "$ORIGIN:$ORIGIN/${CMAKE_PROJECT_NAME}" BUILD_WITH_INSTALL_RPATH TRUE
    )
    install(FILES ${SHERPA_ONNX_RUNTIME_FILES} DESTINATION "${CMAKE_INSTALL_LIBDIR}/obs-plugins/${CMAKE_PROJECT_NAME}")
    add_custom_command(
      TARGET ${CMAKE_PROJECT_NAME}
      POST_BUILD
      COMMAND
        "${CMAKE_COMMAND}" -E copy_if_different ${SHERPA_ONNX_RUNTIME_FILES}
        "${CMAKE_CURRENT_BINARY_DIR}/rundir/$<CONFIG>"
    )
  endif()
endif()

if(BUILD_TESTS)
  enable_testing()
  # one test program per module (tests/unit/test-<module>.cpp)
  foreach(
    module
    text
    tokens-steady
    words
    captioner
    json
    sha256
    catalogue
    tar-install
    output-gate
    caption-worker
    outputs
    style
  )
    add_executable(test-${module} tests/unit/test-${module}.cpp)
    target_link_libraries(test-${module} PRIVATE nowcaption-core)
    add_test(NAME ${module} COMMAND test-${module} WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
  endforeach()
  target_link_libraries(test-tar-install PRIVATE ZLIB::ZLIB)
  set_tests_properties(tar-install PROPERTIES ENVIRONMENT "NOWCAPTION_TEST_TMP=${CMAKE_CURRENT_BINARY_DIR}/test-tmp")
  # the translations (data/locale, docs/guide): en-US's keys and placeholders, read the way OBS reads them
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(
      NAME locales
      COMMAND "${Python3_EXECUTABLE}" tests/tools/check_locales.py
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
  endif()
  if(ENABLE_QT)
    add_executable(test-render tests/unit/test-render.cpp)
    target_link_libraries(test-render PRIVATE nowcaption-render)
    add_test(
      NAME render
      COMMAND test-render "${CMAKE_CURRENT_BINARY_DIR}/render-samples"
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    set_tests_properties(render PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
  endif()
  if(BUILD_PLUGIN AND ENABLE_FRONTEND_API)
    # drives a headless OBS for tests/obs-headless/run.sh; never part of the plugin
    add_library(nowcaption-test-driver MODULE tests/obs-headless/test-driver.cpp)
    target_link_libraries(nowcaption-test-driver PRIVATE OBS::libobs OBS::obs-frontend-api)
    set_target_properties(
      nowcaption-test-driver
      PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/rundir/$<CONFIG>"
    )
  endif()
  if(BUILD_PLUGIN)
    # the filter on a source of OBS's own library, with no OBS window and a made-up speech model
    add_executable(
      test-obs-filter
      tests/obs-filter/test-obs-filter.cpp
      src/obs/filter.cpp
      src/obs/output-tap.cpp
      src/audio/resampler-obs.cpp
      src/outputs/live.cpp
      src/outputs/stream-captions.cpp
      src/outputs/text-source.cpp
      src/ui/filter-properties.cpp
      src/ui/status-text.cpp
    )
    target_link_libraries(test-obs-filter PRIVATE OBS::libobs nowcaption-core)
    if(NOT UNIX OR APPLE)
      add_test(NAME obs-filter COMMAND test-obs-filter)
    else()
      find_program(XVFB_RUN xvfb-run) # OBS's hotkeys need an X server on Linux: one of the test's own
      if(XVFB_RUN)
        add_test(NAME obs-filter COMMAND "${XVFB_RUN}" -a $<TARGET_FILE:test-obs-filter>)
      else()
        # not left out without a word: this test is what keeps muted speech out of the captions
        set(_no_xvfb "the obs-filter test needs xvfb-run (Ubuntu: xvfb and xauth; Arch Linux: xorg-server-xvfb)")
        message(WARNING "${_no_xvfb}: it will fail until that is installed and CMake is run again")
        add_test(
          NAME obs-filter
          COMMAND sh -c "echo \"$1\" >&2; exit 1" sh "${_no_xvfb}"
        )
      endif()
    endif()
  endif()
  add_executable(nowcaption-cli tests/tools/nowcaption-cli.cpp)
  target_link_libraries(nowcaption-cli PRIVATE nowcaption-core)
endif()
