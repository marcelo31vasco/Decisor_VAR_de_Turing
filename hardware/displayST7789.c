#include "displayST7789.h"
#include "pinos.h"

/* Comandos do ST7789 (datasheet, seção 9.1) */
enum {
    comandoResetSoftware   = 0x01,
    comandoSairDoSono      = 0x11,
    comandoModoNormal      = 0x13,
    comandoInverterCores   = 0x21,
    comandoLigarTela       = 0x29,
    comandoEnderecoColuna  = 0x2A,
    comandoEnderecoLinha   = 0x2B,
    comandoEscreverMemoria = 0x2C,
    comandoOrientacao      = 0x36,
    comandoFormatoCor      = 0x3A
};

/* MADCTL: 0x00 = retrato (240x320), conectores do módulo em cima.
 * Se a imagem sair de cabeça para baixo use 0xC0; espelhada, 0x40 ou 0x80.
 * Some 0x08 se o vermelho e o azul aparecerem trocados. */
static const uint8_t orientacaoTela = 0x00;

/* Telas IPS normalmente precisam da inversão ligada (o Desafio 18 também usava) */
static const bool inverterCoresTela = true;

static const uint frequenciaSpiTela = 40 * 1000 * 1000;

static void enviarComando(uint8_t comando, const uint8_t *dados, size_t quantidadeBytes)
{
    gpio_put(pinoTelaSelecao, 0);
    gpio_put(pinoTelaComando, 0);
    spi_write_blocking(portaSpiTela, &comando, 1);
    if (quantidadeBytes > 0) {
        gpio_put(pinoTelaComando, 1);
        spi_write_blocking(portaSpiTela, dados, quantidadeBytes);
    }
    gpio_put(pinoTelaSelecao, 1);
}

static void configurarPinoSaida(uint pino, bool valorInicial)
{
    gpio_init(pino);
    gpio_set_dir(pino, GPIO_OUT);
    gpio_put(pino, valorInicial);
}

void inicializarDisplay(void)
{
    spi_init(portaSpiTela, frequenciaSpiTela);
    gpio_set_function(pinoTelaClock, GPIO_FUNC_SPI);
    gpio_set_function(pinoTelaDados, GPIO_FUNC_SPI);

    configurarPinoSaida(pinoTelaSelecao, 1);
    configurarPinoSaida(pinoTelaComando, 1);
    configurarPinoSaida(pinoTelaReset, 1);
    configurarPinoSaida(pinoTelaLuzFundo, 0);

    /* Reset por hardware */
    gpio_put(pinoTelaReset, 0);
    sleep_ms(10);
    gpio_put(pinoTelaReset, 1);
    sleep_ms(120);

    enviarComando(comandoResetSoftware, NULL, 0);
    sleep_ms(150);
    enviarComando(comandoSairDoSono, NULL, 0);
    sleep_ms(120);

    const uint8_t formatoRgb565 = 0x55;
    enviarComando(comandoFormatoCor, &formatoRgb565, 1);
    enviarComando(comandoOrientacao, &orientacaoTela, 1);
    if (inverterCoresTela) {
        enviarComando(comandoInverterCores, NULL, 0);
    }
    enviarComando(comandoModoNormal, NULL, 0);
    enviarComando(comandoLigarTela, NULL, 0);
    sleep_ms(20);

    gpio_put(pinoTelaLuzFundo, 1);
}

void enviarAreaDisplay(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                       const uint8_t *pixels, size_t quantidadeBytes)
{
    const uint8_t colunas[4] = { x1 >> 8, x1 & 0xFF, x2 >> 8, x2 & 0xFF };
    const uint8_t linhas[4]  = { y1 >> 8, y1 & 0xFF, y2 >> 8, y2 & 0xFF };

    enviarComando(comandoEnderecoColuna, colunas, sizeof(colunas));
    enviarComando(comandoEnderecoLinha, linhas, sizeof(linhas));
    enviarComando(comandoEscreverMemoria, pixels, quantidadeBytes);
}
