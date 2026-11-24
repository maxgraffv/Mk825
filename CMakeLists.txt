cmake_minimum_required(VERSION 3.16)
project(proj LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(mk825 STATIC 
    mk825/modules/Cameras/BuiltIn.mm
)

target_include_directories(mk825 PUBLIC mk825 mk825/modules)
target_compile_options(mk825 PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
target_link_libraries( mk825 PUBLIC
    "-framework AVFoundation"
    "-framework CoreMedia"
    "-framework CoreVideo"
    "-framework Foundation"
)


add_subdirectory(examples)
