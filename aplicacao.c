#include "aplicacao.h"

#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "buzzer.h"
#include "decisor.h"
#include "exemplos.h"
#include "ledRgb.h"
#include "matrizLeds.h"
#include "procedimentos.h"
#include "telas.h"

enum {
    tamanhoMaximoPalavra = 12,
    limiteAvisoLoopN = 50,
    quantidadeProcedimentos = 4,
    duracaoTelaInicializacaoMs = 6000,
    velocidadeMinima = 6,
    velocidadeMaxima = 9
};

typedef enum {
    modoInicializacao,
    modoMontarPalavra,
    modoEscolherProcedimento,
    modoExecutar
} ModoAplicacao;

static const uint32_t intervalosMovimentoMs[] = { 80, 50, 25, 10 };
static const uint8_t velocidadeInicial = velocidadeMinima;

static const uint16_t frequenciaMovimentoM = 1400;
static const uint16_t frequenciaMovimentoN = 700;
static const uint16_t duracaoMaximaTiqueMs = 30;
static const uint16_t frequenciaClique = 1800;
static const uint16_t frequenciaErro = 220;
static const Nota melodiaAceita[] = { { 660, 90 }, { 880, 90 }, { 1320, 220 } };
static const Nota melodiaRejeita[] = { { 520, 120 }, { 390, 120 }, { 260, 260 } };

static const CorLed corMatrizM = { 0, 18, 22 };
static const CorLed corMatrizN = { 24, 0, 14 };
static const CorLed corMatrizAceita = { 0, 30, 0 };
static const CorLed corMatrizRejeita = { 30, 0, 0 };
static const CorLed corMatrizPausa = { 20, 20, 20 };

static ModoAplicacao modoAtual = modoInicializacao;
static uint8_t indiceProcedimento = 0;
static ProcedimentoSelecionado procedimentoAtual = procedimentoDIa;
static char palavra[tamanhoMaximoPalavra + 1];
static Decisor decisor;
static ProcedimentoIa procedimentoIa;
static ExecucaoVariantePar execucaoVariantePar;
static UltimoMovimento ultimoMovimento;
static SituacaoSimulacao situacao;
static absolute_time_t instanteProximoMovimento;
static absolute_time_t instanteFimInicializacao;

static uint32_t intervaloDaVelocidade(uint8_t velocidade)
{
    return intervalosMovimentoMs[velocidade - velocidadeMinima];
}

static const ExemploLinguagem *exemploAtual(void)
{
    return &exemploComecaComZero;
}

static MaquinaTuring *maquinaMAtual(void)
{
    switch (procedimentoAtual) {
        case procedimentoDIa:
        case procedimentoDPrimo:
            return &procedimentoIa.maquinaM;
        case procedimentoVariantePar:
            return &execucaoVariantePar.maquinaM;
        case procedimentoVarTuring:
        default:
            return &decisor.maquinaM;
    }
}

static MaquinaTuring *maquinaNAtual(void)
{
    switch (procedimentoAtual) {
        case procedimentoDIa:
        case procedimentoDPrimo:
            return &procedimentoIa.maquinaN;
        case procedimentoVariantePar:
            return &execucaoVariantePar.maquinaN;
        case procedimentoVarTuring:
        default:
            return &decisor.maquinaN;
    }
}

static VezMaquina vezAtual(void)
{
    switch (procedimentoAtual) {
        case procedimentoDIa:
        case procedimentoDPrimo:
            return procedimentoIa.fase == faseEsperandoN ? vezDeN : vezDeM;
        case procedimentoVariantePar:
            return execucaoVariantePar.vez;
        case procedimentoVarTuring:
        default:
            return decisor.vez;
    }
}

static RespostaDecisor respostaAtual(void)
{
    switch (procedimentoAtual) {
        case procedimentoDIa:
        case procedimentoDPrimo:
            return procedimentoIa.resposta;
        case procedimentoVariantePar:
            return execucaoVariantePar.resposta;
        case procedimentoVarTuring:
        default:
            return decisor.resposta;
    }
}

static bool simulacaoTerminou(void)
{
    return situacao.semResposta || respostaAtual() != respostaPendente;
}

static void atualizarSituacao(void)
{
    const MaquinaTuring *maquinaM = maquinaMAtual();
    const MaquinaTuring *maquinaN = maquinaNAtual();
    const RespostaDecisor resposta = respostaAtual();

    situacao.procedimento = procedimentoAtual;
    situacao.resposta = resposta;
    situacao.vez = vezAtual();
    situacao.tamanhoPalavra = (uint32_t)strlen(palavra);
    situacao.prazoIa = calcularPrazoIa(situacao.tamanhoPalavra);
    situacao.movimentosN = maquinaN->movimentos;
    situacao.avisoLoopN = procedimentoAtual == procedimentoDIa &&
                          procedimentoIa.fase == faseEsperandoN &&
                          resposta == respostaPendente &&
                          maquinaN->movimentos >= limiteAvisoLoopN;
    situacao.respostaConfere = resposta != respostaPendente &&
        (resposta == respostaAceita) == exemploAtual()->pertenceALinguagem(palavra);
    situacao.respostaDPrimoErrada = procedimentoAtual == procedimentoDPrimo &&
                                    resposta != respostaPendente &&
                                    !situacao.respostaConfere;

    if (procedimentoAtual == procedimentoVarTuring) {
        situacao.sinal = decisor.sinal;
        situacao.rodadaProcedimento = decisor.rodada;
        situacao.faseIa = faseSimulandoM;
        situacao.passosSimulados = 0;
        situacao.passosMSimulados = 0;
        situacao.passosNSimulados = 0;
        situacao.mostrandoReinicio = false;
    } else if (procedimentoAtual == procedimentoDIa || procedimentoAtual == procedimentoDPrimo) {
        situacao.faseIa = procedimentoIa.fase;
        situacao.sinal = sinalNenhum;
        if (resposta == respostaAceita) {
            situacao.sinal = procedimentoIa.maquinaM.situacao == situacaoAceitou
                                 ? sinalMAceitou
                                 : sinalNParou;
        } else if (resposta == respostaRejeita) {
            situacao.sinal = procedimentoAtual == procedimentoDPrimo
                                 ? sinalMParou
                                 : sinalNAceitou;
        } else if (resposta == respostaInterrompida) {
            situacao.sinal = sinalLimiteSimulador;
        }
        situacao.rodadaProcedimento = 0;
        situacao.passosSimulados = 0;
        situacao.passosMSimulados = 0;
        situacao.passosNSimulados = 0;
        situacao.mostrandoReinicio = false;
    } else {
        situacao.faseIa = faseTerminou;
        situacao.sinal = sinalNenhum;
        if (resposta == respostaAceita) {
            situacao.sinal = sinalMAceitou;
        } else if (resposta == respostaRejeita) {
            situacao.sinal = sinalNAceitou;
        } else if (resposta == respostaInterrompida) {
            situacao.sinal = sinalLimiteSimulador;
        }
        situacao.rodadaProcedimento = execucaoVariantePar.rodada;
        situacao.passoNaRodada = execucaoVariantePar.passoNaRodada;
        situacao.passosSimulados = execucaoVariantePar.passosSimulados;
        situacao.passosMSimulados = execucaoVariantePar.passosMSimulados;
        situacao.passosNSimulados = execucaoVariantePar.passosNSimulados;
        situacao.mostrandoReinicio = execucaoVariantePar.mostrandoReinicio;
    }

    if (resposta == respostaAceita && procedimentoAtual == procedimentoVarTuring &&
        maquinaM->situacao == situacaoAceitou && maquinaM->movimentos <= situacao.prazoIa) {
        situacao.prazoIaEstourado = false;
    }
}

static void escreverConfiguracaoNaSerial(const char *rotulo, const MaquinaTuring *maquina)
{
    char configuracao[tamanhoTextoConfiguracao];
    escreverConfiguracao(maquina, configuracao, sizeof(configuracao));
    printf("%s %s\n", rotulo, configuracao);
}

static void escreverInicioNaSerial(void)
{
    const MaquinaTuring *maquinaM = maquinaMAtual();
    const MaquinaTuring *maquinaN = maquinaNAtual();
    const char *cadeia = palavra[0] ? palavra : "ε";

    switch (procedimentoAtual) {
        case procedimentoDIa:
            printf("\n=== D da IA (item a) · w = %s · %s ===\n", cadeia, exemploAtual()->titulo);
            printf("D (IA): fase 1 — M por até %lu passos\n",
                   (unsigned long)situacao.prazoIa);
            break;
        case procedimentoDPrimo:
            printf("\n=== D′ (item b) · w = %s · %s ===\n", cadeia, exemploAtual()->titulo);
            printf("D′: fase 1 — M por até %lu passos\n",
                   (unsigned long)situacao.prazoIa);
            break;
        case procedimentoVariantePar:
            printf("\n=== Variante par · w = %s · %s ===\n", cadeia, exemploAtual()->titulo);
            printf("variante par: rodada 1 — inicia M e N do zero\n");
            break;
        case procedimentoVarTuring:
        default:
            printf("\n=== VAR de Turing · w = %s · %s ===\n", cadeia, exemploAtual()->titulo);
            break;
    }
    printf("%s\n", exemploAtual()->linguagem);
    escreverConfiguracaoNaSerial("início   M:", maquinaM);
    escreverConfiguracaoNaSerial("início   N:", maquinaN);
}

static void escreverMovimentoNaSerial(void)
{
    const MaquinaTuring *maquina = ultimoMovimento.quem == vezDeM
                                       ? maquinaMAtual()
                                       : maquinaNAtual();
    const char *nome = maquina->definicao->nome;
    if (ultimoMovimento.transicao == NULL) {
        printf("rodada %lu %s: (%s, %c) indefinida -> %s parou sem aceitar\n",
               (unsigned long)ultimoMovimento.rodada, nome,
               maquina->definicao->nomesEstados[ultimoMovimento.estadoAntes],
               ultimoMovimento.simboloLido, nome);
        return;
    }
    char rotulo[32];
    snprintf(rotulo, sizeof(rotulo), "rodada %lu %s: ⊢",
             (unsigned long)ultimoMovimento.rodada, nome);
    escreverConfiguracaoNaSerial(rotulo, maquina);
}

static void escreverRespostaNaSerial(void)
{
    const RespostaDecisor resposta = respostaAtual();
    const char *cadeia = palavra[0] ? palavra : "ε";

    if (resposta == respostaInterrompida) {
        printf("procedimento interrompido: a fita do simulador encheu\n");
        return;
    }
    if (situacao.semResposta) {
        printf("D não parou: ficou esperando N; sem resposta observada\n");
        return;
    }
    if (procedimentoAtual == procedimentoDPrimo) {
        printf("D′ REJEITA w = %s: %s\n", cadeia,
               situacao.respostaDPrimoErrada ? "ERRADO: w pertence a L" : "certo");
        return;
    }
    if (procedimentoAtual == procedimentoDIa) {
        printf("D da IA %s w = %s (%s)\n",
               resposta == respostaAceita ? "ACEITA" : "REJEITA", cadeia,
               descricaoSinal(situacao.sinal));
        return;
    }
    if (procedimentoAtual == procedimentoVariantePar) {
        printf("variante par %s w = %s na rodada %lu\n",
               resposta == respostaAceita ? "ACEITA" : "REJEITA", cadeia,
               (unsigned long)execucaoVariantePar.rodada);
        printf("passos simulados: %lu (M: %lu, N: %lu)\n",
               (unsigned long)execucaoVariantePar.passosSimulados,
               (unsigned long)execucaoVariantePar.passosMSimulados,
               (unsigned long)execucaoVariantePar.passosNSimulados);
        return;
    }

    printf("VAR de Turing %s w = %s na rodada %lu (%s: %s; %s)\n",
           resposta == respostaAceita ? "ACEITA" : "REJEITA", cadeia,
           (unsigned long)decisor.rodada, nomeSinal(decisor.sinal),
           descricaoSinal(decisor.sinal), conclusaoSinal(decisor.sinal));
    printf("movimentos: M = %lu, N = %lu\n",
           (unsigned long)decisor.maquinaM.movimentos,
           (unsigned long)decisor.maquinaN.movimentos);
}

static void irParaPalavra(void)
{
    modoAtual = modoMontarPalavra;
    acenderLedRgb(ledApagado);
    mostrarPalavraNaMatriz(palavra);
    mostrarTelaPalavra(exemploAtual(), palavra, tamanhoMaximoPalavra);
}

static void irParaProcedimentos(void)
{
    modoAtual = modoEscolherProcedimento;
    mostrarTelaProcedimentos(indiceProcedimento, palavra);
}

static void atualizarExecucaoNaTela(void)
{
    situacao.somLigado = somEstaLigado();
    atualizarSituacao();
    atualizarTelaExecucao(maquinaMAtual(), maquinaNAtual(), vezAtual(),
                          &ultimoMovimento, &situacao);
}

static void definirSinalFinal(void)
{
    const RespostaDecisor resposta = respostaAtual();
    const MaquinaTuring *maquinaM = maquinaMAtual();
    const MaquinaTuring *maquinaN = maquinaNAtual();

    if (resposta == respostaInterrompida) {
        situacao.sinal = sinalLimiteSimulador;
    } else if (maquinaM->situacao == situacaoAceitou) {
        situacao.sinal = sinalMAceitou;
    } else if (maquinaN->situacao == situacaoAceitou) {
        situacao.sinal = sinalNAceitou;
    } else if (procedimentoAtual == procedimentoDIa) {
        situacao.sinal = sinalNParou;
    } else {
        situacao.sinal = sinalMParou;
    }
}

static void anunciarResposta(void)
{
    const RespostaDecisor resposta = respostaAtual();
    const bool aceitou = resposta == respostaAceita;
    const bool estaEmL = exemploAtual()->pertenceALinguagem(palavra);

    definirSinalFinal();
    situacao.respostaConfere = aceitou == estaEmL;
    situacao.respostaDPrimoErrada = procedimentoAtual == procedimentoDPrimo &&
                                    !situacao.respostaConfere;

    if (resposta == respostaInterrompida) {
        acenderLedRgb(ledApagado);
        mostrarDesenhoNaMatriz(desenhoPausa, corMatrizPausa);
    } else if (aceitou) {
        acenderLedRgb(ledVerde);
        mostrarDesenhoNaMatriz(desenhoCerto, corMatrizAceita);
        tocarMelodia(melodiaAceita, sizeof(melodiaAceita) / sizeof(melodiaAceita[0]));
    } else {
        acenderLedRgb(ledVermelho);
        mostrarDesenhoNaMatriz(desenhoErrado, corMatrizRejeita);
        tocarMelodia(melodiaRejeita, sizeof(melodiaRejeita) / sizeof(melodiaRejeita[0]));
    }

    atualizarSituacao();
    escreverRespostaNaSerial();
    atualizarExecucaoNaTela();
}

static void registrarUltimoMovimento(VezMaquina quem, uint32_t rodada,
                                     const MaquinaTuring *maquina)
{
    ultimoMovimento.existe = true;
    ultimoMovimento.quem = quem;
    ultimoMovimento.rodada = rodada;
    ultimoMovimento.estadoAntes = maquina->estadoAtual;
    ultimoMovimento.simboloLido = lerCelula(maquina, maquina->posicaoCabeca);
    ultimoMovimento.transicao = buscarTransicao(maquina->definicao, maquina->estadoAtual,
                                                ultimoMovimento.simboloLido);
}

static void registrarMudancasDoProcedimento(FaseProcedimentoIa faseAnterior,
                                             uint32_t rodadaAnterior,
                                             uint32_t movimentosMAntes)
{
    if (procedimentoAtual == procedimentoVarTuring &&
        !situacao.prazoIaEstourado &&
        movimentosMAntes < situacao.prazoIa &&
        decisor.maquinaM.movimentos >= situacao.prazoIa &&
        decisor.maquinaM.situacao != situacaoAceitou) {
        situacao.prazoIaEstourado = true;
        printf("rodada %lu: M fez 2^|w| = %lu passos sem aceitar (prazo da IA)\n",
               (unsigned long)decisor.rodada, (unsigned long)situacao.prazoIa);
    }

    if ((procedimentoAtual == procedimentoDIa || procedimentoAtual == procedimentoDPrimo) &&
        procedimentoIa.fase != faseAnterior) {
        if (procedimentoIa.fase == faseEsperandoN) {
            if (procedimentoIa.maquinaM.movimentos >= situacao.prazoIa) {
                printf("D (IA): fase 2 — N até parar\n");
            } else {
                printf("D (IA): M parou sem aceitar; fase 2 — N até parar\n");
            }
        } else if (procedimentoAtual == procedimentoDPrimo &&
                   procedimentoIa.resposta == respostaRejeita) {
            printf(procedimentoIa.maquinaM.movimentos >= situacao.prazoIa
                       ? "D′: prazo esgotado, rejeita\n"
                       : "D′: M parou antes do prazo, rejeita\n");
        }
    }

    if (procedimentoAtual == procedimentoVariantePar &&
        execucaoVariantePar.rodada != rodadaAnterior) {
        printf("variante par: rodada %lu — recomeça M e N\n",
               (unsigned long)execucaoVariantePar.rodada);
    }
}

static void darPassoAtual(void)
{
    if (simulacaoTerminou()) {
        return;
    }

    const VezMaquina quem = vezAtual();
    MaquinaTuring *maquina = quem == vezDeM ? maquinaMAtual() : maquinaNAtual();
    const bool maquinaRodando = maquina->situacao == situacaoRodando;
    const FaseProcedimentoIa faseAnterior = procedimentoIa.fase;
    const uint32_t rodadaAnterior = procedimentoAtual == procedimentoVariantePar
                                       ? execucaoVariantePar.rodada
                                       : 0;
    const uint32_t movimentosMAntes = maquinaMAtual()->movimentos;
    const uint32_t movimentosDoPassoAntes = maquina->movimentos;
    bool tentativa = maquinaRodando;
    bool moveu = false;
    uint32_t rodadaMovimento = 0;

    if (procedimentoAtual == procedimentoVarTuring) {
        rodadaMovimento = decisor.rodada;
    } else if (procedimentoAtual == procedimentoVariantePar) {
        rodadaMovimento = execucaoVariantePar.rodada;
        tentativa = maquinaRodando && !execucaoVariantePar.mostrandoReinicio &&
                    maquina->movimentos < execucaoVariantePar.rodada;
    } else {
        rodadaMovimento = maquina->movimentos + 1;
    }
    if (tentativa) {
        registrarUltimoMovimento(quem, rodadaMovimento, maquina);
    }

    if (procedimentoAtual == procedimentoVarTuring) {
        executarMeiaRodada(&decisor);
        moveu = maquina->movimentos > movimentosDoPassoAntes;
    } else if (procedimentoAtual == procedimentoVariantePar) {
        executarPassoVariantePar(&execucaoVariantePar, palavra);
        moveu = maquina->movimentos > movimentosDoPassoAntes;
    } else {
        executarPassoIa(&procedimentoIa);
        moveu = maquina->movimentos > movimentosDoPassoAntes;
    }

    registrarMudancasDoProcedimento(faseAnterior, rodadaAnterior, movimentosMAntes);
    if (tentativa) {
        escreverMovimentoNaSerial();
    }

    if (moveu) {
        const uint32_t intervalo = intervaloDaVelocidade(situacao.velocidade);
        const uint16_t duracaoTique = (uint16_t)(intervalo / 2 < duracaoMaximaTiqueMs
                                                    ? intervalo / 2
                                                    : duracaoMaximaTiqueMs);
        tocarNota(quem == vezDeM ? frequenciaMovimentoM : frequenciaMovimentoN,
                  duracaoTique);
        mostrarDesenhoNaMatriz(quem == vezDeM ? desenhoLetraM : desenhoLetraN,
                               quem == vezDeM ? corMatrizM : corMatrizN);
    }

    if (simulacaoTerminou()) {
        anunciarResposta();
    } else {
        atualizarExecucaoNaTela();
    }
}

static void comecarExecucao(void)
{
    const uint8_t velocidade = situacao.velocidade == 0 ? velocidadeInicial : situacao.velocidade;
    memset(&situacao, 0, sizeof(situacao));
    situacao.velocidade = velocidade;
    situacao.velocidadeMaxima = velocidadeMaxima;
    situacao.somLigado = somEstaLigado();
    situacao.procedimento = procedimentoAtual;
    situacao.prazoIa = calcularPrazoIa((uint32_t)strlen(palavra));
    situacao.faseIa = faseSimulandoM;

    switch (procedimentoAtual) {
        case procedimentoDIa:
            iniciarProcedimentoIa(&procedimentoIa, exemploAtual()->maquinaM,
                                  exemploAtual()->maquinaN, palavra, false);
            break;
        case procedimentoDPrimo:
            iniciarProcedimentoIa(&procedimentoIa, exemploAtual()->maquinaM,
                                  exemploAtual()->maquinaN, palavra, true);
            break;
        case procedimentoVariantePar:
            iniciarVariantePar(&execucaoVariantePar, exemploAtual()->maquinaM,
                               exemploAtual()->maquinaN, palavra);
            break;
        case procedimentoVarTuring:
        default:
            iniciarDecisor(&decisor, exemploAtual()->maquinaM, exemploAtual()->maquinaN, palavra);
            break;
    }

    modoAtual = modoExecutar;
    memset(&ultimoMovimento, 0, sizeof(ultimoMovimento));
    instanteProximoMovimento = make_timeout_time_ms(intervaloDaVelocidade(velocidade));
    acenderLedRgb(ledAzul);
    apagarMatrizLeds();
    mostrarTelaExecucao(palavra, procedimentoAtual);
    atualizarSituacao();
    escreverInicioNaSerial();

    if (simulacaoTerminou()) {
        anunciarResposta();
    } else {
        atualizarExecucaoNaTela();
    }
}

static void acrescentarSimbolo(char simbolo)
{
    const size_t tamanho = strlen(palavra);
    if (tamanho >= tamanhoMaximoPalavra) {
        tocarNota(frequenciaErro, 120);
        return;
    }
    palavra[tamanho] = simbolo;
    palavra[tamanho + 1] = '\0';
    tocarNota(simbolo == '0' ? 900 : 1300, 20);
    irParaPalavra();
}

static void tratarEventoNaPalavra(EventoEntrada evento)
{
    switch (evento) {
        case eventoBotaoA:
            acrescentarSimbolo('0');
            break;
        case eventoBotaoB:
            acrescentarSimbolo('1');
            break;
        case eventoJoystickEsquerda: {
            const size_t tamanho = strlen(palavra);
            if (tamanho > 0) {
                palavra[tamanho - 1] = '\0';
                tocarNota(500, 20);
            }
            irParaPalavra();
            break;
        }
        case eventoJoystickBaixo:
            palavra[0] = '\0';
            tocarNota(400, 40);
            irParaPalavra();
            break;
        case eventoBotaoJoystick:
        case eventoJoystickDireita:
            tocarNota(frequenciaClique, 15);
            irParaProcedimentos();
            break;
        default:
            break;
    }
}

static void tratarEventoNaEscolhaDoProcedimento(EventoEntrada evento)
{
    switch (evento) {
        case eventoJoystickCima:
            indiceProcedimento = (uint8_t)((indiceProcedimento + quantidadeProcedimentos - 1) %
                                             quantidadeProcedimentos);
            mostrarTelaProcedimentos(indiceProcedimento, palavra);
            tocarNota(frequenciaClique, 15);
            break;
        case eventoJoystickBaixo:
            indiceProcedimento = (uint8_t)((indiceProcedimento + 1) % quantidadeProcedimentos);
            mostrarTelaProcedimentos(indiceProcedimento, palavra);
            tocarNota(frequenciaClique, 15);
            break;
        case eventoBotaoA:
        case eventoBotaoJoystick:
        case eventoJoystickDireita:
            procedimentoAtual = (ProcedimentoSelecionado)indiceProcedimento;
            comecarExecucao();
            break;
        default:
            break;
    }
}

static void tratarEventoNaExecucao(EventoEntrada evento)
{
    const bool terminou = simulacaoTerminou();
    switch (evento) {
        case eventoBotaoA:
            if (terminou) {
                comecarExecucao();
                return;
            }
            situacao.pausado = !situacao.pausado;
            if (situacao.pausado) {
                mostrarDesenhoNaMatriz(desenhoPausa, corMatrizPausa);
            }
            instanteProximoMovimento = make_timeout_time_ms(
                intervaloDaVelocidade(situacao.velocidade));
            break;
        case eventoJoystickCima:
            if (terminou) {
                rolarResultado(false);
                return;
            }
            if (situacao.velocidade < velocidadeMaxima) {
                situacao.velocidade++;
            }
            break;
        case eventoJoystickBaixo:
            if (terminou) {
                rolarResultado(true);
                return;
            }
            if (situacao.velocidade > velocidadeMinima) {
                situacao.velocidade--;
            }
            break;
        case eventoJoystickDireita:
            if (situacao.pausado && !terminou) {
                darPassoAtual();
                return;
            }
            break;
        case eventoBotaoJoystick:
            definirSomLigado(!somEstaLigado());
            break;
        default:
            return;
    }
    atualizarExecucaoNaTela();
}

void iniciarAplicacao(void)
{
    situacao.velocidade = velocidadeInicial;
    situacao.velocidadeMaxima = velocidadeMaxima;
    situacao.somLigado = somEstaLigado();
    palavra[0] = '\0';
    modoAtual = modoInicializacao;
    instanteFimInicializacao = make_timeout_time_ms(duracaoTelaInicializacaoMs);
    mostrarTelaInicializacao();
}

void tratarEventoEntrada(EventoEntrada evento)
{
    if (evento == eventoNenhum || modoAtual == modoInicializacao) {
        return;
    }
    if (evento == eventoBotaoB) {
        switch (modoAtual) {
            case modoEscolherProcedimento:
                irParaPalavra();
                return;
            case modoExecutar:
                if (procedimentoAtual == procedimentoDIa &&
                    procedimentoIa.fase == faseEsperandoN &&
                    procedimentoIa.resposta == respostaPendente &&
                    !situacao.semResposta) {
                    situacao.semResposta = true;
                    situacao.pausado = true;
                    escreverRespostaNaSerial();
                    atualizarExecucaoNaTela();
                    return;
                }
                indiceProcedimento = (uint8_t)procedimentoAtual;
                irParaProcedimentos();
                return;
            case modoMontarPalavra:
                break;
        }
    }
    switch (modoAtual) {
        case modoMontarPalavra:
            tratarEventoNaPalavra(evento);
            break;
        case modoEscolherProcedimento:
            tratarEventoNaEscolhaDoProcedimento(evento);
            break;
        case modoExecutar:
            tratarEventoNaExecucao(evento);
            break;
        case modoInicializacao:
            break;
    }
}

void avancarSimulacao(void)
{
    if (modoAtual == modoInicializacao) {
        if (absolute_time_diff_us(instanteFimInicializacao, get_absolute_time()) >= 0) {
            irParaPalavra();
        }
        return;
    }
    if (modoAtual != modoExecutar || situacao.pausado || simulacaoTerminou()) {
        return;
    }
    if (absolute_time_diff_us(instanteProximoMovimento, get_absolute_time()) < 0) {
        return;
    }
    instanteProximoMovimento = make_timeout_time_ms(intervaloDaVelocidade(situacao.velocidade));
    darPassoAtual();
}
