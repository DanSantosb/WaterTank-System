#pragma once
#include <Arduino.h>

struct DadosVazao {
  uint32_t pulsos;
  uint32_t total;
  float hz;
  float litrosMin;
  float volumeML;
};

void iniciarVazao();
bool atualizarVazao(DadosVazao &dados);
void zerarVazao();
uint32_t lerPulsosTotais();
