add_executable(Game src/main.cpp)

set_target_properties(Game PROPERTIES OUTPUT_NAME "Knightfall")

target_link_libraries(Game PRIVATE Knightfall::Engine)
