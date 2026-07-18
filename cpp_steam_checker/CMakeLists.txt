cmake_minimum_required(VERSION 3.22)
project(SteamChecker VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt6 setup
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Concurrent
    Charts
    Quick
    QuickWidgets
    Svg
)

# Enable automoc, autouic, autogen
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Compiler warnings
if(MSVC)
    target_compile_options(SteamChecker PRIVATE /W4 /permissive-)
else()
    target_compile_options(SteamChecker PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.cpp
    src/SteamAuth.cpp
    src/SteamChecker.cpp
    src/ProxyManager.cpp
    src/ComboParser.cpp
    src/ConfigManager.cpp
    src/WorkerThread.cpp
    src/DashboardWidget.cpp
    src/AccountsTable.cpp
    src/GameLibraryWidget.cpp
    src/AccountDetailWidget.cpp
    src/ChartsWidget.cpp
    src/SettingsDialog.cpp
    src/StyleSheet.cpp
)

set(HEADERS
    include/SteamAuth.h
    include/SteamChecker.h
    include/ProxyManager.h
    include/ComboParser.h
    include/ConfigManager.h
    include/WorkerThread.h
    include/DashboardWidget.h
    include/AccountsTable.h
    include/GameLibraryWidget.h
    include/AccountDetailWidget.h
    include/ChartsWidget.h
    include/SettingsDialog.h
    include/StyleSheet.h
    include/DataModels.h
)

# Resources
set(RESOURCES resources/resources.qrc)

# Create executable
add_executable(SteamChecker ${SOURCES} ${HEADERS} ${RESOURCES})

target_link_libraries(SteamChecker PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
    Qt6::Charts
    Qt6::Quick
    Qt6::QuickWidgets
    Qt6::Svg
)

# OpenSSL for HTTPS
find_package(OpenSSL REQUIRED)
target_link_libraries(SteamChecker PRIVATE OpenSSL::SSL OpenSSL::Crypto)

# RSA implementation - using Botan or custom
# We'll implement RSA ourselves to avoid extra dependencies
# (or find_package(Botan) if available)

# Install
install(TARGETS SteamChecker DESTINATION bin)

# Build options
option(BUILD_TESTS "Build tests" OFF)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()