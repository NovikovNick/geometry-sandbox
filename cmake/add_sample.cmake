function(configure_web_demo NAME)
    set(APP_NAME "${PROJECT_NAME}-${NAME}")
    set(DEMO_DIR "${PROJECT_SOURCE_DIR}/docs/html/demo")

    # Work around CI builds that do not preload resources into the web build.
    add_custom_command(
        TARGET ${APP_NAME} PRE_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}/resources
    )

    add_custom_command(
        TARGET ${APP_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${DEMO_DIR}/${NAME}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/samples/templates/root ${DEMO_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.js ${DEMO_DIR}/${NAME}/${APP_NAME}.js
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.wasm ${DEMO_DIR}/${NAME}/${APP_NAME}.wasm
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.data ${DEMO_DIR}/${NAME}/${APP_NAME}.data
        COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_BINARY_DIR}/${APP_NAME}.html ${DEMO_DIR}/${NAME}/index.html
    )
endfunction()


function(add_sample NAME)
    set(APP_NAME "${PROJECT_NAME}-${NAME}")

    if(EMSCRIPTEN)
        add_executable(
            ${APP_NAME}
            src/sample.cpp
            ${PROJECT_SOURCE_DIR}/samples/templates/sample.h
            ${PROJECT_SOURCE_DIR}/samples/templates/web_endpoint.cpp
            ${ARGN}
        )

        set_target_properties(${APP_NAME} PROPERTIES
            SUFFIX ".html"
        )

        target_link_options(${APP_NAME} PRIVATE
            -O3
            --preload-file resources
            -sUSE_GLFW=3
            -sALLOW_MEMORY_GROWTH=1
            -lembind
            --shell-file "${PROJECT_SOURCE_DIR}/samples/templates/algorithm/shell.html"
        )

        configure_web_demo(${NAME})

    else()
        add_executable(
            ${APP_NAME}
            src/sample.cpp 
            ${PROJECT_SOURCE_DIR}/samples/templates/sample.h 
            ${PROJECT_SOURCE_DIR}/samples/templates/desktop_endpoint.cpp 
            ${ARGN}
        )
    endif()

    target_link_libraries(${APP_NAME} PRIVATE
        ${PROJECT_NAME}-core
    )

    target_include_directories(${APP_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/samples/templates
    )
endfunction()
