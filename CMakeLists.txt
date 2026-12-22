cmake_minimum_required(VERSION 3.16)
project(proj LANGUAGES CXX)

if(APPLE)
    # Objective-C++ is needed only for the AVFoundation camera (BuiltIn.mm)
    enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
)
FetchCOntent_MakeAvailable(stb)

#############
#   Backends
#############
# CUDA_AVAILABLE / METAL_AVAILABLE are always defined as true or false:
# they say whether the backend code is compiled in. Whether a GPU is actually
# present is checked at runtime with BCuda::isAvailable() / BMetal::isAvailable().
include(CheckLanguage)
check_language(CUDA)

set(MK825_CUDA false)
if(CMAKE_CUDA_COMPILER)
    set(CMAKE_CUDA_ARCHITECTURES native)
    set(CMAKE_CUDA_STANDARD 20)
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)
    set(MK825_CUDA true)
endif()

set(MK825_METAL false)
if(APPLE)
    set(MK825_METAL true)
endif()

message(STATUS "mk825: CUDA_AVAILABLE=${MK825_CUDA}, METAL_AVAILABLE=${MK825_METAL}")


add_library(mk825 STATIC
    mk825/modules/Loader/stb_image.cpp
    mk825/modules/UserInterface/Window.cpp
)

target_include_directories(mk825
    PUBLIC mk825 mk825/modules
    PUBLIC ${stb_SOURCE_DIR}
)

target_compile_definitions(mk825 PUBLIC
    CUDA_AVAILABLE=${MK825_CUDA}
    METAL_AVAILABLE=${MK825_METAL}
)

if(MK825_CUDA)
    target_sources(mk825 PRIVATE mk825/modules/Backend/Cuda/BCuda.cu)
    # Static runtime: the program starts without CUDA libraries installed;
    # the driver is loaded at runtime and its absence is just an error code
    target_link_libraries(mk825 PUBLIC CUDA::cudart_static)
endif()

if(APPLE)
    # AVFoundation camera
    target_sources(mk825 PRIVATE mk825/modules/Cameras/BuiltIn.mm)
    target_compile_options(mk825 PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    target_link_libraries(mk825 PUBLIC
        "-framework AVFoundation"
        "-framework CoreMedia"
        "-framework CoreVideo"
        "-framework Foundation"
    )
endif()

if(MK825_METAL)
    # metal-cpp is header-only, not shipped with the SDK
    set(METAL_CPP_DIR "$ENV{HOME}/Metal/metal-cpp" CACHE PATH "Path to metal-cpp headers")
    if(NOT EXISTS "${METAL_CPP_DIR}/Metal/Metal.hpp")
        message(FATAL_ERROR "metal-cpp not found in ${METAL_CPP_DIR}, set -DMETAL_CPP_DIR=<path>")
    endif()
    target_include_directories(mk825 PUBLIC ${METAL_CPP_DIR})

    target_link_libraries(mk825 PUBLIC
        "-framework Foundation"
        "-framework Metal"
        "-framework QuartzCore"
    )
endif()


# Window viewer: a separate process, so only it links Qt
find_package(Qt6 REQUIRED COMPONENTS Gui)
add_executable(mk825_viewer mk825/modules/UserInterface/Viewer.cpp)
target_include_directories(mk825_viewer PRIVATE mk825/modules)
target_link_libraries(mk825_viewer PRIVATE Qt6::Gui)

add_dependencies(mk825 mk825_viewer)
target_compile_definitions(mk825 PRIVATE MK825_VIEWER_PATH="$<TARGET_FILE:mk825_viewer>")


add_subdirectory(examples)
