function(require_glm TARGET_NAME)
    include(FetchContent)
    FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm
            GIT_TAG        1.0.1
            SOURCE_DIR     "${CMAKE_BINARY_DIR}/glm-src"
            BINARY_DIR     "${CMAKE_BINARY_DIR}/glm-build"
    )
    FetchContent_MakeAvailable(glm)

    target_link_libraries(${TARGET_NAME} PRIVATE glm::glm)
    target_compile_definitions(${TARGET_NAME} PRIVATE GLM_ENABLE_EXPERIMENTAL)
endfunction()

function(require_gui TARGET_NAME)
    include(FetchContent)

    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
    )
    FetchContent_MakeAvailable(glfw)

    find_package(OpenGL REQUIRED)

    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG        v1.91.8
    )
    FetchContent_MakeAvailable(imgui)

    add_library(imgui_lib STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )
    target_include_directories(imgui_lib PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
    
    if(APPLE)
        target_link_libraries(imgui_lib PUBLIC glfw OpenGL::GL "-framework Cocoa" "-framework IOKit" "-framework CoreFoundation")
    else()
        target_link_libraries(imgui_lib PUBLIC glfw OpenGL::GL)
    endif()

    FetchContent_Declare(
        implot
        GIT_REPOSITORY https://github.com/epezent/implot.git
        GIT_TAG        v0.16
    )
    FetchContent_MakeAvailable(implot)

    add_library(implot_lib STATIC
        ${implot_SOURCE_DIR}/implot.cpp
        ${implot_SOURCE_DIR}/implot_items.cpp
    )
    target_include_directories(implot_lib PUBLIC
        ${implot_SOURCE_DIR}
    )
    target_link_libraries(implot_lib PUBLIC imgui_lib)

    target_link_libraries(${TARGET_NAME} PRIVATE imgui_lib implot_lib)
endfunction()