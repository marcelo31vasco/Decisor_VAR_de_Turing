#ifndef FONTES_H
#define FONTES_H

#include "lvgl.h"

/* Montserrat com acentos do português (e q₀, q₁... com índice), desenhada na placa pelo
 * Tiny TTF a partir do TTF gravado na flash, como no Curumim AI.
 *
 * Quando falta uma letra, o LVGL procura na fonte reserva (fallback), nesta ordem:
 *   Montserrat  ->  "Simbolos Q5" (ε, δ, ∈, ∉, ⊢, ⁿ)  ->  fonte embutida do LVGL (setas, ✓, pausa...) */
extern lv_font_t *fonteDica;     /* 14 px: dicas dos botões e textos pequenos */
extern lv_font_t *fonteTexto;    /* 16 px: textos de apoio */
extern lv_font_t *fonteTitulo;   /* 18 px: títulos e nomes dos estados */
extern lv_font_t *fontePalavra;  /* 28 px: a palavra w que está sendo montada */

/* Fontes embutidas do LVGL (só ASCII e símbolos), mais rápidas: células da fita e resposta */
#define fonteCelula   (&lv_font_montserrat_22)
#define fonteResposta (&lv_font_montserrat_28)

void criarFontes(void);

#endif /* FONTES_H */
