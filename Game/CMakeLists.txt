add_executable(Game src/main.cpp)

set_target_properties(Game PROPERTIES OUTPUT_NAME "Knightfall")

target_link_libraries(Game PRIVATE Knightfall::Engine)

# Deploy compiled shaders next to the exe so SDL_GetBasePath()/shaders/*.spv resolves.
add_custom_command(TARGET Game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${KF_SHADER_OUT_DIR}"
        "$<TARGET_FILE_DIR:Game>/shaders"
    COMMENT "Deploying shaders to $<TARGET_FILE_DIR:Game>/shaders"
    VERBATIM
)
