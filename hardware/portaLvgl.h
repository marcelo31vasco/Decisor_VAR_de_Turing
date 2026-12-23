#ifndef PORTA_LVGL_H
#define PORTA_LVGL_H

/* Liga o LVGL à tela ST7789: cria o display, os buffers de desenho e a base de tempo.
 * É a porta do Curumim AI sem o FreeRTOS: aqui o laço principal chama atualizarLvgl(). */
void inicializarPortaLvgl(void);

/* Deixa o LVGL redesenhar o que mudou (chamar no laço principal) */
void atualizarLvgl(void);

#endif /* PORTA_LVGL_H */
