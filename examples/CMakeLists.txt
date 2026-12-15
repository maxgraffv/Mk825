add_executable(builtin_ex builtin.cpp)
target_link_libraries(builtin_ex PRIVATE mk825)

add_executable(images_ex images.cpp)
target_link_libraries(images_ex PRIVATE mk825)

add_executable(metal_ex metal.cpp)
target_link_libraries(metal_ex PRIVATE mk825)

add_executable(matmul_ex matmul.cpp)
target_link_libraries(matmul_ex PRIVATE mk825)