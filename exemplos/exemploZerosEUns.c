/* Exemplo 2:  L = { 0ⁿ1ⁿ | n ≥ 0 }  (livre de contexto, não regular)
 *
 * M marca um 0 com X e o 1 correspondente com Y, até acabar.
 *   - tudo casou: aceita (q₄);
 *   - 1 antes de 0, ou 1 sobrando: para sem aceitar;
 *   - faltou 1 para um 0: procura esse 1 para sempre (q₅, loop).
 * N faz as mesmas marcações, com os papéis trocados:
 *   - onde M rejeita ou entra em loop, N aceita (p₄);
 *   - onde M aceita, N entra em loop (p₅).
 * Aqui aparecem os sinais 1, 2 e 3. Exemplo: w = 10 faz M parar logo de cara (sinal 2). */

#include "exemplos.h"

enum { q0, q1, q2, q3, q4, q5 };  /* estados de M */
enum { p0, p1, p2, p3, p4, p5 };  /* estados de N */

static const Transicao transicoesM[] = {
    { q0, '0', q1, 'X', paraDireita },   /* marca um 0 */
    { q0, 'Y', q3, 'Y', paraDireita },   /* não há mais 0: confere o resto */
    { q0, 'B', q4, 'B', paraDireita },   /* w = ε */
    { q1, '0', q1, '0', paraDireita },   /* procura o primeiro 1 */
    { q1, 'Y', q1, 'Y', paraDireita },
    { q1, '1', q2, 'Y', paraEsquerda },  /* marca o 1 correspondente */
    { q1, 'B', q5, 'B', paraDireita },   /* faltou 1: vai procurar para sempre */
    { q2, '0', q2, '0', paraEsquerda },  /* volta até o último X */
    { q2, 'Y', q2, 'Y', paraEsquerda },
    { q2, 'X', q0, 'X', paraDireita },
    { q3, 'Y', q3, 'Y', paraDireita },   /* só pode haver Y até o fim */
    { q3, 'B', q4, 'B', paraDireita },   /* tudo casou: aceita */
    { q5, 'B', q5, 'B', paraDireita },   /* loop */
    /* indefinidas, M para sem aceitar: (q₀, 1), (q₃, 0), (q₃, 1) */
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
    { p0, '0', p1, 'X', paraDireita },
    { p0, 'Y', p3, 'Y', paraDireita },
    { p0, 'B', p5, 'B', paraDireita },   /* w = ε está em L: loop */
    { p0, '1', p4, '1', paraDireita },   /* 1 antes de 0: aceita */
    { p1, '0', p1, '0', paraDireita },
    { p1, 'Y', p1, 'Y', paraDireita },
    { p1, '1', p2, 'Y', paraEsquerda },
    { p1, 'B', p4, 'B', paraDireita },   /* faltou 1: aceita */
    { p2, '0', p2, '0', paraEsquerda },
    { p2, 'Y', p2, 'Y', paraEsquerda },
    { p2, 'X', p0, 'X', paraDireita },
    { p3, 'Y', p3, 'Y', paraDireita },
    { p3, '0', p4, '0', paraDireita },   /* 0 depois de 1: aceita */
    { p3, '1', p4, '1', paraDireita },   /* 1 sobrando: aceita */
    { p3, 'B', p5, 'B', paraDireita },   /* tudo casou (w está em L): loop */
    { p5, 'B', p5, 'B', paraDireita },
};

static const DefinicaoMaquina maquinaN = {
    .nome                 = "N",
    .nomesEstados         = { "p₀", "p₁", "p₂", "p₃", "p₄", "p₅" },
    .quantidadeEstados    = 6,
    .estadoInicial        = p0,
    .estadosFinais        = 1u << p4,
    .transicoes           = transicoesN,
    .quantidadeTransicoes = sizeof(transicoesN) / sizeof(transicoesN[0]),
};

static bool zerosDepoisUnsIguais(const char *palavra)
{
    uint32_t zeros = 0;
    uint32_t uns = 0;
    const char *simbolo = palavra;
    while (*simbolo == '0') {
        zeros++;
        simbolo++;
    }
    while (*simbolo == '1') {
        uns++;
        simbolo++;
    }
    return *simbolo == '\0' && zeros == uns;
}

const ExemploLinguagem exemploZerosEUns = {
    .titulo             = "0ⁿ1ⁿ (não regular)",
    .linguagem          = "L = { 0ⁿ1ⁿ | n ≥ 0 }",
    .comentarioM        = "M: marca X/Y; loop se faltar 1",
    .comentarioN        = "N: aceita o resto; loop em L",
    .maquinaM           = &maquinaM,
    .maquinaN           = &maquinaN,
    .palavraSugerida    = "0011",
    .pertenceALinguagem = zerosDepoisUnsIguais,
};
