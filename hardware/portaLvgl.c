#include "portaLvgl.h"
#include "displayST7789.h"

#include "lvgl.h"
#include "pico/stdlib.h"

/* Desenho parcial: 20 linhas por vez, dois buffers (9,6 KB cada), como no Curumim AI */
enum { linhasPorBuffer = 20 };
static uint8_t bufferDesenho1[larguraTela * linhasPorBuffer * 2];
static uint8_t bufferDesenho2[larguraTela * linhasPorBuffer * 2];

static uint32_t obterMilissegundos(void)
{
    return to_ms_since_boot(get_absolute_time());
}

static void enviarParaTela(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    const uint32_t quantidadePixels = lv_area_get_size(area);
    /* O LVGL guarda RGB565 com o byte baixo primeiro; o ST7789 espera o alto primeiro */
    lv_draw_sw_rgb565_swap(pixels, quantidadePixels);
    enviarAreaDisplay((uint16_t)area->x1, (uint16_t)area->y1, (uint16_t)area->x2, (uint16_t)area->y2,
                      pixels, quantidadePixels * 2);
    lv_display_flush_ready(display);
}

void inicializarPortaLvgl(void)
{
    inicializarDisplay();

    lv_init();
    lv_tick_set_cb(obterMilissegundos);

    lv_display_t *display = lv_display_create(larguraTela, alturaTela);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(display, enviarParaTela);
    lv_display_set_buffers(display, bufferDesenho1, bufferDesenho2,
                           sizeof(bufferDesenho1), LV_DISPLAY_RENDER_MODE_PARTIAL);
}

void atualizarLvgl(void)
{
    lv_timer_handler();
}
