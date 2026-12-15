add_subdirectory(caster)
add_subdirectory(checker)
add_subdirectory(inferencer)
add_subdirectory(resolver)

add_library(analysis semantic.c semantic_utils.c folder.c evaluator.c $<TARGET_OBJECTS:caster> $<TARGET_OBJECTS:checker> $<TARGET_OBJECTS:inferencer> $<TARGET_OBJECTS:resolver>)
