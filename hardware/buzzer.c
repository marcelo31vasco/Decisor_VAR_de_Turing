#include "buzzer.h"
#include "pinos.h"

#include "hardware/clocks.h"
#include "hardware/pwm.h"

/* Com o divisor 64, o contador do PWM anda a ~2 MHz e qualquer nota de 100 Hz a 8 kHz
 * cabe nos 16 bits do contador */
static const float divisorPwmBuzzer = 64.0f;

/* Fração do período em nível alto: 50% é o mais alto; menos que isso fica mais baixo */
static const uint32_t volumePorcento = 25;

enum { quantidadeMaximaNotas = 8 };
static Nota melodiaAtual[quantidadeMaximaNotas];
static uint8_t quantidadeNotasMelodia = 0;
static uint8_t indiceNotaAtual = 0;
static bool tocando = false;
static absolute_time_t instanteFimNota;
static bool somLigado = true;

static uint fatiaPwm(void)
{
    return pwm_gpio_to_slice_num(pinoBuzzer);
}

static void silenciar(void)
{
    pwm_set_gpio_level(pinoBuzzer, 0);
}

static void ligarFrequencia(uint16_t frequenciaHz)
{
    if (frequenciaHz == 0) {
        silenciar();
        return;
    }
    const float contagensPorSegundo = (float)clock_get_hz(clk_sys) / divisorPwmBuzzer;
    const uint32_t topo = (uint32_t)(contagensPorSegundo / frequenciaHz) - 1;
    pwm_set_wrap(fatiaPwm(), (uint16_t)(topo > 65535 ? 65535 : topo));
    pwm_set_gpio_level(pinoBuzzer, (uint16_t)(topo * volumePorcento / 100));
}

static void comecarNota(uint8_t indice)
{
    indiceNotaAtual = indice;
    ligarFrequencia(melodiaAtual[indice].frequenciaHz);
    instanteFimNota = make_timeout_time_ms(melodiaAtual[indice].duracaoMs);
    tocando = true;
}

void inicializarBuzzer(void)
{
    gpio_set_function(pinoBuzzer, GPIO_FUNC_PWM);
    pwm_config configuracao = pwm_get_default_config();
    pwm_config_set_clkdiv(&configuracao, divisorPwmBuzzer);
    pwm_init(fatiaPwm(), &configuracao, true);
    silenciar();
}

void tocarMelodia(const Nota *notas, uint8_t quantidadeNotas)
{
    if (!somLigado || quantidadeNotas == 0) {
        return;
    }
    if (quantidadeNotas > quantidadeMaximaNotas) {
        quantidadeNotas = quantidadeMaximaNotas;
    }
    for (uint8_t i = 0; i < quantidadeNotas; i++) {
        melodiaAtual[i] = notas[i];
    }
    quantidadeNotasMelodia = quantidadeNotas;
    comecarNota(0);
}

void tocarNota(uint16_t frequenciaHz, uint16_t duracaoMs)
{
    const Nota nota = { frequenciaHz, duracaoMs };
    tocarMelodia(&nota, 1);
}

void atualizarBuzzer(void)
{
    if (!tocando || absolute_time_diff_us(instanteFimNota, get_absolute_time()) < 0) {
        return;
    }
    if (indiceNotaAtual + 1 < quantidadeNotasMelodia) {
        comecarNota(indiceNotaAtual + 1);
    } else {
        silenciar();
        tocando = false;
    }
}

void definirSomLigado(bool ligado)
{
    somLigado = ligado;
    if (!ligado) {
        silenciar();
        tocando = false;
    }
}

bool somEstaLigado(void)
{
    return somLigado;
}
