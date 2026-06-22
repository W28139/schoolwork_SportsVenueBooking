cmake_minimum_required(VERSION 3.0)
project(SportsVenueBooking)

# 1. 设置 C++ 标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 2. 设置编译选项（显示警告，生成调试信息）
set(CMAKE_CXX_FLAGS "-g -Wall")

# 3. 设置可执行文件输出路径到 bin 目录
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

# 4. 定义包含目录
# PROJECT_SOURCE_DIR 是指 CMakeLists.txt 所在的根目录
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${PROJECT_SOURCE_DIR}/include/db)
include_directories(${PROJECT_SOURCE_DIR}/include/model)
include_directories(${PROJECT_SOURCE_DIR}/src)
include_directories(${PROJECT_SOURCE_DIR}/src/thirdparty)

# 5. 扫描所有的源代码文件 (.cc)
# 使用 GLOB_RECURSE 可以自动获取 src 及其子目录下所有的源代码
file(GLOB_RECURSE SRC_FILES 
    ${PROJECT_SOURCE_DIR}/src/*.cc
)

# 6. 查找依赖库（MySQL, Muduo, Redis, Pthread）
# 注意：确保你的 Linux 环境已经安装了 libmysqlclient-dev 和 libhiredis-dev

# 7. 生成可执行程序
add_executable(VenueServerApp ${SRC_FILES})

# 8. 链接库文件
# muduo_net, muduo_base: Muduo 网络库
# mysqlclient: MySQL C 接口库
# hiredis: Redis 客户端库 (如果你用了它)
# pthread: Linux 线程库
target_link_libraries(VenueServerApp
    muduo_net
    muduo_base
    mysqlclient
    hiredis
    pthread
)

# 9. 打印提示信息（可选）
message(STATUS "Source files: ${SRC_FILES}")