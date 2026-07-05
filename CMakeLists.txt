cmake_minimum_required(VERSION 3.22)

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
set(CMAKE_PROJECT_NAME nucleo_cmsis_tutorial)
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # System sources paths
    Startup/startup_stm32f401retx.s
    # Src/sys/syscalls.c
    # Src/sys/sysmem.c
    Src/main.c

    # Hardware
    Src/hardware/config/fpu_config.c
    Src/hardware/config/sys_clock_config.c
    Src/hardware/config/sys_tick_config.c
    Src/hardware/config/rcc_periph_clocks.c
    Src/hardware/usart/usart.c
    Src/hardware/usart/usart_dma_rx.c
    Src/hardware/usart/usart_dma_tx.c
    Src/hardware/gpio/gpio.c
    Src/hardware/tim/tim.c
    Src/hardware/adc/adc.c
    Src/hardware/adc/adc_dma.c
    Src/hardware/wdg/iwdg.c
    Src/hardware/spi/spi.c
    Src/hardware/i2c/i2c.c
    # Drivers
    Src/drivers/OLED.c
    Src/drivers/LCD.c
    Src/drivers/TFT.c
    # App
    Src/app/led/board_led.c
    Src/app/pot/pot.c
    Src/app/joystick/joystick.c
    Src/app/servo/servo.c
    Src/app/freqmeter/freqmeter.c
    Src/app/shell/shell.c
    Src/app/rgb/rgb.c

    Src/btn/IRQ_Handlers.c
    Src/btn/board_btn.c
    Src/btn/pc0_btn.c
    Src/btn/btn_debounce_tim.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Inc
    Src
    # Hardware
    Src/hardware/config
    Src/hardware/usart
    Src/hardware/gpio
    Src/hardware/tim
    Src/hardware/adc
    Src/hardware/spi
    Src/hardware/i2c
    Src/hardware/screens
    Src/hardware/wdg
    # Drivers
    Src/drivers/
    # App
    Src/app/led
    Src/app/pot
    Src/app/joystick
    Src/app/servo
    Src/app/freqmeter
    Src/app/shell
    Src/app/rgb

    Src/btn
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    STM32
    STM32F4
    STM32F401xE
    STM32F401RETx
    $<$<CONFIG:Debug>:DEBUG>
)

# ASM: как в toolchain, либо:
set_source_files_properties(Startup/startup_stm32f401retx.s PROPERTIES LANGUAGE ASM)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME} m)

# Add the map file to the list of files to be removed with 'clean' target
set_target_properties(${CMAKE_PROJECT_NAME} PROPERTIES ADDITIONAL_CLEAN_FILES ${CMAKE_PROJECT_NAME}.map)
