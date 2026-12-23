#include "entradas.h"
#include "pinos.h"

#include "hardware/adc.h"

/* Ler a cada 20 ms já filtra o repique mecânico dos botões (o Curumim usa 30 ms) */
static const uint32_t intervaloLeituraMs = 20;

/* O ADC tem 12 bits (0 a 4095); o joystick parado fica perto de 2048 */
static const int32_t centroJoystick = 2048;
static const int32_t zonaMorta      = 1100;  /* abaixo disso conta como parado */

/* Segurando o joystick: espera um pouco e depois repete */
static const uint32_t atrasoRepeticaoMs   = 450;
static const uint32_t intervaloRepeticaoMs = 160;

/* Se o joystick estiver invertido na sua placa, troque para true */
static const bool inverterEixoX = false;
static const bool inverterEixoY = false;

enum { tamanhoFilaEventos = 8 };
static EventoEntrada filaEventos[tamanhoFilaEventos];
static uint8_t inicioFila = 0;
static uint8_t quantidadeNaFila = 0;

static absolute_time_t instanteProximaLeitura;
static bool botaoAEstavaApertado = false;
static bool botaoBEstavaApertado = false;
static bool botaoJoystickEstavaApertado = false;
static EventoEntrada direcaoAnterior = eventoNenhum;
static absolute_time_t instanteProximaRepeticao;

static void colocarNaFila(EventoEntrada evento)
{
    if (quantidadeNaFila == tamanhoFilaEventos) {
        return;  /* fila cheia: o evento se perde (só se ninguém estiver lendo) */
    }
    filaEventos[(inicioFila + quantidadeNaFila) % tamanhoFilaEventos] = evento;
    quantidadeNaFila++;
}

static EventoEntrada tirarDaFila(void)
{
    if (quantidadeNaFila == 0) {
        return eventoNenhum;
    }
    const EventoEntrada evento = filaEventos[inicioFila];
    inicioFila = (uint8_t)((inicioFila + 1) % tamanhoFilaEventos);
    quantidadeNaFila--;
    return evento;
}

static void configurarBotao(uint pino)
{
    gpio_init(pino);
    gpio_set_dir(pino, GPIO_IN);
    gpio_pull_up(pino);
}

void inicializarEntradas(void)
{
    configurarBotao(pinoBotaoA);
    configurarBotao(pinoBotaoB);
    configurarBotao(pinoBotaoJoystick);

    adc_init();
    adc_gpio_init(pinoJoystickX);
    adc_gpio_init(pinoJoystickY);

    instanteProximaLeitura = get_absolute_time();
}

/* Gera o evento só no instante em que o botão é apertado */
static void verificarBotao(uint pino, bool *estavaApertado, EventoEntrada evento)
{
    const bool estaApertado = !gpio_get(pino);
    if (estaApertado && !*estavaApertado) {
        colocarNaFila(evento);
    }
    *estavaApertado = estaApertado;
}

static int32_t lerEixo(uint canal, bool inverter)
{
    adc_select_input(canal);
    const int32_t valor = (int32_t)adc_read() - centroJoystick;
    return inverter ? -valor : valor;
}

/* Converte a posição do joystick em uma das quatro direções (ou nenhuma) */
static EventoEntrada lerDirecaoJoystick(void)
{
    const int32_t eixoX = lerEixo(canalAdcJoystickX, inverterEixoX);
    const int32_t eixoY = lerEixo(canalAdcJoystickY, inverterEixoY);
    const int32_t distanciaX = eixoX < 0 ? -eixoX : eixoX;
    const int32_t distanciaY = eixoY < 0 ? -eixoY : eixoY;

    if (distanciaX < zonaMorta && distanciaY < zonaMorta) {
        return eventoNenhum;
    }
    if (distanciaX > distanciaY) {
        return eixoX > 0 ? eventoJoystickDireita : eventoJoystickEsquerda;
    }
    return eixoY > 0 ? eventoJoystickCima : eventoJoystickBaixo;
}

static void verificarJoystick(void)
{
    const EventoEntrada direcao = lerDirecaoJoystick();
    const absolute_time_t agora = get_absolute_time();

    if (direcao != direcaoAnterior) {
        if (direcao != eventoNenhum) {
            colocarNaFila(direcao);
            instanteProximaRepeticao = delayed_by_ms(agora, atrasoRepeticaoMs);
        }
        direcaoAnterior = direcao;
    } else if (direcao != eventoNenhum && absolute_time_diff_us(instanteProximaRepeticao, agora) >= 0) {
        colocarNaFila(direcao);
        instanteProximaRepeticao = delayed_by_ms(agora, intervaloRepeticaoMs);
    }
}

EventoEntrada lerEventoEntrada(void)
{
    const absolute_time_t agora = get_absolute_time();
    if (absolute_time_diff_us(instanteProximaLeitura, agora) >= 0) {
        instanteProximaLeitura = delayed_by_ms(agora, intervaloLeituraMs);
        verificarBotao(pinoBotaoA, &botaoAEstavaApertado, eventoBotaoA);
        verificarBotao(pinoBotaoB, &botaoBEstavaApertado, eventoBotaoB);
        verificarBotao(pinoBotaoJoystick, &botaoJoystickEstavaApertado, eventoBotaoJoystick);
        verificarJoystick();
    }
    return tirarDaFila();
}
