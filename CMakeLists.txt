cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME Competation)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME}
        bsp/src/bsp_motor.c
        bsp/inc/bsp_motor.h
        bsp/src/bsp_line_tracking.c
        bsp/inc/bsp_line_tracking.h
        bsp/src/bsp_encoder.c
        bsp/inc/bsp_encoder.h
        bsp/src/bsp_vision.c
        bsp/inc/bsp_vision.h
        bsp/src/bsp_plate.c
        bsp/inc/bsp_plate.h
        "bsp/src/#Bluetooth.c"
        "bsp/inc/#Bluetooth.h"
        app/src/app_motor.c
        app/inc/app_motor.h
        app/src/app_mileage.c
        app/inc/app_mileage.h
        app/src/app_align.c
        app/inc/app_align.h
        app/src/app_line_tracking.c
        app/inc/app_line_tracking.h
        app/src/app_grab.c
        app/inc/app_grab.h
        app/src/app_place.c
        app/inc/app_place.h
        app/src/app_avoid.c
        app/inc/app_avoid.h
        app/src/app_race.c
        app/inc/app_race.h)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
