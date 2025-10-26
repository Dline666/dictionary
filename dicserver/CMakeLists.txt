# #规定cmake的最小版本号
# cmake_minimum_required(VERSION 2.8)
# #项目名称
# project(dict_server CXX)
# #设置c++标准
# set(CMAKE_CXX_STANDARD 11)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# ###find_package用于查找和加载外部依赖包,这里用来加载sqlite3和线程支持库
# find_package(SQLite3 REQUIRED)
# find_package(Threads REQUIRED)
# #生成可执行文件
# add_executable(server
#     src/main.cpp
#     src/server.cpp
#     src/database_manager.cpp
# )
# # 链接头文件和线程库
# target_include_directories(server PRIVATE ${CMAKE_SOURCE_DIR}/src)
# target_link_libraries(server PRIVATE SQLite::SQLite3 Threads::Threads)


# 规定cmake的最小版本号
cmake_minimum_required(VERSION 3.10)
# 项目名称
project(dict_server CXX)

# 设置c++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置编译标志
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")

# 查找 SQLite3 - 使用更可靠的方法
find_package(PkgConfig REQUIRED)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${SQLITE3_INCLUDE_DIRS}
)

# 生成可执行文件
add_executable(server
    src/main.cpp
    src/server.cpp
    src/database_manager.cpp
)

# 链接库 - 关键修复
target_link_libraries(server 
    ${SQLITE3_LIBRARIES}
    pthread
)