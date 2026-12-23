#ifndef MAQUINA_TURING_H
#define MAQUINA_TURING_H

/* Máquina de Turing determinística no modelo do professor (aula 40):
 *
 *     M = (Q, Σ, Γ, δ, q₀, <, B, F)
 *
 * - a fita tem o marcador '<' na posição 0, a cadeia w a partir da posição 1
 *   e brancos (B) à direita, sem fim;
 * - a configuração inicial é (<, q₀, w): a cabeça começa no primeiro símbolo de w;
 * - aceitar = chegar a um estado de F (slide 8);
 * - se δ(q, a) não está definida, a máquina para fora de F, isto é, sem aceitar;
 * - tentar andar para a esquerda do '<' é fim anormal (slide 7): também para sem aceitar.
 *
 * Este arquivo não usa nada da placa: compila no computador (pasta testes/) e no Pico. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    tamanhoMaximoFita       = 512, /* células guardadas na memória; depois delas tudo é B */
    quantidadeMaximaEstados = 16,
    tamanhoTextoConfiguracao = 160
};

static const char marcadorInicio = '<';
static const char simboloBranco  = 'B';

/* E = esquerda, D = direita, como nos slides */
typedef enum {
    paraEsquerda = 'E',
    paraDireita  = 'D'
} Direcao;

/* Uma linha de δ:  δ(estadoAtual, simboloLido) = (proximoEstado, simboloEscrito, direcao) */
typedef struct {
    uint8_t estadoAtual;
    char    simboloLido;
    uint8_t proximoEstado;
    char    simboloEscrito;
    Direcao direcao;
} Transicao;

/* A definição formal de uma máquina (o que se escreve no caderno) */
typedef struct {
    const char      *nome;                                   /* "M" ou "N" */
    const char      *nomesEstados[quantidadeMaximaEstados];  /* "q₀", "q₁", ... */
    uint8_t          quantidadeEstados;
    uint8_t          estadoInicial;
    uint16_t         estadosFinais;                          /* bit i ligado: o estado i está em F */
    const Transicao *transicoes;                             /* a tabela de δ */
    uint8_t          quantidadeTransicoes;
} DefinicaoMaquina;

typedef enum {
    situacaoRodando,          /* ainda pode fazer movimentos */
    situacaoAceitou,          /* chegou a um estado de F */
    situacaoParouSemAceitar,  /* δ(q, a) indefinida em um estado fora de F */
    situacaoFimAnormal,       /* tentou andar para a esquerda do '<' */
    situacaoFitaCheia         /* limite do simulador (não é resultado da máquina) */
} SituacaoMaquina;

/* Uma máquina rodando: definição + configuração atual (α, q, β) */
typedef struct {
    const DefinicaoMaquina *definicao;
    char            fita[tamanhoMaximoFita];
    uint32_t        posicaoCabeca;
    uint8_t         estadoAtual;
    uint32_t        movimentos;          /* quantos ⊢ já foram feitos */
    SituacaoMaquina situacao;
    char            simboloSemTransicao; /* quando para: o símbolo que ela estava lendo */
} MaquinaTuring;

/* Coloca <w na fita, a cabeça no primeiro símbolo de w e o estado inicial */
void iniciarMaquina(MaquinaTuring *maquina, const DefinicaoMaquina *definicao, const char *palavra);

/* Faz um movimento (um ⊢). Se a máquina já parou, não faz nada. */
SituacaoMaquina executarMovimento(MaquinaTuring *maquina);

/* Símbolo da fita numa posição (além do que está guardado, é B) */
char lerCelula(const MaquinaTuring *maquina, uint32_t posicao);

bool estadoEhFinal(const DefinicaoMaquina *definicao, uint8_t estado);
const char *nomeEstadoAtual(const MaquinaTuring *maquina);

/* δ(estado, simbolo), ou NULL se não estiver definida */
const Transicao *buscarTransicao(const DefinicaoMaquina *definicao, uint8_t estado, char simbolo);

/* Escreve a configuração na notação dos slides, por exemplo "(<0, q₁, 1B)" */
void escreverConfiguracao(const MaquinaTuring *maquina, char *texto, size_t tamanhoTexto);

#endif /* MAQUINA_TURING_H */
