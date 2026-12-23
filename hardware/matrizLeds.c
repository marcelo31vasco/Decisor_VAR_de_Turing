#include "matrizLeds.h"
#include "pinos.h"

#include "hardware/pio.h"
#include "ledsWs2812.pio.h"

enum {
    ladoMatriz     = 5,
    quantidadeLeds = ladoMatriz * ladoMatriz
};

static const float frequenciaWs2812 = 800000.0f;

/* Os WS2812 são muito fortes: brilho baixo cansa menos a vista (0 a 255) */
static const uint8_t brilhoSimboloZero = 20;
static const uint8_t brilhoSimboloUm   = 30;

static PIO pioMatriz = pio0;
static uint maquinaMatriz;
static CorLed coresLeds[quantidadeLeds];

DesenhoMatriz desenhoLetraM  = { "#...#", "##.##", "#.#.#", "#...#", "#...#" };
DesenhoMatriz desenhoLetraN  = { "#...#", "##..#", "#.#.#", "#..##", "#...#" };
DesenhoMatriz desenhoCerto   = { ".....", "....#", "...#.", "#.#..", ".#..." };
DesenhoMatriz desenhoErrado  = { "#...#", ".#.#.", "..#..", ".#.#.", "#...#" };
DesenhoMatriz desenhoPausa   = { ".#.#.", ".#.#.", ".#.#.", ".#.#.", ".#.#." };
DesenhoMatriz desenhoNumero1 = { "..#..", ".##..", "..#..", "..#..", ".###." };
DesenhoMatriz desenhoNumero2 = { ".###.", "...#.", ".###.", ".#...", ".###." };
DesenhoMatriz desenhoNumero3 = { ".###.", "...#.", "..##.", "...#.", ".###." };

/* A matriz da BitDogLab é ligada em zigue-zague, começando no canto de baixo à direita
 * (a mesma conta do Curumim AI) */
static uint indiceLed(uint linha, uint coluna)
{
    if (linha % 2 == 0) {
        return quantidadeLeds - 1 - (linha * ladoMatriz + coluna);
    }
    return quantidadeLeds - 1 - (linha * ladoMatriz + (ladoMatriz - 1 - coluna));
}

static void enviarCores(void)
{
    for (uint i = 0; i < quantidadeLeds; i++) {
        /* O WS2812 espera verde, vermelho e azul, nos 24 bits mais altos */
        const uint32_t grb = ((uint32_t)coresLeds[i].verde << 16) |
                             ((uint32_t)coresLeds[i].vermelho << 8) |
                             coresLeds[i].azul;
        pio_sm_put_blocking(pioMatriz, maquinaMatriz, grb << 8u);
    }
}

static void preencherTudo(CorLed cor)
{
    for (uint i = 0; i < quantidadeLeds; i++) {
        coresLeds[i] = cor;
    }
}

void inicializarMatrizLeds(void)
{
    const uint posicaoPrograma = pio_add_program(pioMatriz, &ledsWs2812_program);
    maquinaMatriz = pio_claim_unused_sm(pioMatriz, true);
    inicializarProgramaLedsWs2812(pioMatriz, maquinaMatriz, posicaoPrograma, pinoMatrizLeds, frequenciaWs2812);
    apagarMatrizLeds();
}

void mostrarDesenhoNaMatriz(DesenhoMatriz desenho, CorLed cor)
{
    const CorLed apagado = { 0, 0, 0 };
    for (uint linha = 0; linha < ladoMatriz; linha++) {
        for (uint coluna = 0; coluna < ladoMatriz; coluna++) {
            const bool aceso = desenho[linha][coluna] == '#';
            coresLeds[indiceLed(linha, coluna)] = aceso ? cor : apagado;
        }
    }
    enviarCores();
}

void mostrarPalavraNaMatriz(const char *palavra)
{
    const CorLed apagado = { 0, 0, 0 };
    const CorLed corZero = { brilhoSimboloZero, 0, 0 };
    const CorLed corUm   = { 0, brilhoSimboloUm, 0 };

    preencherTudo(apagado);
    for (uint i = 0; palavra[i] != '\0' && i < quantidadeLeds; i++) {
        coresLeds[indiceLed(i / ladoMatriz, i % ladoMatriz)] = palavra[i] == '1' ? corUm : corZero;
    }
    enviarCores();
}

void apagarMatrizLeds(void)
{
    const CorLed apagado = { 0, 0, 0 };
    preencherTudo(apagado);
    enviarCores();
}
