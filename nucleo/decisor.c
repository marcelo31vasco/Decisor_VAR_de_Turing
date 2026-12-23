#include "decisor.h"

static void terminar(Decisor *decisor, RespostaDecisor resposta, SinalParada sinal)
{
    decisor->resposta = resposta;
    decisor->sinal = sinal;
}

/* Depois de um movimento de M: algum sinal de M apareceu? */
static void verificarSinaisDeM(Decisor *decisor)
{
    switch (decisor->maquinaM.situacao) {
        case situacaoAceitou:          /* sinal 1: w ∈ L(M) = L */
            terminar(decisor, respostaAceita, sinalMAceitou);
            break;
        case situacaoParouSemAceitar:  /* sinal 2: M parou e w ∉ L(M) = L */
        case situacaoFimAnormal:
            terminar(decisor, respostaRejeita, sinalMParou);
            break;
        case situacaoFitaCheia:
            terminar(decisor, respostaInterrompida, sinalLimiteSimulador);
            break;
        case situacaoRodando:
            break;
    }
}

/* Depois de um movimento de N: algum sinal de N apareceu? */
static void verificarSinaisDeN(Decisor *decisor)
{
    switch (decisor->maquinaN.situacao) {
        case situacaoAceitou:          /* sinal 3: w ∈ L(N), isto é, w ∉ L */
            terminar(decisor, respostaRejeita, sinalNAceitou);
            break;
        case situacaoParouSemAceitar:  /* sinal 4: w ∉ L(N), então w ∈ L */
        case situacaoFimAnormal:
            terminar(decisor, respostaAceita, sinalNParou);
            break;
        case situacaoFitaCheia:
            terminar(decisor, respostaInterrompida, sinalLimiteSimulador);
            break;
        case situacaoRodando:
            break;
    }
}

void iniciarDecisor(Decisor *decisor, const DefinicaoMaquina *definicaoM,
                    const DefinicaoMaquina *definicaoN, const char *palavra)
{
    iniciarMaquina(&decisor->maquinaM, definicaoM, palavra);
    iniciarMaquina(&decisor->maquinaN, definicaoN, palavra);
    decisor->vez = vezDeM;
    decisor->rodada = 1;
    decisor->resposta = respostaPendente;
    decisor->sinal = sinalNenhum;

    /* Caso raro: q₀ de M (ou de N) já é final, e a máquina aceita sem se mover */
    verificarSinaisDeM(decisor);
    if (!decisorTerminou(decisor)) {
        verificarSinaisDeN(decisor);
    }
    if (decisorTerminou(decisor)) {
        decisor->rodada = 0;
    }
}

bool decisorTerminou(const Decisor *decisor)
{
    return decisor->resposta != respostaPendente;
}

VezMaquina executarMeiaRodada(Decisor *decisor)
{
    const VezMaquina quemSeMoveu = decisor->vez;
    if (decisorTerminou(decisor)) {
        return quemSeMoveu;
    }

    if (decisor->vez == vezDeM) {
        executarMovimento(&decisor->maquinaM);
        verificarSinaisDeM(decisor);
        decisor->vez = vezDeN;
    } else {
        executarMovimento(&decisor->maquinaN);
        verificarSinaisDeN(decisor);
        decisor->vez = vezDeM;
        if (!decisorTerminou(decisor)) {
            decisor->rodada++;  /* M e N já se moveram: começa a próxima rodada */
        }
    }
    return quemSeMoveu;
}

RespostaDecisor decidirPalavra(Decisor *decisor, uint32_t limiteMeiasRodadas)
{
    for (uint32_t i = 0; i < limiteMeiasRodadas && !decisorTerminou(decisor); i++) {
        executarMeiaRodada(decisor);
    }
    return decisor->resposta;
}

const char *nomeSinal(SinalParada sinal)
{
    switch (sinal) {
        case sinalMAceitou: return "sinal 1";
        case sinalMParou:   return "sinal 2";
        case sinalNAceitou: return "sinal 3";
        case sinalNParou:   return "sinal 4";
        default:            return "";
    }
}

const char *descricaoSinal(SinalParada sinal)
{
    switch (sinal) {
        case sinalMAceitou:        return "M chegou a um estado final";
        case sinalMParou:          return "M parou sem aceitar";
        case sinalNAceitou:        return "N chegou a um estado final";
        case sinalNParou:          return "N parou sem aceitar";
        case sinalLimiteSimulador: return "a fita do simulador encheu";
        default:                   return "";
    }
}

const char *conclusaoSinal(SinalParada sinal)
{
    switch (sinal) {
        case sinalMAceitou: return "w ∈ L(M) = L";
        case sinalMParou:   return "w ∉ L(M) = L";
        case sinalNAceitou: return "w ∈ L(N), então w ∉ L";
        case sinalNParou:   return "w ∉ L(N), então w ∈ L";
        default:            return "";
    }
}
