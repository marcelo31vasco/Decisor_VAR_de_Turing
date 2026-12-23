#ifndef PINOS_H
#define PINOS_H

/* Mapa de pinos da BitDogLab usados na simulação da questão 5.
 * A tela é a mesma do Curumim AI: IPS 240x320 (ST7789) no conector de expansão,
 * com a mesma ligação do Desafio 18. */

#include "pico/stdlib.h"
#include "hardware/spi.h"

/* Tela ST7789 (SPI0) */
#define portaSpiTela spi0
static const uint pinoTelaClock     = 18;  /* SCL do módulo = SCK */
static const uint pinoTelaDados     = 19;  /* SDA do módulo = MOSI */
static const uint pinoTelaSelecao   = 17;  /* CS */
static const uint pinoTelaComando   = 4;   /* DC */
static const uint pinoTelaReset     = 20;  /* RES */
static const uint pinoTelaLuzFundo  = 9;   /* BLK */

/* Botões (ativos em nível baixo) */
static const uint pinoBotaoA = 5;
static const uint pinoBotaoB = 6;

/* Joystick: dois potenciômetros no ADC e um botão (ativo em nível baixo) */
static const uint pinoJoystickX     = 27;  /* VRx */
static const uint pinoJoystickY     = 26;  /* VRy */
static const uint pinoBotaoJoystick = 22;  /* SW */
static const uint canalAdcJoystickX = 1;   /* GPIO27 = ADC1 */
static const uint canalAdcJoystickY = 0;   /* GPIO26 = ADC0 */

/* Som: buzzer A da BitDogLab (passivo, tocado por PWM) */
static const uint pinoBuzzer = 21;

/* LED RGB */
static const uint pinoLedVerde    = 11;
static const uint pinoLedAzul     = 12;
static const uint pinoLedVermelho = 13;

/* Matriz 5x5 de LEDs WS2812 */
static const uint pinoMatrizLeds = 7;

#endif /* PINOS_H */
