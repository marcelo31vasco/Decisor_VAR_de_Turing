/* Exemplo 3:  L = { w ∈ {0,1}* | |w| é par }
 *
 * M é lenta: vai até o fim, volta ao '<' e conta os símbolos de dois em dois.
 *   |w| par: aceita (q₄), depois de 3|w| + 3 movimentos;  |w| ímpar: loop (q₅).
 * N é rápida: conta numa passada só.
 *   |w| ímpar: aceita (p₂);  |w| par: para em p₀ lendo B, sem aceitar.
 * Aqui aparece o sinal 4: N parou sem aceitar, então w está em L, e D* aceita
 * muito antes de M terminar. Com w = 01, D* aceita na rodada 3 (M precisaria de 9). */

#include <string.h>

#include "exemplos.h"

enum { q0, q1, q2, q3, q4, q5 };  /* estados de M */
enum { p0, p1, p2 };              /* estados de N */

static const Transicao transicoesM[] = {
    { q0, '0', q0, '0', paraDireita },   /* vai até o fim */
    { q0, '1', q0, '1', paraDireita },
    { q0, 'B', q1, 'B', paraEsquerda },
    { q1, '0', q1, '0', paraEsquerda },  /* volta ao '<' */
    { q1, '1', q1, '1', paraEsquerda },
    { q1, '<', q2, '<', paraDireita },
    { q2, '0', q3, '0', paraDireita },   /* q₂: leu uma quantidade par */
    { q2, '1', q3, '1', paraDireita },
    { q2, 'B', q4, 'B', paraDireita },   /* acabou com quantidade par: aceita */
    { q3, '0', q2, '0', paraDireita },   /* q₃: leu uma quantidade ímpar */
    { q3, '1', q2, '1', paraDireita },
    { q3, 'B', q5, 'B', paraDireita },   /* ímpar: loop */
    { q5, 'B', q5, 'B', paraDireita },
};

static const DefinicaoMaquina maquinaM = {
    .nome                 = "M",
    .nomesEstados         = { "q₀", "q₁", "q₂", "q₃", "q₄", "q₅" },
    .quantidadeEstados    = 6,
    .estadoInicial        = q0,
    .estadosFinais        = 1u << q4,
    .transicoes           = transicoesM,
    .quantidadeTransicoes = sizeof(transicoesM) / sizeof(transicoesM[0]),
};

static const Transicao transicoesN[] = {
    { p0, '0', p1, '0', paraDireita },   /* p₀: quantidade par até aqui */
    { p0, '1', p1, '1', paraDireita },
    { p1, '0', p0, '0', paraDireita },   /* p₁: quantidade ímpar até aqui */
    { p1, '1', p0, '1', paraDireita },
    { p1, 'B', p2, 'B', paraDireita },   /* ímpar: aceita */
    /* (p₀, B) indefinida: |w| par, N para sem aceitar */
};

static const DefinicaoMaquina maquinaN = {
    .nome                 = "N",
    .nomesEstados         = { "p₀", "p₁", "p₂" },
    .quantidadeEstados    = 3,
    .estadoInicial        = p0,
    .estadosFinais        = 1u << p2,
    .transicoes           = transicoesN,
    .quantidadeTransicoes = sizeof(transicoesN) / sizeof(transicoesN[0]),
};

static bool comprimentoPar(const char *palavra)
{
    return strlen(palavra) % 2 == 0;
}

const ExemploLinguagem exemploComprimentoPar = {
    .titulo             = "Comprimento par",
    .linguagem          = "L = { w | |w| é par }",
    .comentarioM        = "M: lenta; loop se |w| é ímpar",
    .comentarioN        = "N: rápida; para sem aceitar",
    .maquinaM           = &maquinaM,
    .maquinaN           = &maquinaN,
    .palavraSugerida    = "01",
    .pertenceALinguagem = comprimentoPar,
};
