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
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")
set(PICO_STACK_SIZE 0x1000)

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(Decisor_VAR_deTuring C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

configure_file(
        ${CMAKE_BINARY_DIR}/pico-sdk/src/rp2_common/pico_standard_link/pico_flash_region.ld
        ${CMAKE_BINARY_DIR}/pico_flash_region.ld
        COPYONLY
)

include(FetchContent)
FetchContent_Declare(
        lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG v9.2.2
        GIT_SHALLOW TRUE
)
set(LV_CONF_PATH ${CMAKE_CURRENT_LIST_DIR}/lv_conf.h CACHE STRING "" FORCE)
FetchContent_MakeAvailable(lvgl)

# Add executable. Default name is the project name, version 0.1

add_executable(Decisor_VAR_deTuring
        main.c
        aplicacao.c
        nucleo/decisor.c
        nucleo/procedimentos.c
        nucleo/maquinaTuring.c
        exemplos/exemploComecaComZero.c
        exemplos/exemploComprimentoPar.c
        exemplos/exemploZerosEUns.c
        exemplos/listaExemplos.c
        hardware/buzzer.c
        hardware/displayST7789.c
        hardware/entradas.c
        hardware/ledRgb.c
        hardware/matrizLeds.c
        hardware/portaLvgl.c
        interface/fonteMontserrat.c
        interface/fonteSimbolos.c
        interface/fontes.c
        interface/telas.c
)

pico_set_program_name(Decisor_VAR_deTuring "Decisor_VAR_deTuring")
pico_set_program_version(Decisor_VAR_deTuring "0.1")

# Generate PIO header
pico_generate_pio_header(Decisor_VAR_deTuring
        ${CMAKE_CURRENT_LIST_DIR}/hardware/ledsWs2812.pio
)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Decisor_VAR_deTuring 1)
pico_enable_stdio_usb(Decisor_VAR_deTuring 1)

# Add the standard library to the build
target_link_libraries(Decisor_VAR_deTuring
        pico_stdlib
        lvgl)

# Add the standard include files to the build
target_include_directories(Decisor_VAR_deTuring PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/nucleo
        ${CMAKE_CURRENT_LIST_DIR}/exemplos
        ${CMAKE_CURRENT_LIST_DIR}/hardware
        ${CMAKE_CURRENT_LIST_DIR}/interface
)

# Add any user requested libraries
target_link_libraries(Decisor_VAR_deTuring
        hardware_spi
        hardware_i2c
        hardware_dma
        hardware_pio
        hardware_pwm
        hardware_adc
        pico_cyw43_arch_lwip_poll
        )

pico_add_extra_outputs(Decisor_VAR_deTuring)

