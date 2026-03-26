macro(SETUP_X11_NONE_WORKAROUND targetName)
    set(${targetName}_X11_UNDEFINE_NONE_HEADER "${CMAKE_BINARY_DIR}/generated/${targetName}X11UndefineNone.h")

    file(GENERATE OUTPUT "${${targetName}_X11_UNDEFINE_NONE_HEADER}" CONTENT
    "#pragma once
    #if defined(${targetName}_PLATFORM_X11)
    #include <X11/X.h>
    // https://searchfox.org/mozilla-central/source/gfx/src/X11UndefineNone.h
    #ifdef None
    #  undef None
    #  define X11None 0L
    #  ifdef RevertToNone
    #    undef RevertToNone
    #    define RevertToNone (int)X11None
    #  endif
    #endif
    #endif
    ")

    target_compile_options(${targetName} PUBLIC "$<$<COMPILE_LANGUAGE:C,CXX>:-include${${targetName}_X11_UNDEFINE_NONE_HEADER}>")
endmacro()

macro(DEFINE_PLATFORM targetName)
    if(WIN32)
        message(STATUS "Windows session detected")
        target_compile_definitions(${targetName} PRIVATE NOMINMAX)
        target_compile_definitions(${targetName} PRIVATE WIN32_LEAN_AND_MEAN)
        target_compile_definitions(${targetName} PUBLIC ${targetName}_PLATFORM_WINDOWS)
        set(USE_WINDOWS TRUE)
    elseif(APPLE)
        message(STATUS "Apple/macOS session detected")
        target_compile_definitions(${targetName} PUBLIC ${targetName}_PLATFORM_APPLE)
        set(USE_APPLE TRUE)
    elseif(UNIX)
        if(DEFINED ENV{WAYLAND_DISPLAY})
            message(STATUS "Wayland session detected")
            target_compile_definitions(${targetName} PUBLIC ${targetName}_PLATFORM_WAYLAND)
            set(USE_WAYLAND TRUE)
        else()
            message(STATUS "X11 session detected")
            target_compile_definitions(${targetName} PUBLIC ${targetName}_PLATFORM_X11)
            set(USE_X11 TRUE)
            SETUP_X11_NONE_WORKAROUND(${targetName})
        endif()
    endif()
endmacro()

macro(SETUP_GROUPS src_files)
    foreach(FILE ${src_files})
        get_filename_component(PARENT_DIR "${FILE}" PATH)

        set(GROUP "${PARENT_DIR}")
        string(REPLACE "." "\\" GROUP "${GROUP}")

        source_group("${GROUP}" FILES "${FILE}")
    endforeach()
endmacro()

macro(SETUP_TARGET_DEFAULTS targetName)
    set_property(TARGET ${targetName} PROPERTY CXX_STANDARD 26)
    set_property(TARGET ${targetName} PROPERTY CXX_STANDARD_REQUIRED ON)

    if(MSVC)
        set_property(TARGET ${targetName} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
    endif()
endmacro()

macro(CREATE_PROJECT name)
    set(PROJECT_NAME ${name})
    project(${PROJECT_NAME} CXX)

    file(GLOB_RECURSE SRC_FILES LIST_DIRECTORIES false src/*.c??)
    file(GLOB_RECURSE HEADER_FILES LIST_DIRECTORIES false src/*.h*)

    message(STATUS "SRC_FILES: ${SRC_FILES}")
    message(STATUS "HEADER_FILES: ${HEADER_FILES}")

    add_executable(${PROJECT_NAME} ${SRC_FILES} ${HEADER_FILES})
    set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")

    SETUP_GROUPS("${SRC_FILES}")
    SETUP_GROUPS("${HEADER_FILES}")

    SETUP_TARGET_DEFAULTS(${PROJECT_NAME})
    DEFINE_PLATFORM(${PROJECT_NAME})
endmacro()