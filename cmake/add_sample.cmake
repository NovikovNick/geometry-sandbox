function(configure_web_demo NAME)
    set(APP_NAME "${PROJECT_NAME}-${NAME}")

    set_target_properties(${APP_NAME} PROPERTIES SUFFIX ".html")

    target_link_options(${APP_NAME} PRIVATE
        -O3
        --preload-file resources
        -sUSE_GLFW=3
        -sMIN_WEBGL_VERSION=2 
        -sMAX_WEBGL_VERSION=2 
        -sFULL_ES2=1 
        -sALLOW_MEMORY_GROWTH=1
        -lembind
        --shell-file "${PROJECT_SOURCE_DIR}/samples/templates/algorithm/shell.html"
    )

    # Workaround CI builds that do not preload resources into the web build.
    add_custom_command(
        TARGET ${APP_NAME} PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}/resources
    )

    if(NOT DEFINED GSAND_DEMO_DIR OR GSAND_DEMO_DIR STREQUAL "")
        message(FATAL_ERROR
            "GSAND_DEMO_DIR is not set. "
            "Pass it using -DGSAND_DEMO_DIR=/path/to/demo"
        )
    endif()

    add_custom_command(
        TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${GSAND_DEMO_DIR}/${NAME}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/samples/templates/root ${GSAND_DEMO_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.js ${GSAND_DEMO_DIR}/${NAME}/${APP_NAME}.js
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.wasm ${GSAND_DEMO_DIR}/${NAME}/${APP_NAME}.wasm
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.data ${GSAND_DEMO_DIR}/${NAME}/${APP_NAME}.data
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.html ${GSAND_DEMO_DIR}/${NAME}/index.html
    )
endfunction()


function(add_sample NAME)
    set(APP_NAME "${PROJECT_NAME}-${NAME}")

    add_executable(${APP_NAME} src/sample.cpp ${ARGN})

    if(EMSCRIPTEN)

        target_link_libraries(${APP_NAME} PRIVATE ${PROJECT_NAME}-core-web)

        configure_web_demo(${NAME})

    else()

        target_link_libraries(${APP_NAME} PRIVATE ${PROJECT_NAME}-core-desktop)

    endif()

    target_include_directories(${APP_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/samples/templates
    )
endfunction()
