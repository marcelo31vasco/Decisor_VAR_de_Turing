#include "ledRgb.h"
#include "pinos.h"

static void configurarPinoSaida(uint pino)
{
    gpio_init(pino);
    gpio_set_dir(pino, GPIO_OUT);
    gpio_put(pino, 0);
}

void inicializarLedRgb(void)
{
    configurarPinoSaida(pinoLedVermelho);
    configurarPinoSaida(pinoLedVerde);
    configurarPinoSaida(pinoLedAzul);
}

void acenderLedRgb(CorLedRgb cor)
{
    gpio_put(pinoLedVermelho, cor == ledVermelho);
    gpio_put(pinoLedVerde, cor == ledVerde);
    gpio_put(pinoLedAzul, cor == ledAzul);
}
