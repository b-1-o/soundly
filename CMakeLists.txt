cmake_minimum_required(VERSION 3.22)
project(soundly VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Qml)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PULSE REQUIRED IMPORTED_TARGET libpulse)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(soundly
    src/main.cpp
    src/AudioController.h
    src/AudioController.cpp
    src/audio/DspProcessor.h
    src/audio/DspProcessor.cpp
    src/audio/PulseAudioBackend.h
    src/audio/PulseAudioBackend.cpp
)

qt_add_qml_module(soundly
    URI Soundly
    VERSION 1.0
    QML_FILES
        qml/Main.qml
    RESOURCES
        data/soundly.svg
)

target_include_directories(soundly PRIVATE src)
target_link_libraries(soundly PRIVATE
    Qt6::Quick
    Qt6::Qml
    PkgConfig::PULSE
)

target_compile_options(soundly PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

install(TARGETS soundly RUNTIME DESTINATION bin)
install(FILES data/soundly.desktop DESTINATION share/applications)
install(FILES data/soundly.svg DESTINATION share/icons/hicolor/scalable/apps)

include(CTest)
if(BUILD_TESTING)
    add_executable(soundly-dsp-smoke
        tests/dsp_smoke.cpp
        src/audio/DspProcessor.cpp
    )
    target_include_directories(soundly-dsp-smoke PRIVATE src/audio)
    add_test(NAME dsp-smoke COMMAND soundly-dsp-smoke)
endif()
