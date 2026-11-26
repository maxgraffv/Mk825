add_executable(builtin_ex builtin.cpp)
target_link_libraries(builtin_ex PRIVATE mk825)

add_executable(images_ex images.cpp)
target_link_libraries(images_ex PRIVATE mk825)