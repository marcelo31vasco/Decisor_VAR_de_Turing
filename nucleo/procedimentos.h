#ifndef PROCEDIMENTOS_H
#define PROCEDIMENTOS_H

#include "decisor.h"

typedef enum {
    faseSimulandoM,
    faseEsperandoN,
    faseTerminou
} FaseProcedimentoIa;

typedef struct {
    MaquinaTuring maquinaM;
    MaquinaTuring maquinaN;
    FaseProcedimentoIa fase;
    uint32_t prazo;
    bool rejeitaNoPasso2;
    RespostaDecisor resposta;
} ProcedimentoIa;

typedef struct {
    MaquinaTuring maquinaM;
    MaquinaTuring maquinaN;
    uint32_t rodada;
    uint32_t passoNaRodada;
    VezMaquina vez;
    uint32_t passosSimulados; /* Total de movimentos de M e N em todas as rodadas */
    uint32_t passosMSimulados;
    uint32_t passosNSimulados;
    bool mostrandoReinicio;
    RespostaDecisor resposta;
} ExecucaoVariantePar;

typedef enum {
    procedimentoDIa,
    procedimentoDPrimo,
    procedimentoVarTuring,
    procedimentoVariantePar
} ProcedimentoSelecionado;

uint32_t calcularPrazoIa(uint32_t tamanhoPalavra);

/* rejeitaNoPasso2 seleciona D′; false seleciona D da IA com N sem limite. */
void iniciarProcedimentoIa(ProcedimentoIa *procedimento, const DefinicaoMaquina *definicaoM,
                           const DefinicaoMaquina *definicaoN, const char *palavra,
                           bool rejeitaNoPasso2);
bool executarPassoIa(ProcedimentoIa *procedimento);

void iniciarVariantePar(ExecucaoVariantePar *execucao, const DefinicaoMaquina *definicaoM,
                        const DefinicaoMaquina *definicaoN, const char *palavra);
bool executarPassoVariantePar(ExecucaoVariantePar *execucao, const char *palavra);

#endif /* PROCEDIMENTOS_H */
