cmake_minimum_required(VERSION 3.22)
project(soundly VERSION 0.2.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick Qml Widgets)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(soundly
    src/main.cpp
    src/AudioController.h
    src/AudioController.cpp
    src/audio/DspProcessor.h
    src/audio/DspProcessor.cpp
    src/audio/PipeWireBackend.h
    src/audio/PipeWireBackend.cpp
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
    Qt6::Widgets
    PkgConfig::PIPEWIRE
)

target_compile_options(soundly PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

# Generate a desktop entry with absolute paths for user-local installs.
# This lets launchers such as Noctalia start Soundly without relying on PATH.
set(SOUNDLY_ICON_FILE
    "${CMAKE_INSTALL_FULL_DATADIR}/icons/hicolor/scalable/apps/soundly.svg")
configure_file(
    data/soundly.desktop.in
    "${CMAKE_CURRENT_BINARY_DIR}/soundly.desktop"
    @ONLY
)

install(TARGETS soundly RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/soundly.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES data/soundly.svg
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps")

include(CTest)
if(BUILD_TESTING)
    add_executable(soundly-dsp-smoke
        tests/dsp_smoke.cpp
        src/audio/DspProcessor.cpp
    )
    target_include_directories(soundly-dsp-smoke PRIVATE src/audio)
    add_test(NAME dsp-smoke COMMAND soundly-dsp-smoke)

    add_test(NAME qml-smoke COMMAND soundly --smoke-test)
    set_tests_properties(qml-smoke PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()
