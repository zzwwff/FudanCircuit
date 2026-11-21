cmake_minimum_required(VERSION 3.21)

project(FudanCircuit VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network)
qt_standard_project_setup()

# ---------------------------------------------------------------------------
# 核心库：不依赖 Qt，可单独做单元测试
# ---------------------------------------------------------------------------
add_library(fcCore STATIC
    src/core/Point.h
    src/core/CoreTypes.h
    src/core/SymbolLibrary.h
    src/core/SymbolLibrary.cpp
    src/core/SchematicDocument.h
    src/core/SchematicDocument.cpp
)

target_include_directories(fcCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# 应用程序
# ---------------------------------------------------------------------------
qt_add_executable(FudanCircuit WIN32
    src/main.cpp
    src/app/EditorTool.h
    src/app/MainWindow.h
    src/app/MainWindow.cpp
    src/app/SchematicView.h
    src/app/SchematicView.cpp
    src/app/CanvasItems.h
    src/app/CanvasItems.cpp
    src/app/DevicePalette.h
    src/app/DevicePalette.cpp
    src/app/PropertyPanel.h
    src/app/PropertyPanel.cpp
    src/app/AgentPanel.h
    src/app/AgentPanel.cpp
    src/app/DeepSeekClient.h
    src/app/DeepSeekClient.cpp
    src/app/AgentSettingsDialog.h
    src/app/AgentSettingsDialog.cpp
)

target_link_libraries(FudanCircuit PRIVATE fcCore Qt6::Widgets Qt6::Network)

if (MSVC)
    target_compile_options(fcCore PRIVATE /utf-8 /W4)
    target_compile_options(FudanCircuit PRIVATE /utf-8 /W4)
endif()
