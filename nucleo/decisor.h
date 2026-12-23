#ifndef DECISOR_H
#define DECISOR_H

/* A nova solução da questão 5: o decisor D* por intercalação.
 *
 *   M reconhece L e N reconhece o complemento de L (nenhum prazo conhecido).
 *   D* põe w em duas fitas e repete as rodadas t = 1, 2, 3, ...:
 *       um movimento de M e depois um movimento de N.
 *   D* para no PRIMEIRO sinal que aparecer, e cada sinal já diz onde w está:
 *
 *       sinal 1: M chegou a um estado final -> w ∈ L(M) = L           -> ACEITA
 *       sinal 2: M parou sem aceitar        -> w ∉ L(M) = L           -> REJEITA
 *       sinal 3: N chegou a um estado final -> w ∈ L(N), então w ∉ L  -> REJEITA
 *       sinal 4: N parou sem aceitar        -> w ∉ L(N), então w ∈ L  -> ACEITA
 *
 * Não há prazo nenhum: a IA da questão parava M depois de 2^|w| passos; aqui
 * nenhuma máquina é abandonada, e nenhuma espera a outra terminar. */

#include "maquinaTuring.h"

typedef enum {
    vezDeM,
    vezDeN
} VezMaquina;

typedef enum {
    respostaPendente,      /* ainda rodando */
    respostaAceita,
    respostaRejeita,
    respostaInterrompida   /* só se o simulador ficar sem fita (não acontece nos exemplos) */
} RespostaDecisor;

typedef enum {
    sinalNenhum,
    sinalMAceitou,         /* 1 */
    sinalMParou,           /* 2 */
    sinalNAceitou,         /* 3 */
    sinalNParou,           /* 4 */
    sinalLimiteSimulador
} SinalParada;

typedef struct {
    MaquinaTuring   maquinaM;   /* fita 1: simula M */
    MaquinaTuring   maquinaN;   /* fita 2: simula N */
    VezMaquina      vez;        /* quem faz o próximo movimento */
    uint32_t        rodada;     /* rodada t em andamento (começa em 1) */
    RespostaDecisor resposta;
    SinalParada     sinal;      /* o sinal que fez D* parar */
} Decisor;

/* Prepara D*(w): w nas duas fitas, M em q₀ e N no seu estado inicial */
void iniciarDecisor(Decisor *decisor, const DefinicaoMaquina *definicaoM,
                    const DefinicaoMaquina *definicaoN, const char *palavra);

/* Meia rodada: um movimento da máquina da vez, e a verificação dos sinais dela.
 * Devolve qual máquina se moveu (ou tentou se mover). */
VezMaquina executarMeiaRodada(Decisor *decisor);

bool decisorTerminou(const Decisor *decisor);

/* Roda D* até o fim (ou até o limite dado, só por segurança nos testes) */
RespostaDecisor decidirPalavra(Decisor *decisor, uint32_t limiteMeiasRodadas);

/* Textos curtos para a tela e para a serial */
const char *nomeSinal(SinalParada sinal);       /* "sinal 1" */
const char *descricaoSinal(SinalParada sinal);  /* "M chegou a um estado final" */
const char *conclusaoSinal(SinalParada sinal);  /* "w ∈ L(M) = L" */

#endif /* DECISOR_H */
