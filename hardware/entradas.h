#ifndef ENTRADAS_H
#define ENTRADAS_H

/* Botões A e B e o joystick da BitDogLab, lidos sem interrupção e sem FreeRTOS:
 * o laço principal chama lerEventoEntrada() o tempo todo, e ela devolve um evento por vez. */

typedef enum {
    eventoNenhum,
    eventoBotaoA,
    eventoBotaoB,
    eventoBotaoJoystick,      /* apertar o joystick */
    eventoJoystickCima,
    eventoJoystickBaixo,
    eventoJoystickEsquerda,
    eventoJoystickDireita
} EventoEntrada;

void inicializarEntradas(void);

/* Devolve o próximo evento, ou eventoNenhum. Segurar o joystick repete o evento. */
EventoEntrada lerEventoEntrada(void);

#endif /* ENTRADAS_H */
