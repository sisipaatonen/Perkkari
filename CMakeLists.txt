cmake_minimum_required(VERSION 3.22)

file(STRINGS VERSION PERKKARI_VERSION LIMIT_COUNT 1)

# These have to be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Oldest supported macOS")
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Apple silicon only")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type")
endif()

project(Perkkari VERSION ${PERKKARI_VERSION} LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_subdirectory(libs/JUCE EXCLUDE_FROM_ALL)

juce_add_binary_data(PerkkariResources SOURCES
  resources/fonts/Geist-Medium.ttf
  resources/fonts/Geist-Bold.ttf
  resources/fonts/GeistMono-Medium.ttf
  resources/fonts/GeistMono-SemiBold.ttf
)
set_target_properties(PerkkariResources PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

include(FetchContent)

# ---- Sound engine ----
# Plain C++ that knows nothing about JUCE.
FetchContent_Declare(json
  URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
  URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)
add_library(PerkkariDsp STATIC
  src/dsp/Drums.cpp
  src/dsp/Filters.cpp
  src/dsp/Recipes.cpp
  src/dsp/Shaken.cpp
)
target_include_directories(PerkkariDsp PUBLIC src)
target_link_libraries(PerkkariDsp PRIVATE nlohmann_json::nlohmann_json)
target_compile_options(PerkkariDsp PRIVATE -O3 -Wall -Wextra -Wshadow -Wconversion)
set_target_properties(PerkkariDsp PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

add_executable(PerkkariRender tools/render/main.cpp)
set_target_properties(PerkkariRender PROPERTIES OUTPUT_NAME perkkari-render)
target_link_libraries(PerkkariRender PRIVATE PerkkariDsp)

# ---- Plugin ----
# On Linux this builds only the shared code, which is enough for the unit tests.
# Never change the two codes: saved Logic projects find the plugin by them.
juce_add_plugin(Perkkari
  PRODUCT_NAME "Perkkari"
  COMPANY_NAME "Perkkari"
  BUNDLE_ID "com.perkkari.plugin"
  PLUGIN_MANUFACTURER_CODE Perk
  PLUGIN_CODE Prkk
  FORMATS AU
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(Perkkari PRIVATE
  src/plugin/Processor.cpp
  src/ui/Editor.cpp
  src/ui/Look.cpp
)
target_include_directories(Perkkari PUBLIC src)
target_compile_definitions(Perkkari PUBLIC
  PERKKARI_VERSION="${PERKKARI_VERSION}"
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
)
target_link_libraries(Perkkari
  PRIVATE
    PerkkariResources
    juce::juce_audio_processors
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Fails the build when the finished plugin contains an audio recording.
if(TARGET Perkkari_AU)
  get_target_property(PERKKARI_AU Perkkari_AU JUCE_PLUGIN_ARTEFACT_FILE)
  add_custom_command(TARGET Perkkari_AU POST_BUILD
    COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/lint/check_no_audio.py" "${PERKKARI_AU}"
    VERBATIM)
endif()

# ---- Tests ----
option(PERKKARI_BUILD_TESTS "Build the tests" ON)
if(PERKKARI_BUILD_TESTS)
  enable_testing()
  FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG 08092139210881f01a34e60c5f2fd6afa0ea4024   # v3.16.1
  )
  FetchContent_MakeAvailable(Catch2)
  list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
  include(Catch)

  add_executable(PerkkariTests tests/PluginTests.cpp)
  set_target_properties(PerkkariTests PROPERTIES OUTPUT_NAME perkkari-tests)
  target_link_libraries(PerkkariTests PRIVATE Perkkari Catch2::Catch2)
  # The plugin links JUCE privately; the tests see exactly the same setup.
  target_include_directories(PerkkariTests PRIVATE $<TARGET_PROPERTY:Perkkari,INCLUDE_DIRECTORIES>)
  target_compile_definitions(PerkkariTests PRIVATE $<TARGET_PROPERTY:Perkkari,COMPILE_DEFINITIONS>)
  catch_discover_tests(PerkkariTests)

  add_executable(PerkkariSoundTests tests/SoundTests.cpp)
  set_target_properties(PerkkariSoundTests PROPERTIES OUTPUT_NAME perkkari-sound-tests)
  target_compile_definitions(PerkkariSoundTests PRIVATE PERKKARI_CONTENT="${CMAKE_CURRENT_SOURCE_DIR}/content")
  target_link_libraries(PerkkariSoundTests PRIVATE PerkkariDsp Catch2::Catch2WithMain)
  catch_discover_tests(PerkkariSoundTests)

  # Needs NumPy: python3 -m pip install numpy
  add_test(NAME "Sounds match the recipe tables"
    COMMAND Python3::Interpreter tools/measure/measure.py --render $<TARGET_FILE:PerkkariRender>
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

  add_test(NAME "Pattern and preset library"
    COMMAND Python3::Interpreter tools/lint/check_library.py
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME "Audio recordings are found"
    COMMAND Python3::Interpreter tests/test_check_no_audio.py
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

  # Opens the installed Audio Unit the way Logic does, as stereo and as multi-output.
  if(APPLE)
    add_executable(PerkkariAuCheck tests/AuCheck.cpp)
    set_target_properties(PerkkariAuCheck PROPERTIES OUTPUT_NAME perkkari-au-check)
    target_link_libraries(PerkkariAuCheck PRIVATE "-framework AudioToolbox" "-framework CoreFoundation")
  endif()
endif()
