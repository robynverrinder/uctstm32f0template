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
set(CMAKE_PROJECT_NAME uctstm32template)

# Include toolchain file
include("cmake/gcc-arm-none-eabi.cmake")

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Optimisation and debug information for each preset. These replace CMake's
# own defaults, which would add -O3 to Release.
#   Debug:          -O0 -g3  stepping follows your code line by line
#   Release:        -Os -g0  smallest code, nothing to debug
#   RelWithDebInfo: -Os -g3  release code you can still step through
#   MinSizeRel:     -Os -g0
set(CMAKE_C_FLAGS_DEBUG            "-O0 -g3")
set(CMAKE_C_FLAGS_RELEASE          "-Os -g0")
set(CMAKE_C_FLAGS_RELWITHDEBINFO   "-Os -g3")
set(CMAKE_C_FLAGS_MINSIZEREL       "-Os -g0")
set(CMAKE_ASM_FLAGS_DEBUG          "-g3")
set(CMAKE_ASM_FLAGS_RELEASE        "")
set(CMAKE_ASM_FLAGS_RELWITHDEBINFO "-g3")
set(CMAKE_ASM_FLAGS_MINSIZEREL     "")

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable. Add each new .c file in Src/ here.
# (main.c and ST's start-up files are listed in cmake/stm32cubemx, which
# STM32CubeMX regenerates, so our own modules are kept out of it.)
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Src/clock_config.c
    Src/lcd_ll.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

# Treat ST's driver headers as system headers, so -Wextra does not report
# warnings inside them: a clean build of your code then shows no warnings.
set_property(TARGET stm32cubemx APPEND PROPERTY INTERFACE_SYSTEM_INCLUDE_DIRECTORIES
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/stm32cubemx/../../Drivers/STM32F0xx_HAL_Driver/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/stm32cubemx/../../Drivers/CMSIS/Device/ST/STM32F0xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/stm32cubemx/../../Drivers/CMSIS/Include
)
