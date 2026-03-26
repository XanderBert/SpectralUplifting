cmake_minimum_required(VERSION 4.1)

if(APPLE)
	set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)
	set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build for both Apple Silicon and Intel" FORCE)
endif()

project(SpectralUplifting CXX)

include(cmake/macros.cmake)
include(cmake/deps.cmake)

CREATE_PROJECT(SpectralUplifting)
require_glm(SpectralUplifting)
require_gui(SpectralUplifting)