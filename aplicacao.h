#ifndef APLICACAO_H
#define APLICACAO_H

/* A lógica da simulação: em que tela estamos, o que cada botão faz, quando o
 * decisor dá o próximo passo, e o que a matriz, o buzzer, o LED e a serial mostram. */

#include "entradas.h"

void iniciarAplicacao(void);

/* Reage a um botão ou ao joystick */
void tratarEventoEntrada(EventoEntrada evento);

/* Dá a próxima meia rodada de D* quando chega a hora (chamar sempre no laço principal) */
void avancarSimulacao(void);

#endif /* APLICACAO_H */
