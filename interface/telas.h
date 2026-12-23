#ifndef TELAS_H
#define TELAS_H

/* Telas da simulação do item (a), feitas com o LVGL. */

#include <stdbool.h>
#include <stdint.h>

#include "decisor.h"
#include "exemplos.h"
#include "procedimentos.h"

/* O último movimento feito, para escrever "M: (q₁, 0) → (q₁, 0, E)" */
typedef struct {
    bool             existe;
    VezMaquina       quem;
    uint32_t         rodada;
    uint8_t          estadoAntes;
    char             simboloLido;
    const Transicao *transicao;  /* NULL: δ indefinida, a máquina parou */
} UltimoMovimento;

typedef struct {
    bool    pausado;
    uint8_t velocidade;             /* 1 = a mais lenta */
    uint8_t velocidadeMaxima;
    bool    somLigado;
    bool    respostaConfere;        /* a resposta bate com a definição de L (só para mostrar) */
    bool    prazoIaEstourado;
    bool    avisoLoopN;
    bool    semResposta;
    bool    mostrandoReinicio;
    bool    respostaDPrimoErrada;
    ProcedimentoSelecionado procedimento;
    RespostaDecisor resposta;
    SinalParada sinal;
    FaseProcedimentoIa faseIa;
    uint32_t prazoIa;
    uint32_t tamanhoPalavra;
    uint32_t movimentosN;
    uint32_t rodadaProcedimento;
    uint32_t passoNaRodada;
    uint32_t passosSimulados;
    uint32_t passosMSimulados;
    uint32_t passosNSimulados;
    VezMaquina vez;
} SituacaoSimulacao;

void criarTelas(void);

void mostrarTelaInicializacao(void);
void mostrarTelaPalavra(const ExemploLinguagem *exemplo, const char *palavra, uint8_t tamanhoMaximo);
void mostrarTelaProcedimentos(uint8_t indiceSelecionado, const char *palavra);
void mostrarTelaExecucao(const char *palavra, ProcedimentoSelecionado procedimento);
void atualizarTelaExecucao(const MaquinaTuring *maquinaM, const MaquinaTuring *maquinaN,
                           VezMaquina vez, const UltimoMovimento *ultimoMovimento,
                           const SituacaoSimulacao *situacao);
void rolarResultado(bool paraBaixo);

#endif /* TELAS_H */
