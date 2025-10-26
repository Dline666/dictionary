cmake_minimum_required(VERSION 3.10)
project(DictClient)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译标志
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# 包含src目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# 添加可执行文件 - 指向src目录下的文件
add_executable(dict_client
    src/main.cpp
    src/client.cpp
    src/network.cpp
)

# 链接必要的库
target_link_libraries(dict_client pthread)