cmake_minimum_required(VERSION 3.16)
project(fcitx5-katakana-mode VERSION 2.0.0 LANGUAGES CXX)

find_package(Fcitx5Core 5.1 REQUIRED)
find_package(Fcitx5Module REQUIRED COMPONENTS Notifications)
include("${FCITX_INSTALL_CMAKECONFIG_DIR}/Fcitx5Utils/Fcitx5CompilerSettings.cmake")

add_library(katakanamode MODULE src/katakanamode.cpp)
target_link_libraries(katakanamode Fcitx5::Core Fcitx5::Module::Notifications)
install(TARGETS katakanamode DESTINATION "${FCITX_INSTALL_ADDONDIR}")
install(FILES katakanamode.conf DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")

include(CTest)
if(BUILD_TESTING)
    add_executable(test-katakanamode tests/test.cpp)
    target_include_directories(test-katakanamode PRIVATE src)
    target_link_libraries(test-katakanamode Fcitx5::Config)
    add_test(NAME katakanamode COMMAND test-katakanamode)
endif()
