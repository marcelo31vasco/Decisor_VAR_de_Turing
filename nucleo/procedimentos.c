#include "procedimentos.h"

#include <string.h>

uint32_t calcularPrazoIa(uint32_t tamanhoPalavra)
{
    return 1u << tamanhoPalavra;
}

static void terminarProcedimentoIa(ProcedimentoIa *procedimento, RespostaDecisor resposta)
{
    procedimento->resposta = resposta;
    procedimento->fase = faseTerminou;
}

static void iniciarFaseDois(ProcedimentoIa *procedimento)
{
    if (procedimento->rejeitaNoPasso2) {
        terminarProcedimentoIa(procedimento, respostaRejeita);
        return;
    }

    procedimento->fase = faseEsperandoN;
    if (procedimento->maquinaN.situacao == situacaoAceitou) {
        terminarProcedimentoIa(procedimento, respostaRejeita);
    } else if (procedimento->maquinaN.situacao == situacaoParouSemAceitar ||
               procedimento->maquinaN.situacao == situacaoFimAnormal) {
        terminarProcedimentoIa(procedimento, respostaAceita);
    } else if (procedimento->maquinaN.situacao == situacaoFitaCheia) {
        terminarProcedimentoIa(procedimento, respostaInterrompida);
    }
}

void iniciarProcedimentoIa(ProcedimentoIa *procedimento, const DefinicaoMaquina *definicaoM,
                           const DefinicaoMaquina *definicaoN, const char *palavra,
                           bool rejeitaNoPasso2)
{
    iniciarMaquina(&procedimento->maquinaM, definicaoM, palavra);
    iniciarMaquina(&procedimento->maquinaN, definicaoN, palavra);
    procedimento->fase = faseSimulandoM;
    procedimento->prazo = calcularPrazoIa((uint32_t)strlen(palavra));
    procedimento->rejeitaNoPasso2 = rejeitaNoPasso2;
    procedimento->resposta = respostaPendente;

    if (procedimento->maquinaM.situacao == situacaoAceitou) {
        terminarProcedimentoIa(procedimento, respostaAceita);
    }
}

bool executarPassoIa(ProcedimentoIa *procedimento)
{
    if (procedimento->fase == faseTerminou) {
        return false;
    }

    if (procedimento->fase == faseSimulandoM) {
        if (procedimento->maquinaM.situacao != situacaoRodando) {
            iniciarFaseDois(procedimento);
            return false;
        }

        const uint32_t movimentosAntes = procedimento->maquinaM.movimentos;
        executarMovimento(&procedimento->maquinaM);
        const bool moveu = procedimento->maquinaM.movimentos != movimentosAntes;

        if (procedimento->maquinaM.situacao == situacaoAceitou) {
            terminarProcedimentoIa(procedimento, respostaAceita);
        } else if (procedimento->maquinaM.situacao == situacaoFitaCheia) {
            terminarProcedimentoIa(procedimento, respostaInterrompida);
        } else if (procedimento->maquinaM.situacao != situacaoRodando ||
                   procedimento->maquinaM.movimentos >= procedimento->prazo) {
            iniciarFaseDois(procedimento);
        }
        return moveu;
    }

    if (procedimento->maquinaN.situacao != situacaoRodando) {
        iniciarFaseDois(procedimento);
        return false;
    }

    const uint32_t movimentosAntes = procedimento->maquinaN.movimentos;
    executarMovimento(&procedimento->maquinaN);
    const bool moveu = procedimento->maquinaN.movimentos != movimentosAntes;

    if (procedimento->maquinaN.situacao == situacaoAceitou) {
        terminarProcedimentoIa(procedimento, respostaRejeita);
    } else if (procedimento->maquinaN.situacao == situacaoParouSemAceitar ||
               procedimento->maquinaN.situacao == situacaoFimAnormal) {
        terminarProcedimentoIa(procedimento, respostaAceita);
    } else if (procedimento->maquinaN.situacao == situacaoFitaCheia) {
        terminarProcedimentoIa(procedimento, respostaInterrompida);
    }
    return moveu;
}

static void iniciarRodadaVariantePar(ExecucaoVariantePar *execucao,
                                     const DefinicaoMaquina *definicaoM,
                                     const DefinicaoMaquina *definicaoN,
                                     const char *palavra)
{
    iniciarMaquina(&execucao->maquinaM, definicaoM, palavra);
    iniciarMaquina(&execucao->maquinaN, definicaoN, palavra);
    execucao->passoNaRodada = 0;
    execucao->vez = vezDeM;

    if (execucao->maquinaM.situacao == situacaoAceitou) {
        execucao->resposta = respostaAceita;
        return;
    }
}

void iniciarVariantePar(ExecucaoVariantePar *execucao, const DefinicaoMaquina *definicaoM,
                        const DefinicaoMaquina *definicaoN, const char *palavra)
{
    memset(execucao, 0, sizeof(*execucao));
    execucao->rodada = 1;
    execucao->resposta = respostaPendente;
    iniciarRodadaVariantePar(execucao, definicaoM, definicaoN, palavra);
}

static void concluirVezDeM(ExecucaoVariantePar *execucao)
{
    execucao->vez = vezDeN;
    execucao->passoNaRodada = 0;
}

static void avancarRodadaVariantePar(ExecucaoVariantePar *execucao,
                                     const DefinicaoMaquina *definicaoM,
                                     const DefinicaoMaquina *definicaoN,
                                     const char *palavra)
{
    if (execucao->rodada == UINT32_MAX) {
        execucao->resposta = respostaInterrompida;
        return;
    }

    execucao->rodada++;
    iniciarRodadaVariantePar(execucao, definicaoM, definicaoN, palavra);
    execucao->mostrandoReinicio = execucao->resposta == respostaPendente;
}

bool executarPassoVariantePar(ExecucaoVariantePar *execucao, const char *palavra)
{
    if (execucao->resposta != respostaPendente) {
        return false;
    }
    if (execucao->mostrandoReinicio) {
        execucao->mostrandoReinicio = false;
        return false;
    }

    MaquinaTuring *maquina = execucao->vez == vezDeM ? &execucao->maquinaM : &execucao->maquinaN;
    if (maquina->situacao == situacaoFitaCheia) {
        execucao->resposta = respostaInterrompida;
        return false;
    }

    if (execucao->vez == vezDeM) {
        if (maquina->situacao != situacaoRodando || maquina->movimentos >= execucao->rodada) {
            concluirVezDeM(execucao);
            return false;
        }
    } else if (maquina->situacao == situacaoAceitou) {
        execucao->resposta = respostaRejeita;
        return false;
    } else if (maquina->situacao != situacaoRodando ||
               maquina->movimentos >= execucao->rodada) {
        avancarRodadaVariantePar(execucao, execucao->maquinaM.definicao,
                                 execucao->maquinaN.definicao, palavra);
        return false;
    }

    const uint32_t movimentosAntes = maquina->movimentos;
    executarMovimento(maquina);
    const bool moveu = maquina->movimentos != movimentosAntes;
    if (moveu) {
        execucao->passosSimulados++;
        if (execucao->vez == vezDeM) {
            execucao->passosMSimulados++;
        } else {
            execucao->passosNSimulados++;
        }
        execucao->passoNaRodada = maquina->movimentos;
    }

    if (maquina->situacao == situacaoFitaCheia) {
        execucao->resposta = respostaInterrompida;
    } else if (execucao->vez == vezDeM && maquina->situacao == situacaoAceitou) {
        execucao->resposta = respostaAceita;
    } else if (execucao->vez == vezDeN && maquina->situacao == situacaoAceitou) {
        execucao->resposta = respostaRejeita;
    } else if (execucao->vez == vezDeM &&
               (maquina->situacao != situacaoRodando || maquina->movimentos >= execucao->rodada)) {
        concluirVezDeM(execucao);
    } else if (execucao->vez == vezDeN &&
               (maquina->situacao != situacaoRodando || maquina->movimentos >= execucao->rodada)) {
        avancarRodadaVariantePar(execucao, execucao->maquinaM.definicao,
                                 execucao->maquinaN.definicao, palavra);
    }
    return moveu;
}
