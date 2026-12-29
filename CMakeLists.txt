cmake_minimum_required(VERSION 3.30)

project(lim LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith -Wcast-align -Wstrict-prototypes -Wstrict-overflow=5 -Wwrite-strings -Waggregate-return -Wcast-qual -Wconversion -Wunreachable-code)

find_package(LLVM REQUIRED CONFIG)
add_executable(${PROJECT_NAME} cpp/main.cpp)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)
target_include_directories(${PROJECT_NAME} PRIVATE ${LLVM_INCLUDE_DIRS})
target_compile_definitions(${PROJECT_NAME} PRIVATE ${LLVM_DEFINITIONS})


#add_subdirectory(src/analysis)
#add_subdirectory(src/general)
#add_subdirectory(src/lexer)
#add_subdirectory(src/parser)
#add_subdirectory(src/diagnostics)
#add_subdirectory(src/generator)
#add_subdirectory(src/include)
#add_subdirectory(src/cfg)
#add_subdirectory(src/tester)

#target_link_libraries(${PROJECT_NAME} PRIVATE LLVM generator analysis gen lexer parser diagnostics cfg include tester)

add_subdirectory(cpp/include)
add_subdirectory(cpp/lexer)
add_subdirectory(cpp/parser)
add_subdirectory(cpp/diagnostic)

target_link_libraries(${PROJECT_NAME} PRIVATE LLVM lexer parser include diagnostics)
