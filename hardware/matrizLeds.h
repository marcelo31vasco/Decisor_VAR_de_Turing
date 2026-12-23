#ifndef MATRIZ_LEDS_H
#define MATRIZ_LEDS_H

/* Matriz 5x5 de LEDs WS2812 da BitDogLab (GPIO 7), com o mesmo programa PIO do Curumim AI */

#include <stdint.h>

typedef struct {
    uint8_t vermelho;
    uint8_t verde;
    uint8_t azul;
} CorLed;

/* Um desenho 5x5: cada linha é um texto de 5 caracteres, '#' = aceso, '.' = apagado.
 * A primeira linha é a de cima. */
typedef const char *const DesenhoMatriz[5];

extern DesenhoMatriz desenhoLetraM;
extern DesenhoMatriz desenhoLetraN;
extern DesenhoMatriz desenhoCerto;
extern DesenhoMatriz desenhoErrado;
extern DesenhoMatriz desenhoPausa;
extern DesenhoMatriz desenhoNumero1;
extern DesenhoMatriz desenhoNumero2;
extern DesenhoMatriz desenhoNumero3;

void inicializarMatrizLeds(void);
void mostrarDesenhoNaMatriz(DesenhoMatriz desenho, CorLed cor);

/* Mostra os símbolos de w (até 25), da esquerda para a direita e de cima para baixo:
 * 0 em vermelho, 1 em verde */
void mostrarPalavraNaMatriz(const char *palavra);

void apagarMatrizLeds(void);

#endif /* MATRIZ_LEDS_H */
