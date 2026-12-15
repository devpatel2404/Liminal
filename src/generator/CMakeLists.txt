add_library(generator generation.cpp codegen_expressions.cpp codegen_statements.cpp codegen_utils.cpp)

llvm_map_components_to_libnames(LLVM_LIBS core support irreader)

target_include_directories(generator PRIVATE ${LLVM_INCLUDE_DIRS})
target_compile_definitions(generator PRIVATE ${LLVM_DEFINITIONS})
target_link_libraries(generator PRIVATE ${LLVM_LIBS})
