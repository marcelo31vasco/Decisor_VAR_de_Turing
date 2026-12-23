#include <stdio.h>
#include <stdlib.h>

#include "decisor.h"
#include "exemplos.h"
#include "procedimentos.h"

enum {
    tamanhoMaximoTeste = 10,
    limitePassosTeste = 1000000,
    movimentosNTeste = 100000
};

static void verificar(bool condicao, const char *mensagem)
{
    if (!condicao) {
        fprintf(stderr, "Falha: %s\n", mensagem);
        exit(EXIT_FAILURE);
    }
}

static void montarPalavra(char *palavra, uint32_t tamanho, uint32_t mascara)
{
    for (uint32_t indice = 0; indice < tamanho; indice++) {
        palavra[indice] = (mascara & (1u << (tamanho - indice - 1))) ? '1' : '0';
    }
    palavra[tamanho] = '\0';
}

static void testarProcedimentosIa(void)
{
    ProcedimentoIa procedimento;
    const ExemploLinguagem *exemplo = &exemploComecaComZero;
    const char palavra[] = "01";

    verificar(calcularPrazoIa(0) == 1, "prazo para palavra vazia");
    verificar(calcularPrazoIa(2) == 4, "prazo para |w| = 2");
    verificar(calcularPrazoIa(12) == 4096, "prazo máximo permitido");

    iniciarProcedimentoIa(&procedimento, exemplo->maquinaM, exemplo->maquinaN, palavra, false);
    for (uint32_t passo = 0; passo < procedimento.prazo; passo++) {
        executarPassoIa(&procedimento);
    }
    verificar(procedimento.fase == faseEsperandoN, "D da IA deve iniciar a fase de N");
    verificar(procedimento.resposta == respostaPendente, "D da IA deve continuar sem resposta");
    verificar(procedimento.maquinaM.movimentos == 4, "D da IA deve limitar M a quatro movimentos");

    for (uint32_t passo = 0; passo < movimentosNTeste; passo++) {
        executarPassoIa(&procedimento);
    }
    verificar(procedimento.fase == faseEsperandoN, "N deve continuar executando");
    verificar(procedimento.resposta == respostaPendente, "N em loop não pode produzir resposta");
    verificar(procedimento.maquinaN.movimentos == movimentosNTeste,
              "D da IA deve deixar N executar além de 100.000 movimentos");

    iniciarProcedimentoIa(&procedimento, exemplo->maquinaM, exemplo->maquinaN, palavra, true);
    for (uint32_t passo = 0; passo < procedimento.prazo &&
                              procedimento.resposta == respostaPendente; passo++) {
        executarPassoIa(&procedimento);
    }
    verificar(procedimento.fase == faseTerminou, "D′ deve terminar ao esgotar o prazo");
    verificar(procedimento.resposta == respostaRejeita, "D′ deve rejeitar após o prazo");
    verificar(procedimento.maquinaM.movimentos == 4, "D′ deve limitar M a quatro movimentos");
    verificar(exemplo->pertenceALinguagem(palavra),
              "o contraexemplo 01 deve pertencer à linguagem");
}

static void testarVariantePar(const ExemploLinguagem *exemplo, const char *palavra)
{
    ExecucaoVariantePar execucao;
    iniciarVariantePar(&execucao, exemplo->maquinaM, exemplo->maquinaN, palavra);

    for (uint32_t passo = 0; passo < limitePassosTeste &&
                             execucao.resposta == respostaPendente; passo++) {
        executarPassoVariantePar(&execucao, palavra);
    }

    verificar(execucao.resposta != respostaPendente, "variante par deve sempre terminar");
    verificar(execucao.resposta != respostaInterrompida, "variante par não deve encher a fita");
    verificar((execucao.resposta == respostaAceita) == exemplo->pertenceALinguagem(palavra),
              "variante par deve decidir corretamente");
}

static void testarVariantesParEmTodasAsCadeias(void)
{
    char palavra[tamanhoMaximoTeste + 1];

    for (uint8_t indiceExemplo = 0; indiceExemplo < quantidadeExemplos; indiceExemplo++) {
        const ExemploLinguagem *exemplo = listaExemplos[indiceExemplo];
        for (uint32_t tamanho = 0; tamanho <= tamanhoMaximoTeste; tamanho++) {
            const uint32_t quantidadePalavras = 1u << tamanho;
            for (uint32_t mascara = 0; mascara < quantidadePalavras; mascara++) {
                montarPalavra(palavra, tamanho, mascara);
                testarVariantePar(exemplo, palavra);
            }
        }
    }
}

static void testarVarianteParExemploUm(void)
{
    ExecucaoVariantePar execucao;
    const ExemploLinguagem *exemplo = &exemploComecaComZero;

    iniciarVariantePar(&execucao, exemplo->maquinaM, exemplo->maquinaN, "01");
    for (uint32_t passo = 0; passo < limitePassosTeste &&
                             execucao.resposta == respostaPendente; passo++) {
        executarPassoVariantePar(&execucao, "01");
    }

    verificar(execucao.resposta == respostaAceita, "01 deve ser aceita pela variante par");
    verificar(execucao.rodada == 7, "01 deve ser aceita na rodada 7");
    verificar(execucao.passosMSimulados == 28, "M deve somar 28 movimentos");
    verificar(execucao.passosNSimulados == 21, "N deve somar 21 movimentos");
    verificar(execucao.passosSimulados == 49, "o custo total deve somar 49 movimentos");
}

static void testarVarTuring(void)
{
    char palavra[tamanhoMaximoTeste + 1];

    for (uint8_t indiceExemplo = 0; indiceExemplo < quantidadeExemplos; indiceExemplo++) {
        const ExemploLinguagem *exemplo = listaExemplos[indiceExemplo];
        for (uint32_t tamanho = 0; tamanho <= tamanhoMaximoTeste; tamanho++) {
            const uint32_t quantidadePalavras = 1u << tamanho;
            for (uint32_t mascara = 0; mascara < quantidadePalavras; mascara++) {
                montarPalavra(palavra, tamanho, mascara);
                Decisor decisor;
                iniciarDecisor(&decisor, exemplo->maquinaM, exemplo->maquinaN, palavra);
                const RespostaDecisor resposta = decidirPalavra(&decisor, limitePassosTeste);
                verificar(resposta != respostaPendente, "VAR de Turing deve terminar");
                verificar((decisor.resposta == respostaAceita) ==
                              exemplo->pertenceALinguagem(palavra),
                          "VAR de Turing deve continuar decidindo corretamente");
            }
        }
    }
}

int main(void)
{
    testarProcedimentosIa();
    testarVarianteParExemploUm();
    testarVariantesParEmTodasAsCadeias();
    testarVarTuring();
    puts("Todos os testes do decisor passaram.");
    return 0;
}
