#ifndef EXEMPLOS_H
#define EXEMPLOS_H

/* Pares de máquinas (M, N) para testar o decisor D*.
 * Em cada par, M reconhece L e N reconhece o complemento de L; elas podem entrar em loop.
 * O decisor não sabe nada sobre L: só recebe as duas tabelas de δ.
 * Para criar outro par, copie um dos arquivos exemplo*.c e coloque o novo em listaExemplos.c. */

#include <stdbool.h>
#include <stdint.h>

#include "maquinaTuring.h"

typedef struct {
    const char             *titulo;           /* curto, para o menu */
    const char             *linguagem;        /* "L = { w | ... }" */
    const char             *comentarioM;      /* como M se comporta */
    const char             *comentarioN;      /* como N se comporta */
    const DefinicaoMaquina *maquinaM;         /* reconhece L */
    const DefinicaoMaquina *maquinaN;         /* reconhece o complemento de L */
    const char             *palavraSugerida;  /* palavra que já aparece ao escolher o exemplo */

    /* Só para CONFERIR a resposta na tela e nos testes. O decisor nunca usa isto. */
    bool (*pertenceALinguagem)(const char *palavra);
} ExemploLinguagem;

extern const ExemploLinguagem exemploComecaComZero;   /* o exemplo do item (a) */
extern const ExemploLinguagem exemploZerosEUns;       /* 0ⁿ1ⁿ, que nem é regular */
extern const ExemploLinguagem exemploComprimentoPar;  /* N rápida, M lenta */

extern const ExemploLinguagem *const listaExemplos[];
extern const uint8_t quantidadeExemplos;

#endif /* EXEMPLOS_H */
