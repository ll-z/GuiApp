cmake_minimum_required(VERSION 3.20)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(_VCPKG_TOOLCHAIN "D:/soft/lib/vcpkg/scripts/buildsystems/vcpkg.cmake")
    if(EXISTS "${_VCPKG_TOOLCHAIN}")
        set(CMAKE_TOOLCHAIN_FILE "${_VCPKG_TOOLCHAIN}" CACHE STRING "Vcpkg toolchain")
    endif()
endif()

project(MyGuiApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(asio CONFIG REQUIRED)

include(FetchContent)

set(_LOCAL_SLINT_CPP "D:/soft/lib/slint/api/cpp")
if(EXISTS "${_LOCAL_SLINT_CPP}/CMakeLists.txt")
    FetchContent_Declare(slint SOURCE_DIR "${_LOCAL_SLINT_CPP}")
else()
    FetchContent_Declare(
        slint
        GIT_REPOSITORY https://github.com/slint-ui/slint.git
        GIT_TAG v1.16.0
        SOURCE_SUBDIR api/cpp
    )
endif()

FetchContent_MakeAvailable(slint)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(MyGuiApp
    src/main.cpp
    src/network/HttpClient.cpp
    src/editor/GraphController.cpp
    src/runtime/core/BuiltinMetaRegister.cpp
    src/runtime/core/DataValue.cpp
    src/runtime/core/ExecutionContext.cpp
    src/runtime/vm/IgleStackVm.cpp
    src/runtime/vm/IgleVmSelfTest.cpp
    src/runtime/core/GraphNode.cpp
    src/runtime/core/NodeMetadata.cpp
    src/runtime/factory/NodeFactory.cpp
    src/runtime/flow/FlowExecutor.cpp
    src/runtime/flow/FlowGraphRuntime.cpp
    src/runtime/vm/IgleGraphVmRunner.cpp
    src/runtime/vm/IgleAddChainCompiler.cpp
    src/runtime/nodes/AddNode.cpp
    src/runtime/nodes/AndNode.cpp
    src/runtime/nodes/BranchNode.cpp
    src/runtime/nodes/SequenceNode.cpp
    src/runtime/nodes/DelayNode.cpp
    src/runtime/nodes/DivNode.cpp
    src/runtime/nodes/GetVariableNode.cpp
    src/runtime/nodes/HttpNode.cpp
    src/runtime/nodes/LoopNode.cpp
    src/runtime/nodes/MulNode.cpp
    src/runtime/nodes/NotNode.cpp
    src/runtime/nodes/OrNode.cpp
    src/runtime/nodes/PrintNode.cpp
    src/runtime/nodes/SetVariableNode.cpp
    src/runtime/nodes/SubGraphType_meta.cpp
    src/runtime/nodes/SubNode.cpp
    src/utils/JsonHelper.cpp
)

slint_target_sources(MyGuiApp src/ui/main.slint)

target_include_directories(MyGuiApp PRIVATE src)

target_link_libraries(MyGuiApp PRIVATE
    asio::asio
    Slint::Slint
    nlohmann_json::nlohmann_json
)

target_compile_definitions(MyGuiApp PRIVATE ASIO_HAS_CO_AWAIT)
if(MSVC)
    target_compile_options(MyGuiApp PRIVATE /utf-8)
endif()
if(WIN32)
    target_compile_definitions(MyGuiApp PRIVATE _WIN32_WINNT=0x0601)
endif()