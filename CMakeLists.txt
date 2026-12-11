cmake_minimum_required(VERSION 3.21)
# The version lives in the VERSION file; changing it on main publishes a release.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" SCRINT_VERSION_FILE LIMIT_COUNT 1)
set(SCRINT_VERSION "${SCRINT_VERSION_FILE}" CACHE STRING "App version (defaults to the VERSION file)")
# project() takes numbers only; a tag like v1.0.0-rc1 keeps its suffix in the app's version string.
string(REGEX MATCH "^[0-9]+(\\.[0-9]+)*" SCRINT_VERSION_NUMERIC "${SCRINT_VERSION}")
project(scrint VERSION ${SCRINT_VERSION_NUMERIC} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Network Multimedia Test)

include(FetchContent)
set(QT_DEFAULT_MAJOR_VERSION 6 CACHE STRING "" FORCE)
set(QHOTKEY_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(qhotkey
    GIT_REPOSITORY https://github.com/QtCommunity/QHotkey.git
    GIT_TAG 223aa1471a0855957b7247af59637bc003575a50)
FetchContent_MakeAvailable(qhotkey)

# ---- core: pure logic, no platform calls ----
add_library(scrint_core STATIC
    src/core/PathBuilder.cpp
    src/core/AppName.cpp
    src/core/Settings.cpp
    src/core/ScreenImage.cpp
    src/core/CapturePipeline.cpp
    src/core/SelectionModel.cpp
    src/core/Release.cpp
)
target_include_directories(scrint_core PUBLIC src)
target_link_libraries(scrint_core PUBLIC Qt6::Core Qt6::Gui)

# ---- platform: window info, start with OS ----
if(WIN32)
    set(SCRINT_PLATFORM_SRC src/platform/Platform_win.cpp)
elseif(APPLE)
    set(SCRINT_PLATFORM_SRC src/platform/Platform_mac.mm)
    enable_language(OBJCXX)
else()
    find_package(X11)
    if(X11_FOUND)
        set(SCRINT_PLATFORM_SRC src/platform/Platform_x11.cpp)
    else()
        set(SCRINT_PLATFORM_SRC src/platform/Platform_stub.cpp)
    endif()
endif()
add_library(scrint_platform STATIC ${SCRINT_PLATFORM_SRC})
target_link_libraries(scrint_platform PUBLIC scrint_core Qt6::Gui)
if(WIN32)
    target_link_libraries(scrint_platform PRIVATE dwmapi version)
elseif(APPLE)
    target_link_libraries(scrint_platform PRIVATE "-framework AppKit" "-framework CoreGraphics")
elseif(X11_FOUND)
    target_link_libraries(scrint_platform PRIVATE ${X11_LIBRARIES})
    target_include_directories(scrint_platform PRIVATE ${X11_INCLUDE_DIR})
endif()

# ---- app ----
add_executable(scrint WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/App.cpp
    src/ui/SelectionOverlay.cpp
    src/ui/SelectionToolbar.cpp
    src/ui/SettingsDialog.cpp
    src/ui/Notifier.cpp
    src/ui/Icons.cpp
    src/Updater.cpp
    resources/scrint.qrc
)
target_link_libraries(scrint PRIVATE scrint_core scrint_platform
    Qt6::Widgets Qt6::Network Qt6::Multimedia QHotkey::QHotkey)
target_compile_definitions(scrint PRIVATE SCRINT_VERSION="${SCRINT_VERSION}")
set_target_properties(scrint PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME Scrint
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.safturento.scrint)

# ---- tests ----
include(CTest)
function(scrint_add_test name)
    add_executable(tst_${name} tests/tst_${name}.cpp ${ARGN})
    target_link_libraries(tst_${name} PRIVATE scrint_core Qt6::Test)
    add_test(NAME ${name} COMMAND tst_${name})
endfunction()
if(BUILD_TESTING)
    scrint_add_test(smoke)
    scrint_add_test(pathbuilder)
    scrint_add_test(appname)
    scrint_add_test(settings)
    scrint_add_test(screenimage)
    scrint_add_test(pipeline)
    scrint_add_test(selection)
    scrint_add_test(platformmath)
    scrint_add_test(release)
endif()
