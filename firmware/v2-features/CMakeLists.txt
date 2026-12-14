# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(cbus-2209 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(cbus-2209 
    main.c
    can_pico_2209.c
    can_pico_2209.h
    pt_cornell_rp2040_v1_4.h
    can_parameters.h
    can_driver.h
    can_demo.c
    stepper.c 
    stepper.h
    pt.c
    pt.h
    cbus-2209.c
    cbus-2209.h
    )

pico_set_program_name(cbus-2209 "cbus-2209")
pico_set_program_version(cbus-2209 "0.1")

# Generate PIO header
pico_generate_pio_header(cbus-2209 ${CMAKE_CURRENT_LIST_DIR}/steps.pio)
pico_generate_pio_header(cbus-2209 ${CMAKE_CURRENT_LIST_DIR}/pulse_length.pio)
pico_generate_pio_header(cbus-2209 ${CMAKE_CURRENT_LIST_DIR}/can.pio)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(cbus-2209 1)
pico_enable_stdio_usb(cbus-2209 0)

# Add the standard library to the build
target_link_libraries(cbus-2209
        hardware_dma
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(cbus-2209 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(cbus-2209 
        hardware_pio
        )

pico_add_extra_outputs(cbus-2209)

