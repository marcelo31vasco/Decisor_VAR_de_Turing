#ifndef BUZZER_H
#define BUZZER_H

/* Buzzer A da BitDogLab (passivo) tocado por PWM. Nada aqui espera o som acabar:
 * tocarNota() e tocarMelodia() só começam, e atualizarBuzzer() (chamada no laço
 * principal) troca de nota e desliga na hora certa. */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t frequenciaHz;  /* 0 = pausa */
    uint16_t duracaoMs;
} Nota;

void inicializarBuzzer(void);

void tocarNota(uint16_t frequenciaHz, uint16_t duracaoMs);
void tocarMelodia(const Nota *notas, uint8_t quantidadeNotas);
void atualizarBuzzer(void);

void definirSomLigado(bool ligado);
bool somEstaLigado(void);

#endif /* BUZZER_H */
