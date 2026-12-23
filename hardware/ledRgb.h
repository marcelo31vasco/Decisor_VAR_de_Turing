#ifndef LED_RGB_H
#define LED_RGB_H

/* LED RGB da BitDogLab: azul enquanto D* roda, verde se aceitar, vermelho se rejeitar */

typedef enum {
    ledApagado,
    ledAzul,
    ledVerde,
    ledVermelho
} CorLedRgb;

void inicializarLedRgb(void);
void acenderLedRgb(CorLedRgb cor);

#endif /* LED_RGB_H */
