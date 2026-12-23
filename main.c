/* Questão 5 (Prova Lista 03): simulação do decisor D* na BitDogLab.
 *
 * D* recebe duas máquinas de Turing, M (reconhece L) e N (reconhece o complemento de L),
 * e decide L intercalando os movimentos das duas, sem prazo nenhum: para no primeiro
 * sinal que aparecer (M aceita, M para, N aceita ou N para).
 *
 * Tudo roda num laço só, sem FreeRTOS:
 *  - botões e joystick viram eventos (entradas.c);
 *  - a aplicação decide o que cada evento faz e quando D* dá o próximo passo (aplicacao.c);
 *  - o LVGL redesenha só o que mudou na tela ST7789 (portaLvgl.c, telas.c);
 *  - o buzzer, a matriz de LEDs e o LED RGB acompanham cada movimento;
 *  - a USB (monitor serial) mostra as configurações (α, q, β) para copiar no caderno.
 */

#include <stdio.h>

#include "pico/stdlib.h"

#include "aplicacao.h"
#include "buzzer.h"
#include "entradas.h"
#include "fontes.h"
#include "ledRgb.h"
#include "matrizLeds.h"
#include "portaLvgl.h"
#include "telas.h"

/* Pausa de cada volta do laço: curta, para os botões e a tela responderem rápido */
static const uint32_t pausaLacoMs = 2;

int main(void)
{
    stdio_init_all();
    printf("VAR de Turing: simulador da Questão 5 na BitDogLab\n");

    inicializarEntradas();
    inicializarBuzzer();
    inicializarLedRgb();
    inicializarMatrizLeds();
    inicializarPortaLvgl();
    criarFontes();
    criarTelas();
    iniciarAplicacao();

    for (;;) {
        tratarEventoEntrada(lerEventoEntrada());
        avancarSimulacao();
        atualizarBuzzer();
        atualizarLvgl();
        sleep_ms(pausaLacoMs);
    }
}
