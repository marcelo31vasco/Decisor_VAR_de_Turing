#ifndef DISPLAY_ST7789_H
#define DISPLAY_ST7789_H

#include <stddef.h>
#include <stdint.h>

/* Tela em pé (retrato): 240 de largura por 320 de altura */
enum {
    larguraTela = 240,
    alturaTela  = 320
};

/* Liga a SPI, reseta e configura o controlador ST7789 */
void inicializarDisplay(void);

/* Envia pixels RGB565 (byte alto primeiro) para o retângulo (x1,y1)-(x2,y2), limites inclusos */
void enviarAreaDisplay(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                       const uint8_t *pixels, size_t quantidadeBytes);

#endif /* DISPLAY_ST7789_H */
