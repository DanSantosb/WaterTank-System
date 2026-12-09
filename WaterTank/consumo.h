#pragma once
#include <Arduino.h>

extern float volumeTotalL, volumeMesAnteriorL, consumoDiaL, consumoDiaAnteriorL;
extern float tarifaReaisPorM3, contaEstimadaReais, contaMesAnteriorReais;
extern uint32_t chaveDiaAtual, chaveMesAtual;

void analisarConsumo();
void atualizarPeriodos();
