#ifndef CORES_H
#define CORES_H

#include <stdint.h>

/* Cores da interface (0xRRGGBB). Fundo escuro e letra clara, como no Curumim AI. */
static const uint32_t corFundo          = 0x0B1A2A;
static const uint32_t corBarraTitulo    = 0x15304A;
static const uint32_t corTexto          = 0xFFFFFF;
static const uint32_t corTextoApoio     = 0xB8C4D0;
static const uint32_t corDestaque       = 0xFFD400;  /* amarelo */
static const uint32_t corMaquinaM       = 0x22D3EE;  /* ciano: M e a fita 1 */
static const uint32_t corMaquinaN       = 0xF472B6;  /* magenta: N e a fita 2 */
static const uint32_t corAceita         = 0x2FBF5A;
static const uint32_t corRejeita        = 0xE5484D;
static const uint32_t corCelula         = 0x132A40;
static const uint32_t corBordaCelula    = 0x2E4D6B;
static const uint32_t corSimbolo        = 0xFFFFFF;
static const uint32_t corSimboloBranco  = 0x6F8499;  /* o B da fita, mais apagado */
static const uint32_t corCartao         = 0x112437;
static const uint32_t corBordaCartao    = 0x2E4D6B;

#endif /* CORES_H */
