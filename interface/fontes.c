#include "fontes.h"

/* Gerado por ferramentas/converterFonte.py a partir de libs/lvgl/scripts/built_in_font/Montserrat-Medium.ttf */
extern const uint8_t fonteMontserratTtf[];
extern const uint32_t tamanhoFonteMontserratTtf;

/* Gerado por ferramentas/gerarFonteSimbolos.py (recorte da DejaVu Sans) */
extern const uint8_t fonteSimbolosTtf[];
extern const uint32_t tamanhoFonteSimbolosTtf;

static const int32_t tamanhoFonteDica    = 14;
static const int32_t tamanhoFonteTexto   = 16;
static const int32_t tamanhoFonteTitulo  = 18;
static const int32_t tamanhoFontePalavra = 28;

lv_font_t *fonteDica;
lv_font_t *fonteTexto;
lv_font_t *fonteTitulo;
lv_font_t *fontePalavra;

/* Montserrat no tamanho pedido, com a cadeia de fontes reserva:
 * Montserrat -> Simbolos Q5 -> fonte embutida do LVGL */
static lv_font_t *criarFonte(int32_t tamanho, const lv_font_t *fonteEmbutida)
{
    lv_font_t *simbolos = lv_tiny_ttf_create_data(fonteSimbolosTtf, tamanhoFonteSimbolosTtf, tamanho);
    simbolos->fallback = fonteEmbutida;

    lv_font_t *fonte = lv_tiny_ttf_create_data(fonteMontserratTtf, tamanhoFonteMontserratTtf, tamanho);
    fonte->fallback = simbolos;
    return fonte;
}

void criarFontes(void)
{
    fonteDica = criarFonte(tamanhoFonteDica, &lv_font_montserrat_14);
    fonteTexto = criarFonte(tamanhoFonteTexto, &lv_font_montserrat_14);
    fonteTitulo = criarFonte(tamanhoFonteTitulo, &lv_font_montserrat_14);
    fontePalavra = criarFonte(tamanhoFontePalavra, &lv_font_montserrat_28);
}
