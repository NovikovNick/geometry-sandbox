set(ALGORITHM_NAME trackball)
set(APP_NAME ${PROJECT_NAME}-${ALGORITHM_NAME})

if(EMSCRIPTEN)

    add_executable(${APP_NAME} src/web_endpoint.cpp src/trackball_sample.cpp)

    set_target_properties(${APP_NAME} PROPERTIES SUFFIX ".html")
    target_link_options(${APP_NAME} PUBLIC
        -O3
        --preload-file resources
        -sUSE_GLFW=3
        -sALLOW_MEMORY_GROWTH=1
        -lembind
        --shell-file "${CMAKE_SOURCE_DIR}/samples/templates/algorithm/shell.html"
    )

    set(DEMO_DIR ${PROJECT_SOURCE_DIR}/docs/html/demo)

    add_custom_command(
        TARGET ${APP_NAME} PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}/resources
    )

    add_custom_command(
        TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${DEMO_DIR}/${ALGORITHM_NAME}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/samples/templates/root ${DEMO_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.js ${DEMO_DIR}/${ALGORITHM_NAME}/${APP_NAME}.js
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.wasm ${DEMO_DIR}/${ALGORITHM_NAME}/${APP_NAME}.wasm
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.data ${DEMO_DIR}/${ALGORITHM_NAME}/${APP_NAME}.data
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.html ${DEMO_DIR}/${ALGORITHM_NAME}/index.html
    )

else()

    add_executable(${APP_NAME} src/desktop_endpoint.cpp src/trackball_sample.cpp)

endif()

target_link_libraries(${APP_NAME} PUBLIC ${PROJECT_NAME}-core)
target_include_directories(${APP_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
