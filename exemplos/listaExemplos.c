#include "exemplos.h"

/* Ordem em que os exemplos aparecem no menu da placa */
const ExemploLinguagem *const listaExemplos[] = {
    &exemploComecaComZero,
    &exemploZerosEUns,
    &exemploComprimentoPar,
};

const uint8_t quantidadeExemplos = sizeof(listaExemplos) / sizeof(listaExemplos[0]);
