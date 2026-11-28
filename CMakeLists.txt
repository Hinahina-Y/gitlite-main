cmake_minimum_required(VERSION 3.10)
project(gitlite LANGUAGES CXX)

# TODO: 请在此处自行完成项目的编译配置。
#
# 要求：
# 1. 在 build/ 中创建一个名称为 gitlite 的可执行目标；
# 2. 将 main.cpp 和所有需要的实现文件加入该目标；
# 3. 自行设置所需的 C++ 标准、头文件目录和编译选项。

# 1. 设置 C++ 标准 (这里以 C++17 为例，可根据需要修改为 11/14/20)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 2. 自动收集 src 目录下的所有 .cpp 源文件，并存入 SRC_FILES 变量
aux_source_directory(${CMAKE_SOURCE_DIR}/src SRC_FILES)

# 3. 创建可执行目标 gitlite，包含 main.cpp 和收集到的所有 src 下的源文件
add_executable(gitlite 
    main.cpp
    ${SRC_FILES}
)

# 4. 设置头文件目录，将 include 文件夹加入搜索路径
target_include_directories(gitlite PRIVATE ${CMAKE_SOURCE_DIR}/include)

# 5. 设置编译选项 (开启常用警告)
target_compile_options(gitlite PRIVATE -Wall -Wextra)

# ==================== ACMOJ 配置（请勿删除）====================
# ACMOJ 的 Git 评测会从仓库根目录读取名为 code 的编译产物。
# 上方必须已经通过 add_executable(gitlite ...) 创建 gitlite 目标。
add_custom_command(
    TARGET gitlite POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:gitlite>"
            "${CMAKE_SOURCE_DIR}/code"
    COMMENT "Copying gitlite executable to ACMOJ artifact: code"
    VERBATIM
)
# ================== ACMOJ 配置结束（请勿删除）==================
