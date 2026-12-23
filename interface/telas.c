#include "telas.h"

#include <stdio.h>
#include <string.h>

#include "cores.h"
#include "displayST7789.h"
#include "fontes.h"
#include "lvgl.h"

/* Medidas em pixels, para a tela em pé de 240 x 320 */
enum {
    alturaBarraTitulo         = 32,
    margemLateral             = 8,
    quantidadeProcedimentos   = 4,
    posicaoPrimeiroProcedimento = 58,
    alturaCartaoProcedimento  = 48,
    espacoProcedimentos       = 3,
    quantidadeCelulasVisiveis = 11,
    larguraCelula             = 20,
    alturaCelula              = 30,
    celulasAntesDaCabeca      = 2,   /* a janela da fita anda para a cabeça ficar sempre à vista */
    celulasDepoisDaCabeca     = 2,
    posicaoBlocoM             = 58,
    posicaoBlocoN             = 134,
    posicaoLinhaRodada        = 198,
    posicaoLinhaPrazo         = 216,
    posicaoLinhaMovimento     = 234,
    posicaoLinhaConfiguracao  = 252,
    posicaoDicasExecucao      = 273,
    posicaoResultado          = 208,
    passoRolagemResultado     = 24,
    tamanhoTextoTela          = 2 * tamanhoTextoConfiguracao + 16  /* cabem duas configurações */
};

static const int32_t inicioCelulasX = (larguraTela - quantidadeCelulasVisiveis * larguraCelula) / 2;
static const int32_t larguraUtil = larguraTela - 2 * margemLateral;

/* ------------------------------------------------------------------ objetos das telas */

static struct {
    lv_obj_t *tela;
} telaInicializacao;

/* Uma fita na tela: o nome da máquina, o estado e uma janela de 11 células */
typedef struct {
    lv_obj_t *etiquetaNome;
    lv_obj_t *rotuloNome;
    lv_obj_t *rotuloInformacao;
    lv_obj_t *celulas[quantidadeCelulasVisiveis];
    lv_obj_t *simbolos[quantidadeCelulasVisiveis];
    lv_obj_t *marcadorCabeca;
    uint32_t  corMaquina;
    uint32_t  inicioJanela;
} VisaoFita;

static struct {
    lv_obj_t *tela;
    lv_obj_t *rotuloTitulo;
    lv_obj_t *rotuloLinguagem;
    lv_obj_t *rotuloComentarioM;
    lv_obj_t *rotuloComentarioN;
    lv_obj_t *rotuloPalavra;
    lv_obj_t *rotuloTamanho;
} telaPalavra;

static struct {
    lv_obj_t *tela;
    lv_obj_t *rotuloPalavra;
    lv_obj_t *cartoes[quantidadeProcedimentos];
    lv_obj_t *titulos[quantidadeProcedimentos];
    lv_obj_t *descricoes[quantidadeProcedimentos];
} telaProcedimentos;

static struct {
    lv_obj_t *tela;
    lv_obj_t *rotuloTitulo;
    lv_obj_t *rotuloPalavra;
    lv_obj_t *rotuloVelocidade;
    VisaoFita visaoM;
    VisaoFita visaoN;
    lv_obj_t *rotuloRodada;
    lv_obj_t *rotuloPrazo;
    lv_obj_t *rotuloMovimento;
    lv_obj_t *rotuloConfiguracao;
    lv_obj_t *rotuloDicas;
    lv_obj_t *caixaResultado;
    lv_obj_t *rotuloResposta;
    lv_obj_t *rotuloRolarResultado;
    lv_obj_t *rotuloSinal;
    lv_obj_t *rotuloMotivo;
    lv_obj_t *rotuloConclusao;
    lv_obj_t *rotuloDicasResultado;
} telaExecucao;

/* ------------------------------------------------------------------ ajudantes */

static lv_obj_t *criarTela(void)
{
    lv_obj_t *tela = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(tela, lv_color_hex(corFundo), 0);
    lv_obj_set_style_bg_opa(tela, LV_OPA_COVER, 0);
    lv_obj_remove_flag(tela, LV_OBJ_FLAG_SCROLLABLE);
    return tela;
}

static lv_obj_t *criarTexto(lv_obj_t *pai, const lv_font_t *fonte, uint32_t cor, const char *texto)
{
    lv_obj_t *rotulo = lv_label_create(pai);
    lv_obj_set_style_text_font(rotulo, fonte, 0);
    lv_obj_set_style_text_color(rotulo, lv_color_hex(cor), 0);
    lv_label_set_text(rotulo, texto);
    return rotulo;
}

/* Texto de uma linha só, com largura fixa: o que não couber termina em "..." */
static lv_obj_t *criarTextoLinha(lv_obj_t *pai, const lv_font_t *fonte, uint32_t cor,
                                 int32_t x, int32_t y, int32_t largura)
{
    lv_obj_t *rotulo = criarTexto(pai, fonte, cor, "");
    lv_label_set_long_mode(rotulo, LV_LABEL_LONG_DOT);
    lv_obj_set_size(rotulo, largura, lv_font_get_line_height(fonte));
    lv_obj_set_pos(rotulo, x, y);
    return rotulo;
}

static lv_obj_t *criarTextoEnvoltura(lv_obj_t *pai, const lv_font_t *fonte, uint32_t cor,
                                     int32_t x, int32_t y, int32_t largura, int32_t altura)
{
    lv_obj_t *rotulo = criarTexto(pai, fonte, cor, "");
    lv_label_set_long_mode(rotulo, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(rotulo, largura, altura);
    lv_obj_set_pos(rotulo, x, y);
    return rotulo;
}

static lv_obj_t *criarCaixa(lv_obj_t *pai, int32_t x, int32_t y, int32_t largura, int32_t altura,
                            uint32_t corPreenchimento, uint32_t corBorda, int32_t raio)
{
    lv_obj_t *caixa = lv_obj_create(pai);
    lv_obj_remove_style_all(caixa);
    lv_obj_set_pos(caixa, x, y);
    lv_obj_set_size(caixa, largura, altura);
    lv_obj_set_style_bg_color(caixa, lv_color_hex(corPreenchimento), 0);
    lv_obj_set_style_bg_opa(caixa, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(caixa, lv_color_hex(corBorda), 0);
    lv_obj_set_style_border_width(caixa, 1, 0);
    lv_obj_set_style_radius(caixa, raio, 0);
    lv_obj_remove_flag(caixa, LV_OBJ_FLAG_SCROLLABLE);
    return caixa;
}

static lv_obj_t *criarBarraTitulo(lv_obj_t *tela, const lv_font_t *fonte)
{
    lv_obj_t *barra = criarCaixa(tela, 0, 0, larguraTela, alturaBarraTitulo, corBarraTitulo, corBarraTitulo, 0);
    lv_obj_t *rotulo = criarTextoLinha(barra, fonte, corTexto, margemLateral, 0, larguraUtil);
    lv_obj_align(rotulo, LV_ALIGN_LEFT_MID, margemLateral, 0);
    return rotulo;
}

/* Só troca (e só manda redesenhar) quando o texto muda de verdade */
static void trocarTexto(lv_obj_t *rotulo, const char *texto)
{
    if (strcmp(lv_label_get_text(rotulo), texto) != 0) {
        lv_label_set_text(rotulo, texto);
    }
}

static void trocarCorFundo(lv_obj_t *objeto, uint32_t cor)
{
    if (!lv_color_eq(lv_obj_get_style_bg_color(objeto, 0), lv_color_hex(cor))) {
        lv_obj_set_style_bg_color(objeto, lv_color_hex(cor), 0);
    }
}

static void trocarCorTexto(lv_obj_t *objeto, uint32_t cor)
{
    if (!lv_color_eq(lv_obj_get_style_text_color(objeto, 0), lv_color_hex(cor))) {
        lv_obj_set_style_text_color(objeto, lv_color_hex(cor), 0);
    }
}

static void trocarFonteTexto(lv_obj_t *objeto, const lv_font_t *fonte)
{
    if (lv_obj_get_style_text_font(objeto, 0) != fonte) {
        lv_obj_set_style_text_font(objeto, fonte, 0);
    }
}

static void trocarCorBorda(lv_obj_t *objeto, uint32_t cor, int32_t largura)
{
    if (!lv_color_eq(lv_obj_get_style_border_color(objeto, 0), lv_color_hex(cor))) {
        lv_obj_set_style_border_color(objeto, lv_color_hex(cor), 0);
    }
    if (lv_obj_get_style_border_width(objeto, 0) != largura) {
        lv_obj_set_style_border_width(objeto, largura, 0);
    }
}

static void mostrarObjeto(lv_obj_t *objeto, bool visivel)
{
    if (visivel) {
        lv_obj_remove_flag(objeto, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(objeto, LV_OBJ_FLAG_HIDDEN);
    }
}

static void carregarTela(lv_obj_t *tela)
{
    if (lv_screen_active() != tela) {
        lv_screen_load(tela);
        lv_refr_now(NULL);
    }
}

/* "01", ou ε para a cadeia vazia */
static const char *textoDaPalavra(const char *palavra)
{
    return palavra[0] != '\0' ? palavra : "ε";
}

static void criarTelaInicializacao(void)
{
    telaInicializacao.tela = criarTela();

    lv_obj_t *titulo = criarTexto(telaInicializacao.tela, fontePalavra, corTexto,
                                  "VAR de Turing");
    lv_obj_align(titulo, LV_ALIGN_TOP_MID, 0, 62);

    lv_obj_t *subtitulo = criarTexto(telaInicializacao.tela, fonteTexto, corDestaque,
                                     "Questão 5");
    lv_obj_align(subtitulo, LV_ALIGN_TOP_MID, 0, 108);

    lv_obj_t *fita = criarCaixa(telaInicializacao.tela, 27, 154, 186, 72,
                                corCartao, corBordaCartao, 10);
    static const char *const simbolos[] = { "0", "1", "0" };
    for (uint8_t indice = 0; indice < 3; indice++) {
        lv_obj_t *celula = criarCaixa(fita, 27 + indice * 46, 18, 38, 38,
                                      corCelula, corMaquinaM, 5);
        lv_obj_t *simbolo = criarTexto(celula, fonteTitulo, corTexto, simbolos[indice]);
        lv_obj_center(simbolo);
    }

    lv_obj_t *maquinaM = criarTexto(telaInicializacao.tela, fonteTitulo, corMaquinaM, "M");
    lv_obj_align(maquinaM, LV_ALIGN_TOP_MID, -42, 244);
    lv_obj_t *seta = criarTexto(telaInicializacao.tela, fonteTitulo, corTextoApoio, "→");
    lv_obj_align(seta, LV_ALIGN_TOP_MID, 0, 244);
    lv_obj_t *maquinaN = criarTexto(telaInicializacao.tela, fonteTitulo, corMaquinaN, "N");
    lv_obj_align(maquinaN, LV_ALIGN_TOP_MID, 42, 244);

    lv_obj_t *rodape = criarTexto(telaInicializacao.tela, fonteDica, corTextoApoio,
                                  "BitDogLab · Pico W");
    lv_obj_align(rodape, LV_ALIGN_BOTTOM_MID, 0, -24);
}

void mostrarTelaInicializacao(void)
{
    carregarTela(telaInicializacao.tela);
}

/* ------------------------------------------------------------------ tela 2: palavra */

static void criarTelaPalavra(void)
{
    telaPalavra.tela = criarTela();
    telaPalavra.rotuloTitulo = criarBarraTitulo(telaPalavra.tela, fonteTitulo);

    telaPalavra.rotuloLinguagem = criarTextoLinha(telaPalavra.tela, fonteTexto, corDestaque,
                                                  margemLateral, 40, larguraUtil);
    telaPalavra.rotuloComentarioM = criarTextoLinha(telaPalavra.tela, fonteDica, corMaquinaM,
                                                    margemLateral, 64, larguraUtil);
    telaPalavra.rotuloComentarioN = criarTextoLinha(telaPalavra.tela, fonteDica, corMaquinaN,
                                                    margemLateral, 82, larguraUtil);

    lv_obj_t *caixa = criarCaixa(telaPalavra.tela, margemLateral, 108, larguraUtil, 76,
                                 corCartao, corBordaCartao, 8);
    lv_obj_t *rotuloW = criarTexto(caixa, fonteTexto, corTextoApoio, "w =");
    lv_obj_set_pos(rotuloW, 8, 4);
    telaPalavra.rotuloPalavra = criarTexto(caixa, fontePalavra, corTexto, "");
    lv_obj_align(telaPalavra.rotuloPalavra, LV_ALIGN_CENTER, 0, 10);

    telaPalavra.rotuloTamanho = criarTextoLinha(telaPalavra.tela, fonteTexto, corTextoApoio,
                                                margemLateral, 190, larguraUtil);

    lv_obj_t *dicas = criarTexto(telaPalavra.tela, fonteDica, corTextoApoio,
                                 "A: põe 0          B: põe 1\n"
                                 LV_SYMBOL_LEFT " apaga o último   " LV_SYMBOL_DOWN " limpa w\n"
                                 LV_SYMBOL_RIGHT " escolhe o procedimento");
    lv_obj_set_pos(dicas, margemLateral, 226);
}

void mostrarTelaPalavra(const ExemploLinguagem *exemplo, const char *palavra, uint8_t tamanhoMaximo)
{
    char texto[tamanhoTextoTela];

    trocarTexto(telaPalavra.rotuloTitulo, exemplo->titulo);
    trocarTexto(telaPalavra.rotuloLinguagem, exemplo->linguagem);
    trocarTexto(telaPalavra.rotuloComentarioM, exemplo->comentarioM);
    trocarTexto(telaPalavra.rotuloComentarioN, exemplo->comentarioN);

    snprintf(texto, sizeof(texto), "%s_", palavra);
    trocarTexto(telaPalavra.rotuloPalavra, palavra[0] != '\0' ? texto : "ε");
    lv_obj_align(telaPalavra.rotuloPalavra, LV_ALIGN_CENTER, 0, 10);

    if (palavra[0] == '\0') {
        snprintf(texto, sizeof(texto), "|w| = 0: a cadeia vazia");
    } else {
        snprintf(texto, sizeof(texto), "|w| = %u   (máximo %u)", (unsigned)strlen(palavra),
                 (unsigned)tamanhoMaximo);
    }
    trocarTexto(telaPalavra.rotuloTamanho, texto);
    carregarTela(telaPalavra.tela);
}

/* ------------------------------------------------------------------ tela 3: procedimentos */

static void criarTelaProcedimentos(void)
{
    static const char *const titulos[quantidadeProcedimentos] = {
        "D da IA (item a)",
        "D′ (item b)",
        "VAR de Turing (item c)",
        "Variante par"
    };
    static const char *const descricoes[quantidadeProcedimentos] = {
        "M até 2^|w|, depois só N",
        "M até 2^|w|; depois rejeita",
        "Alterna M e N, sem prazo",
        "Reinicia M e N a cada rodada"
    };

    telaProcedimentos.tela = criarTela();
    lv_label_set_text(criarBarraTitulo(telaProcedimentos.tela, fonteTitulo), "Procedimento");
    telaProcedimentos.rotuloPalavra = criarTextoLinha(telaProcedimentos.tela, fonteTexto,
                                                       corTextoApoio, margemLateral, 36, larguraUtil);
    for (uint8_t indice = 0; indice < quantidadeProcedimentos; indice++) {
        const int32_t y = posicaoPrimeiroProcedimento +
                          indice * (alturaCartaoProcedimento + espacoProcedimentos);
        lv_obj_t *cartao = criarCaixa(telaProcedimentos.tela, margemLateral, y, larguraUtil,
                                      alturaCartaoProcedimento, corCartao, corBordaCartao, 6);
        telaProcedimentos.cartoes[indice] = cartao;
        telaProcedimentos.titulos[indice] = criarTextoLinha(cartao, fonteTexto, corTexto,
                                                            8, 2, larguraUtil - 16);
        telaProcedimentos.descricoes[indice] = criarTextoLinha(cartao, fonteDica, corTextoApoio,
                                                              8, 24, larguraUtil - 16);
        trocarTexto(telaProcedimentos.titulos[indice], titulos[indice]);
        trocarTexto(telaProcedimentos.descricoes[indice], descricoes[indice]);
    }

    lv_obj_t *dicas = criarTexto(telaProcedimentos.tela, fonteDica, corTextoApoio,
                                 LV_SYMBOL_UP LV_SYMBOL_DOWN " escolhe   A executa   B volta");
    lv_obj_set_pos(dicas, margemLateral, 265);
}

void mostrarTelaProcedimentos(uint8_t indiceSelecionado, const char *palavra)
{
    char texto[tamanhoTextoTela];
    snprintf(texto, sizeof(texto), "w = %s", textoDaPalavra(palavra));
    trocarTexto(telaProcedimentos.rotuloPalavra, texto);
    for (uint8_t indice = 0; indice < quantidadeProcedimentos; indice++) {
        const bool selecionado = indice == indiceSelecionado;
        trocarCorBorda(telaProcedimentos.cartoes[indice],
                       selecionado ? corDestaque : corBordaCartao,
                       selecionado ? 2 : 1);
    }
    carregarTela(telaProcedimentos.tela);
}

/* ------------------------------------------------------------------ tela 3: execução */

static void criarVisaoFita(VisaoFita *visao, lv_obj_t *tela, int32_t y, const char *nome, uint32_t corMaquina)
{
    visao->corMaquina = corMaquina;
    visao->inicioJanela = 0;

    visao->etiquetaNome = criarCaixa(tela, margemLateral, y, 26, 22, corCelula, corMaquina, 4);
    visao->rotuloNome = criarTexto(visao->etiquetaNome, fonteTitulo, corMaquina, nome);
    lv_obj_center(visao->rotuloNome);

    visao->rotuloInformacao = criarTextoLinha(tela, fonteTexto, corMaquina, margemLateral + 34, y + 2,
                                              larguraUtil - 34);

    const int32_t yCelulas = y + 26;
    for (uint8_t i = 0; i < quantidadeCelulasVisiveis; i++) {
        lv_obj_t *celula = criarCaixa(tela, inicioCelulasX + i * larguraCelula, yCelulas,
                                      larguraCelula, alturaCelula, corCelula, corBordaCelula, 3);
        visao->celulas[i] = celula;
        visao->simbolos[i] = criarTexto(celula, fonteCelula, corSimbolo, "B");
        lv_obj_center(visao->simbolos[i]);
    }

    visao->marcadorCabeca = criarTexto(tela, fonteDica, corMaquina, "▲");
    lv_obj_set_pos(visao->marcadorCabeca, inicioCelulasX, yCelulas + alturaCelula);
}

static void criarTelaExecucao(void)
{
    telaExecucao.tela = criarTela();
    lv_obj_t *tela = telaExecucao.tela;
    telaExecucao.rotuloTitulo = criarBarraTitulo(tela, fonteTexto);

    telaExecucao.rotuloPalavra = criarTextoLinha(tela, fonteTexto, corTexto, margemLateral, 36, 140);
    telaExecucao.rotuloVelocidade = criarTexto(tela, fonteDica, corTextoApoio, "");
    lv_obj_align(telaExecucao.rotuloVelocidade, LV_ALIGN_TOP_RIGHT, -margemLateral, 38);

    criarVisaoFita(&telaExecucao.visaoM, tela, posicaoBlocoM, "M", corMaquinaM);
    criarVisaoFita(&telaExecucao.visaoN, tela, posicaoBlocoN, "N", corMaquinaN);

    telaExecucao.rotuloRodada = criarTextoLinha(tela, fonteDica, corDestaque,
                                                margemLateral, posicaoLinhaRodada, larguraUtil);
    telaExecucao.rotuloPrazo = criarTextoLinha(tela, fonteDica, corTextoApoio,
                                               2, posicaoLinhaPrazo, larguraTela - 4);
    telaExecucao.rotuloMovimento = criarTextoLinha(tela, fonteDica, corTexto,
                                                   margemLateral, posicaoLinhaMovimento, larguraUtil);
    telaExecucao.rotuloConfiguracao = criarTextoLinha(tela, fonteDica, corTextoApoio,
                                                      margemLateral, posicaoLinhaConfiguracao, larguraUtil);
    telaExecucao.rotuloDicas = criarTexto(tela, fonteDica, corTextoApoio,
                                          "A: pausa  B: Procedimento\n"
                                          LV_SYMBOL_RIGHT ": passo  " LV_SYMBOL_UP LV_SYMBOL_DOWN ": vel.  joystick: som");
    lv_obj_set_pos(telaExecucao.rotuloDicas, margemLateral, posicaoDicasExecucao);

    /* Caixa da resposta: fica escondida até o procedimento terminar */
    lv_obj_t *caixa = criarCaixa(tela, margemLateral, posicaoResultado, larguraUtil,
                                 alturaTela - posicaoResultado - 4, corAceita, corTexto, 8);
    telaExecucao.caixaResultado = caixa;
    telaExecucao.rotuloResposta = criarTextoLinha(caixa, fonteResposta, corTexto,
                                                  10, 3, larguraUtil - 20);
    telaExecucao.rotuloRolarResultado = criarTextoLinha(caixa, fonteDica, corDestaque,
                                                        10, 37, larguraUtil - 20);
    lv_label_set_text(telaExecucao.rotuloRolarResultado,
                      LV_SYMBOL_UP LV_SYMBOL_DOWN);
    const int32_t alturaLinhaResultado = 2 * lv_font_get_line_height(fonteDica);
    telaExecucao.rotuloSinal = criarTextoEnvoltura(caixa, fonteDica, corTexto,
                                                    10, 57, larguraUtil - 20,
                                                    alturaLinhaResultado);
    telaExecucao.rotuloMotivo = criarTextoEnvoltura(caixa, fonteDica, corTexto,
                                                     10, 93, larguraUtil - 20,
                                                     alturaLinhaResultado);
    telaExecucao.rotuloConclusao = criarTextoEnvoltura(caixa, fonteDica, corTexto,
                                                        10, 129, larguraUtil - 20,
                                                        alturaLinhaResultado);
    telaExecucao.rotuloDicasResultado = criarTextoEnvoltura(caixa, fonteDica, corTexto,
                                                             10, 165, larguraUtil - 20,
                                                             alturaLinhaResultado);
    lv_label_set_text(telaExecucao.rotuloDicasResultado, "A: roda de novo  B: Procedimento");
    lv_obj_add_flag(caixa, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(caixa, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(caixa, LV_SCROLLBAR_MODE_AUTO);
    mostrarObjeto(caixa, false);
}

/* Redesenha uma fita: a janela de 11 células acompanha a cabeça */
static void atualizarVisaoFita(VisaoFita *visao, const MaquinaTuring *maquina, bool ehAVez,
                               bool apagada)
{
    const uint32_t cabeca = maquina->posicaoCabeca;
    if (cabeca < visao->inicioJanela + celulasAntesDaCabeca) {
        visao->inicioJanela = cabeca > celulasAntesDaCabeca ? cabeca - celulasAntesDaCabeca : 0;
    }
    const uint32_t ultimaPosicaoConfortavel = visao->inicioJanela + quantidadeCelulasVisiveis - 1 - celulasDepoisDaCabeca;
    if (cabeca > ultimaPosicaoConfortavel) {
        visao->inicioJanela = cabeca - (quantidadeCelulasVisiveis - 1 - celulasDepoisDaCabeca);
    }

    for (uint8_t i = 0; i < quantidadeCelulasVisiveis; i++) {
        const uint32_t posicao = visao->inicioJanela + i;
        const char simbolo = lerCelula(maquina, posicao);
        const char texto[2] = { simbolo, '\0' };
        const bool ehCabeca = posicao == cabeca;
        trocarTexto(visao->simbolos[i], texto);
        trocarCorFundo(visao->celulas[i], ehCabeca && !apagada ? visao->corMaquina : corCelula);
        if (apagada) {
            trocarCorTexto(visao->simbolos[i], corTextoApoio);
        } else if (ehCabeca) {
            trocarCorTexto(visao->simbolos[i], corFundo);
        } else {
            trocarCorTexto(visao->simbolos[i], simbolo == simboloBranco ? corSimboloBranco : corSimbolo);
        }
    }

    /* O ▲ fica embaixo da célula da cabeça */
    lv_obj_set_x(visao->marcadorCabeca, inicioCelulasX + (int32_t)(cabeca - visao->inicioJanela) * larguraCelula + 3);
    trocarCorTexto(visao->marcadorCabeca, apagada ? corTextoApoio : visao->corMaquina);

    const char *complemento = "";
    switch (maquina->situacao) {
        case situacaoAceitou:         complemento = " · aceitou"; break;
        case situacaoParouSemAceitar: complemento = " · parou"; break;
        case situacaoFimAnormal:      complemento = " · fim anormal"; break;
        default:                      break;
    }
    char texto[tamanhoTextoTela];
    snprintf(texto, sizeof(texto), "%s · %lu mov.%s", nomeEstadoAtual(maquina),
             (unsigned long)maquina->movimentos, complemento);
    trocarTexto(visao->rotuloInformacao, texto);

    trocarCorFundo(visao->etiquetaNome, ehAVez && !apagada ? visao->corMaquina : corCelula);
    trocarCorTexto(visao->rotuloNome, ehAVez && !apagada ? corFundo :
                   (apagada ? corTextoApoio : visao->corMaquina));
}

void mostrarTelaExecucao(const char *palavra, ProcedimentoSelecionado procedimento)
{
    char texto[tamanhoTextoTela];
    static const char *const titulos[quantidadeProcedimentos] = {
        "D da IA (item a)",
        "D′ (item b)",
        "VAR de Turing (item c)",
        "Variante par"
    };
    snprintf(texto, sizeof(texto), "%s", titulos[procedimento]);
    trocarTexto(telaExecucao.rotuloTitulo, texto);
    snprintf(texto, sizeof(texto), "w = %s", textoDaPalavra(palavra));
    trocarTexto(telaExecucao.rotuloPalavra, texto);

    telaExecucao.visaoM.inicioJanela = 0;
    telaExecucao.visaoN.inicioJanela = 0;
    mostrarObjeto(telaExecucao.caixaResultado, false);
    carregarTela(telaExecucao.tela);
}

/* "M: δ(q₁, 0) = (q₁, 0, E)" e a configuração da máquina que acabou de se mover */
static void escreverUltimoMovimento(const MaquinaTuring *maquinaM, const MaquinaTuring *maquinaN,
                                    ProcedimentoSelecionado procedimento,
                                    const UltimoMovimento *ultimo)
{
    char texto[tamanhoTextoTela];
    char configuracao[tamanhoTextoConfiguracao];
    char outraConfiguracao[tamanhoTextoConfiguracao];

    if (!ultimo->existe) {
        const char *instrucao = "VAR de Turing alterna M e N";
        if (procedimento == procedimentoDIa) {
            instrucao = "D da IA: M até o prazo; depois N";
        } else if (procedimento == procedimentoDPrimo) {
            instrucao = "D′: M até o prazo; depois rejeita";
        } else if (procedimento == procedimentoVariantePar) {
            instrucao = "Variante par: recomeça a cada rodada";
        }
        trocarTexto(telaExecucao.rotuloMovimento, instrucao);
        escreverConfiguracao(maquinaM, configuracao, sizeof(configuracao));
        escreverConfiguracao(maquinaN, outraConfiguracao, sizeof(outraConfiguracao));
        snprintf(texto, sizeof(texto), "%s e %s", configuracao, outraConfiguracao);
        trocarTexto(telaExecucao.rotuloConfiguracao, texto);
        return;
    }

    const MaquinaTuring *maquina = ultimo->quem == vezDeM ? maquinaM : maquinaN;
    const DefinicaoMaquina *definicao = maquina->definicao;
    const char *estadoAntes = definicao->nomesEstados[ultimo->estadoAntes];

    if (ultimo->transicao == NULL) {
        snprintf(texto, sizeof(texto), "%s: δ(%s, %c) indefinida: %s para",
                 definicao->nome, estadoAntes, ultimo->simboloLido, definicao->nome);
    } else if (maquina->situacao == situacaoFimAnormal) {
        snprintf(texto, sizeof(texto), "%s: andaria à esquerda do <", definicao->nome);
    } else {
        const Transicao *transicao = ultimo->transicao;
        snprintf(texto, sizeof(texto), "%s: δ(%s, %c) = (%s, %c, %c)", definicao->nome, estadoAntes,
                 transicao->simboloLido, definicao->nomesEstados[transicao->proximoEstado],
                 transicao->simboloEscrito, (char)transicao->direcao);
    }
    trocarTexto(telaExecucao.rotuloMovimento, texto);

    escreverConfiguracao(maquina, configuracao, sizeof(configuracao));
    snprintf(texto, sizeof(texto), "%s: %s", definicao->nome, configuracao);
    trocarTexto(telaExecucao.rotuloConfiguracao, texto);
}

static const char *explicacaoResultado(const SituacaoSimulacao *situacao)
{
    if (situacao->semResposta) {
        return "N não parou; D não consegue concluir sozinho.";
    }

    switch (situacao->sinal) {
        case sinalMAceitou:
            return "M aceitou; a palavra pertence à linguagem.";
        case sinalMParou:
            return situacao->procedimento == procedimentoDPrimo
                       ? "M não aceitou na fase 1; D′ rejeitou."
                       : "M parou sem aceitar; a palavra não pertence à linguagem.";
        case sinalNAceitou:
            return "N aceitou o complemento; a palavra não pertence à linguagem.";
        case sinalNParou:
            return "N parou sem aceitar; a palavra pertence à linguagem.";
        case sinalLimiteSimulador:
            return "A simulação atingiu o limite da fita.";
        case sinalNenhum:
            if (situacao->resposta == respostaAceita) {
                return "O procedimento encerrou aceitando w.";
            }
            if (situacao->resposta == respostaRejeita) {
                return "O procedimento encerrou rejeitando w.";
            }
            return "Nenhum sinal final foi registrado.";
        default:
            return "Nenhum sinal final foi registrado.";
    }
}

static void mostrarCaixaResultado(const SituacaoSimulacao *situacao)
{
    char texto[tamanhoTextoTela];
    lv_obj_t *caixa = telaExecucao.caixaResultado;

    trocarFonteTexto(telaExecucao.rotuloResposta,
                     situacao->semResposta ? fonteTexto : fonteResposta);
    trocarCorTexto(telaExecucao.rotuloResposta, corTexto);
    trocarCorTexto(telaExecucao.rotuloSinal, corTexto);
    trocarCorTexto(telaExecucao.rotuloMotivo, corTexto);
    trocarCorTexto(telaExecucao.rotuloConclusao, corTexto);
    trocarCorTexto(telaExecucao.rotuloRolarResultado, corTexto);

    if (situacao->semResposta) {
        trocarCorFundo(caixa, corBarraTitulo);
        trocarCorTexto(telaExecucao.rotuloResposta, corDestaque);
        trocarTexto(telaExecucao.rotuloResposta, "SEM RESPOSTA");
        trocarTexto(telaExecucao.rotuloSinal, "M não aceitou na fase 1");
        trocarTexto(telaExecucao.rotuloMotivo, "N ainda não parou; D aguarda.");
        trocarTexto(telaExecucao.rotuloConclusao, "");
    } else if (situacao->resposta == respostaInterrompida) {
        trocarCorFundo(caixa, corBarraTitulo);
        trocarCorTexto(telaExecucao.rotuloResposta, corDestaque);
        trocarFonteTexto(telaExecucao.rotuloResposta, fonteTexto);
        trocarTexto(telaExecucao.rotuloResposta, "LIMITE DA FITA");
        trocarTexto(telaExecucao.rotuloSinal, "Simulação interrompida");
        trocarTexto(telaExecucao.rotuloMotivo, "Sem resultado conclusivo.");
        trocarTexto(telaExecucao.rotuloConclusao, "");
    } else {
        const bool aceitou = situacao->resposta == respostaAceita;
        const uint32_t corTextoCaixa = 0x0B1B33;
        trocarCorFundo(caixa, aceitou ? corAceita : corRejeita);
        trocarCorTexto(telaExecucao.rotuloResposta, corTextoCaixa);
        trocarCorTexto(telaExecucao.rotuloRolarResultado, corTextoCaixa);
        trocarCorTexto(telaExecucao.rotuloSinal, corTextoCaixa);
        trocarCorTexto(telaExecucao.rotuloMotivo, corTextoCaixa);
        trocarCorTexto(telaExecucao.rotuloConclusao, corTextoCaixa);
        trocarTexto(telaExecucao.rotuloResposta, aceitou ? LV_SYMBOL_OK " ACEITA" : LV_SYMBOL_CLOSE " REJEITA");
        if (situacao->procedimento == procedimentoDPrimo) {
            trocarTexto(telaExecucao.rotuloSinal, "D′ encerrou após a fase 1");
            trocarTexto(telaExecucao.rotuloMotivo,
                        situacao->respostaDPrimoErrada ? "ERRADO: w ∈ L" : "certo");
            trocarTexto(telaExecucao.rotuloConclusao, explicacaoResultado(situacao));
        } else if (situacao->procedimento == procedimentoVariantePar) {
            snprintf(texto, sizeof(texto), "Rodada %lu%s",
                     (unsigned long)situacao->rodadaProcedimento,
                     situacao->respostaConfere ? "  " LV_SYMBOL_OK : "");
            trocarTexto(telaExecucao.rotuloSinal, texto);
            trocarTexto(telaExecucao.rotuloMotivo, explicacaoResultado(situacao));
            snprintf(texto, sizeof(texto), "Passos simulados: %lu (M: %lu · N: %lu)",
                     (unsigned long)situacao->passosSimulados,
                     (unsigned long)situacao->passosMSimulados,
                     (unsigned long)situacao->passosNSimulados);
            trocarTexto(telaExecucao.rotuloConclusao, texto);
        } else {
            snprintf(texto, sizeof(texto), "Rodada %lu%s",
                     (unsigned long)situacao->rodadaProcedimento,
                     situacao->respostaConfere ? "  " LV_SYMBOL_OK : "");
            if (situacao->procedimento == procedimentoDIa) {
                snprintf(texto, sizeof(texto), "D da IA · fase 2");
            }
            trocarTexto(telaExecucao.rotuloSinal, texto);
            trocarTexto(telaExecucao.rotuloMotivo, explicacaoResultado(situacao));
            if (situacao->procedimento == procedimentoVarTuring &&
                situacao->prazoIaEstourado) {
                trocarTexto(telaExecucao.rotuloConclusao,
                            "prazo estourado: D largaria M");
            } else if (situacao->procedimento == procedimentoVarTuring &&
                       situacao->resposta == respostaAceita &&
                       situacao->respostaConfere) {
                trocarTexto(telaExecucao.rotuloConclusao,
                            "M aceitou no prazo: com esta w a IA acertaria");
            } else {
                trocarTexto(telaExecucao.rotuloConclusao, "");
            }
        }
    }
    lv_obj_scroll_to_y(caixa, 0, LV_ANIM_OFF);
    mostrarObjeto(caixa, true);
}

void atualizarTelaExecucao(const MaquinaTuring *maquinaM, const MaquinaTuring *maquinaN,
                           VezMaquina vez, const UltimoMovimento *ultimoMovimento,
                           const SituacaoSimulacao *situacao)
{
    const bool terminou = situacao->resposta != respostaPendente || situacao->semResposta;
    const bool abandonouM = situacao->procedimento == procedimentoDIa &&
                            situacao->faseIa == faseEsperandoN;
    const bool NnaoIniciou = (situacao->procedimento == procedimentoDIa ||
                              situacao->procedimento == procedimentoDPrimo) &&
                             situacao->faseIa == faseSimulandoM;
    atualizarVisaoFita(&telaExecucao.visaoM, maquinaM, !terminou && vez == vezDeM,
                       abandonouM);
    atualizarVisaoFita(&telaExecucao.visaoN, maquinaN, !terminou && vez == vezDeN,
                       NnaoIniciou);

    char texto[tamanhoTextoTela];
    snprintf(texto, sizeof(texto), "vel. %u/%u %s", (unsigned)situacao->velocidade,
             (unsigned)situacao->velocidadeMaxima,
             situacao->somLigado ? LV_SYMBOL_VOLUME_MAX : LV_SYMBOL_MUTE);
    trocarTexto(telaExecucao.rotuloVelocidade, texto);
    lv_obj_align(telaExecucao.rotuloVelocidade, LV_ALIGN_TOP_RIGHT, -margemLateral, 38);

    escreverUltimoMovimento(maquinaM, maquinaN, situacao->procedimento, ultimoMovimento);

    mostrarObjeto(telaExecucao.rotuloRodada, !terminou);
    mostrarObjeto(telaExecucao.rotuloPrazo, !terminou);
    mostrarObjeto(telaExecucao.rotuloMovimento, !terminou);
    mostrarObjeto(telaExecucao.rotuloConfiguracao, !terminou);
    mostrarObjeto(telaExecucao.rotuloDicas, !terminou);
    if (terminou) {
        mostrarCaixaResultado(situacao);
        return;
    }

    if (situacao->procedimento == procedimentoVarTuring) {
        snprintf(texto, sizeof(texto), "%srodada %lu · vez de %s",
                 situacao->pausado ? "PAUSA · " : "",
                 (unsigned long)situacao->rodadaProcedimento, vez == vezDeM ? "M" : "N");
        trocarTexto(telaExecucao.rotuloRodada, texto);
        snprintf(texto, sizeof(texto), "prazo 2^|w|: M %lu de %lu",
                 (unsigned long)maquinaM->movimentos,
                 (unsigned long)situacao->prazoIa);
        trocarTexto(telaExecucao.rotuloPrazo, texto);
        if (situacao->prazoIaEstourado) {
            trocarCorTexto(telaExecucao.rotuloPrazo, corDestaque);
        } else if (maquinaM->situacao == situacaoAceitou &&
                   maquinaM->movimentos <= situacao->prazoIa) {
            trocarCorTexto(telaExecucao.rotuloPrazo, corAceita);
        } else {
            trocarCorTexto(telaExecucao.rotuloPrazo, corTextoApoio);
        }
    } else if (situacao->procedimento == procedimentoDIa ||
               situacao->procedimento == procedimentoDPrimo) {
        if (situacao->faseIa == faseSimulandoM) {
            snprintf(texto, sizeof(texto), "fase 1: M %lu/%lu",
                     (unsigned long)maquinaM->movimentos,
                     (unsigned long)situacao->prazoIa);
            trocarTexto(telaExecucao.rotuloRodada, texto);
            snprintf(texto, sizeof(texto), "prazo 2^|w|: M %lu de %lu",
                     (unsigned long)maquinaM->movimentos,
                     (unsigned long)situacao->prazoIa);
            trocarTexto(telaExecucao.rotuloPrazo, texto);
            trocarCorTexto(telaExecucao.rotuloPrazo, corTextoApoio);
        } else {
            trocarTexto(telaExecucao.rotuloRodada,
                        "D da IA · fase 2: esperando N parar");
            if (maquinaM->movimentos >= situacao->prazoIa) {
                snprintf(texto, sizeof(texto), "N: %lu mov. · prazo estourado",
                         (unsigned long)situacao->movimentosN);
                trocarCorTexto(telaExecucao.rotuloPrazo, corDestaque);
            } else {
                snprintf(texto, sizeof(texto), "M parou sem aceitar · N: %lu mov.",
                         (unsigned long)situacao->movimentosN);
                trocarCorTexto(telaExecucao.rotuloPrazo, corTextoApoio);
            }
            trocarTexto(telaExecucao.rotuloPrazo, texto);
            if (situacao->avisoLoopN) {
                trocarTexto(telaExecucao.rotuloMovimento, "N segue ativo (50 passos)");
                trocarTexto(telaExecucao.rotuloConfiguracao, "D aguarda N parar");
            }
        }
    } else if (situacao->mostrandoReinicio) {
        snprintf(texto, sizeof(texto), "rodada %lu: ninguém aceitou",
                 (unsigned long)(situacao->rodadaProcedimento - 1));
        trocarTexto(telaExecucao.rotuloRodada, texto);
        snprintf(texto, sizeof(texto), "→ rodada %lu (recomeça M e N)",
                 (unsigned long)situacao->rodadaProcedimento);
        trocarTexto(telaExecucao.rotuloPrazo, texto);
        trocarCorTexto(telaExecucao.rotuloPrazo, corDestaque);
    } else {
        snprintf(texto, sizeof(texto), "rodada k = %lu",
                 (unsigned long)situacao->rodadaProcedimento);
        trocarTexto(telaExecucao.rotuloRodada, texto);
        snprintf(texto, sizeof(texto), "%s: passo %lu de %lu",
                 vez == vezDeM ? "M" : "N",
                 (unsigned long)situacao->passoNaRodada,
                 (unsigned long)situacao->rodadaProcedimento);
        trocarTexto(telaExecucao.rotuloPrazo, texto);
        snprintf(texto, sizeof(texto), "Total: %lu (M: %lu · N: %lu)",
                 (unsigned long)situacao->passosSimulados,
                 (unsigned long)situacao->passosMSimulados,
                 (unsigned long)situacao->passosNSimulados);
        trocarTexto(telaExecucao.rotuloConfiguracao, texto);
    }

    if (situacao->procedimento == procedimentoDIa &&
        situacao->faseIa == faseEsperandoN) {
        trocarTexto(telaExecucao.rotuloDicas,
                    "B: SEM RESPOSTA  A: pausa\n"
                    LV_SYMBOL_RIGHT ": passo  " LV_SYMBOL_UP LV_SYMBOL_DOWN ": velocidade");
    } else {
        trocarTexto(telaExecucao.rotuloDicas,
                    "A: pausa  B: Procedimento\n"
                    LV_SYMBOL_RIGHT ": passo  " LV_SYMBOL_UP LV_SYMBOL_DOWN ": vel.  joystick: som");
    }
    if (!situacao->prazoIaEstourado &&
        !(situacao->procedimento == procedimentoVarTuring &&
          maquinaM->situacao == situacaoAceitou &&
          maquinaM->movimentos <= situacao->prazoIa) &&
        !(situacao->procedimento == procedimentoDIa &&
          situacao->faseIa == faseEsperandoN &&
          maquinaM->movimentos >= situacao->prazoIa)) {
        trocarCorTexto(telaExecucao.rotuloPrazo, corTextoApoio);
    }
}

void rolarResultado(bool paraBaixo)
{
    lv_obj_scroll_by(telaExecucao.caixaResultado, 0,
                     paraBaixo ? -passoRolagemResultado : passoRolagemResultado,
                     LV_ANIM_ON);
}

/* ------------------------------------------------------------------ geral */

void criarTelas(void)
{
    criarTelaInicializacao();
    criarTelaPalavra();
    criarTelaProcedimentos();
    criarTelaExecucao();
}
