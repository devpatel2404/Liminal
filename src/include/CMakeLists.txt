add_subdirectory(./fp_sys)

add_library(include limits.c ast.c token.c $<TARGET_OBJECTS:float> $<TARGET_OBJECTS:float>)
