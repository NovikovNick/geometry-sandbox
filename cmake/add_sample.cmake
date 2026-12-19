function(configure_web_demo NAME)
    set_target_properties(${NAME} PROPERTIES SUFFIX ".html")

    target_link_options(${NAME} PRIVATE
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
        TARGET ${NAME} PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}/resources
    )

    if(NOT DEFINED GSAND_DEMO_DIR OR GSAND_DEMO_DIR STREQUAL "")
        message(FATAL_ERROR
            "GSAND_DEMO_DIR is not set. "
            "Pass it using -DGSAND_DEMO_DIR=/path/to/demo"
        )
    endif()

    add_custom_command(
        TARGET ${NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${GSAND_DEMO_DIR}/${NAME}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/samples/templates/root ${GSAND_DEMO_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${NAME}.js ${GSAND_DEMO_DIR}/${NAME}/${NAME}.js
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${NAME}.wasm ${GSAND_DEMO_DIR}/${NAME}/${NAME}.wasm
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${NAME}.data ${GSAND_DEMO_DIR}/${NAME}/${NAME}.data
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${NAME}.html ${GSAND_DEMO_DIR}/${NAME}/index.html
    )
endfunction()


function(add_sample NAME)
    add_executable(${NAME} src/sample.cpp ${ARGN})

    if(EMSCRIPTEN)

        target_link_libraries(${NAME} PRIVATE ${PROJECT_NAME}-core-web)

        configure_web_demo(${NAME})

    else()

        target_link_libraries(${NAME} PRIVATE ${PROJECT_NAME}-core-desktop)

    endif()

    target_include_directories(${NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/samples/templates
    )
endfunction()
