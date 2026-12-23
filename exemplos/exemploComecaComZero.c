/* Exemplo 1 (o mesmo do item a):  L = { w ∈ {0,1}* | w começa com 0 } = 0(0|1)*
 *
 * M reconhece L, mas devagar: vai até o fim de w, volta ao '<' e só então olha o
 * primeiro símbolo. Aceita w ∈ L em 2|w| + 3 movimentos.
 * N reconhece o complemento {ε} ∪ 1(0|1)*: aceita no primeiro movimento, mas se w
 * começa com 0 anda para a direita para sempre (loop).
 *
 * Com w = 01 a IA da questão falha: M precisa de 7 movimentos, mais que 2^|w| = 4,
 * e N nunca para. D* aceita 01 na rodada 7. */

#include "exemplos.h"

enum { q0, q1, q2, q3 };  /* estados de M */
enum { p0, p1, p2 };      /* estados de N */

static const Transicao transicoesM[] = {
    { q0, '0', q0, '0', paraDireita },   /* vai até o fim */
    { q0, '1', q0, '1', paraDireita },
    { q0, 'B', q1, 'B', paraEsquerda },
    { q1, '0', q1, '0', paraEsquerda },  /* volta ao '<' */
    { q1, '1', q1, '1', paraEsquerda },
    { q1, '<', q2, '<', paraDireita },
    { q2, '0', q3, '0', paraDireita },   /* o primeiro símbolo é 0: aceita */
    /* (q₂, 1) e (q₂, B) indefinidas: M para em q₂, sem aceitar */
};

static const DefinicaoMaquina maquinaM = {
    .nome                 = "M",
    .nomesEstados         = { "q₀", "q₁", "q₂", "q₃" },
    .quantidadeEstados    = 4,
    .estadoInicial        = q0,
    .estadosFinais        = 1u << q3,
    .transicoes           = transicoesM,
    .quantidadeTransicoes = sizeof(transicoesM) / sizeof(transicoesM[0]),
};

static const Transicao transicoesN[] = {
    { p0, '1', p1, '1', paraDireita },   /* começa com 1: aceita */
    { p0, 'B', p1, 'B', paraDireita },   /* w = ε: aceita */
    { p0, '0', p2, '0', paraDireita },   /* começa com 0: entra em loop */
    { p2, '0', p2, '0', paraDireita },
    { p2, '1', p2, '1', paraDireita },
    { p2, 'B', p2, 'B', paraDireita },
};

static const DefinicaoMaquina maquinaN = {
    .nome                 = "N",
    .nomesEstados         = { "p₀", "p₁", "p₂" },
    .quantidadeEstados    = 3,
    .estadoInicial        = p0,
    .estadosFinais        = 1u << p1,
    .transicoes           = transicoesN,
    .quantidadeTransicoes = sizeof(transicoesN) / sizeof(transicoesN[0]),
};

static bool comecaComZero(const char *palavra)
{
    return palavra[0] == '0';
}

const ExemploLinguagem exemploComecaComZero = {
    .titulo             = "Começa com 0 (item a)",
    .linguagem          = "L = { w | w começa com 0 }",
    .comentarioM        = "M: vai ao fim e volta (lenta)",
    .comentarioN        = "N: loop se w começa com 0",
    .maquinaM           = &maquinaM,
    .maquinaN           = &maquinaN,
    .palavraSugerida    = "01",
    .pertenceALinguagem = comecaComZero,
};
