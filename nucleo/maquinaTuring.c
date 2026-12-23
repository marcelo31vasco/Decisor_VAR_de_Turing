#include "maquinaTuring.h"

#include <stdio.h>
#include <string.h>

/* Brancos seguidos que ainda são escritos um a um na configuração; acima disso vira B^k */
enum { brancosEscritosPorExtenso = 6 };

bool estadoEhFinal(const DefinicaoMaquina *definicao, uint8_t estado)
{
    return (definicao->estadosFinais >> estado) & 1u;
}

const char *nomeEstadoAtual(const MaquinaTuring *maquina)
{
    return maquina->definicao->nomesEstados[maquina->estadoAtual];
}

const Transicao *buscarTransicao(const DefinicaoMaquina *definicao, uint8_t estado, char simbolo)
{
    for (uint8_t i = 0; i < definicao->quantidadeTransicoes; i++) {
        const Transicao *transicao = &definicao->transicoes[i];
        if (transicao->estadoAtual == estado && transicao->simboloLido == simbolo) {
            return transicao;
        }
    }
    return NULL;
}

char lerCelula(const MaquinaTuring *maquina, uint32_t posicao)
{
    if (posicao >= tamanhoMaximoFita) {
        return simboloBranco;
    }
    return maquina->fita[posicao];
}

/* Devolve false só se a máquina tentar escrever um símbolo diferente de B
 * numa célula que o simulador não guarda (fita cheia). */
static bool escreverCelula(MaquinaTuring *maquina, uint32_t posicao, char simbolo)
{
    if (posicao < tamanhoMaximoFita) {
        maquina->fita[posicao] = simbolo;
        return true;
    }
    return simbolo == simboloBranco;
}

void iniciarMaquina(MaquinaTuring *maquina, const DefinicaoMaquina *definicao, const char *palavra)
{
    maquina->definicao = definicao;
    memset(maquina->fita, simboloBranco, sizeof(maquina->fita));
    maquina->fita[0] = marcadorInicio;

    const size_t tamanhoPalavra = strlen(palavra);
    for (size_t i = 0; i < tamanhoPalavra && i + 1 < tamanhoMaximoFita; i++) {
        maquina->fita[i + 1] = palavra[i];
    }

    maquina->posicaoCabeca = 1;  /* (<, q₀, w) */
    maquina->estadoAtual = definicao->estadoInicial;
    maquina->movimentos = 0;
    maquina->simboloSemTransicao = 0;

    /* Se q₀ já está em F, a máquina aceita sem fazer nenhum movimento */
    maquina->situacao = estadoEhFinal(definicao, definicao->estadoInicial) ? situacaoAceitou
                                                                           : situacaoRodando;
}

SituacaoMaquina executarMovimento(MaquinaTuring *maquina)
{
    if (maquina->situacao != situacaoRodando) {
        return maquina->situacao;
    }

    const char simboloLido = lerCelula(maquina, maquina->posicaoCabeca);
    const Transicao *transicao = buscarTransicao(maquina->definicao, maquina->estadoAtual, simboloLido);

    if (transicao == NULL) {
        /* δ(q, a) indefinida: a máquina para, e q não está em F */
        maquina->situacao = situacaoParouSemAceitar;
        maquina->simboloSemTransicao = simboloLido;
        return maquina->situacao;
    }

    if (transicao->direcao == paraEsquerda && maquina->posicaoCabeca == 0) {
        maquina->situacao = situacaoFimAnormal;
        maquina->simboloSemTransicao = simboloLido;
        return maquina->situacao;
    }

    if (!escreverCelula(maquina, maquina->posicaoCabeca, transicao->simboloEscrito)) {
        maquina->situacao = situacaoFitaCheia;
        return maquina->situacao;
    }

    maquina->estadoAtual = transicao->proximoEstado;
    if (transicao->direcao == paraDireita) {
        maquina->posicaoCabeca++;
    } else {
        maquina->posicaoCabeca--;
    }
    maquina->movimentos++;

    if (estadoEhFinal(maquina->definicao, maquina->estadoAtual)) {
        maquina->situacao = situacaoAceitou;
    }
    return maquina->situacao;
}

/* ------------------------------------------------------------ configuração (α, q, β) */

typedef struct {
    char  *inicio;
    size_t tamanho;
    size_t usado;
} TextoEmMontagem;

static void acrescentarTexto(TextoEmMontagem *texto, const char *trecho)
{
    const size_t tamanhoTrecho = strlen(trecho);
    if (texto->usado + tamanhoTrecho + 1 > texto->tamanho) {
        return;  /* não cabe: o resto é cortado */
    }
    memcpy(texto->inicio + texto->usado, trecho, tamanhoTrecho);
    texto->usado += tamanhoTrecho;
    texto->inicio[texto->usado] = '\0';
}

static void acrescentarSimbolo(TextoEmMontagem *texto, char simbolo)
{
    const char trecho[2] = { simbolo, '\0' };
    acrescentarTexto(texto, trecho);
}

/* Escreve as células [primeira, ultima], trocando uma sequência longa de brancos por B^k */
static void acrescentarCelulas(TextoEmMontagem *texto, const MaquinaTuring *maquina,
                               uint32_t primeira, uint32_t ultima)
{
    uint32_t posicao = primeira;
    while (posicao <= ultima) {
        const char simbolo = lerCelula(maquina, posicao);
        if (simbolo != simboloBranco) {
            acrescentarSimbolo(texto, simbolo);
            posicao++;
            continue;
        }
        uint32_t fimDosBrancos = posicao;
        while (fimDosBrancos + 1 <= ultima && lerCelula(maquina, fimDosBrancos + 1) == simboloBranco) {
            fimDosBrancos++;
        }
        const uint32_t quantidadeBrancos = fimDosBrancos - posicao + 1;
        if (quantidadeBrancos <= brancosEscritosPorExtenso) {
            for (uint32_t i = 0; i < quantidadeBrancos; i++) {
                acrescentarSimbolo(texto, simboloBranco);
            }
        } else {
            char potencia[16];
            snprintf(potencia, sizeof(potencia), "B^%lu", (unsigned long)quantidadeBrancos);
            acrescentarTexto(texto, potencia);
        }
        posicao = fimDosBrancos + 1;
    }
}

static uint32_t ultimaCelulaNaoBranca(const MaquinaTuring *maquina)
{
    uint32_t ultima = 0;  /* o '<' da posição 0 nunca é B */
    for (uint32_t posicao = 0; posicao < tamanhoMaximoFita; posicao++) {
        if (maquina->fita[posicao] != simboloBranco) {
            ultima = posicao;
        }
    }
    return ultima;
}

void escreverConfiguracao(const MaquinaTuring *maquina, char *texto, size_t tamanhoTexto)
{
    if (tamanhoTexto == 0) {
        return;
    }
    TextoEmMontagem montagem = { texto, tamanhoTexto, 0 };
    texto[0] = '\0';

    const uint32_t cabeca = maquina->posicaoCabeca;
    const uint32_t ultima = ultimaCelulaNaoBranca(maquina);

    acrescentarTexto(&montagem, "(");
    if (cabeca == 0) {
        acrescentarTexto(&montagem, "ε");  /* nada à esquerda da cabeça */
    } else {
        acrescentarCelulas(&montagem, maquina, 0, cabeca - 1);
    }

    acrescentarTexto(&montagem, ", ");
    acrescentarTexto(&montagem, nomeEstadoAtual(maquina));
    acrescentarTexto(&montagem, ", ");

    /* β: da cabeça até o último símbolo não branco, com um B no fim, como nos slides */
    if (cabeca <= ultima) {
        acrescentarCelulas(&montagem, maquina, cabeca, ultima);
    }
    acrescentarSimbolo(&montagem, simboloBranco);
    acrescentarTexto(&montagem, ")");
}
