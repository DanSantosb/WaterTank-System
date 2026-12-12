#include "vazao.h"
#include "config.h"

#include <util/atomic.h>

volatile uint32_t pulsosTotais = 0;
uint32_t pulsosAnterior = 0;
unsigned long tempoVazao = 0;

// Interrupcao: conta os pulsos do sensor
void contarPulso() {
  pulsosTotais++;
}

void iniciarVazao() {
  pinMode(PIN_VAZAO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_VAZAO), contarPulso, FALLING);
  tempoVazao = millis();
}

uint32_t lerPulsosTotais() {
  uint32_t p;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { p = pulsosTotais; }
  return p;
}

void zerarVazao() {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { pulsosTotais = 0; }
  pulsosAnterior = 0;
  tempoVazao = millis();
}

// Calcula usando o tempo real decorrido, sem imprimir.
bool atualizarVazao(DadosVazao &dados) {
  unsigned long agora = millis();
  unsigned long dt = agora - tempoVazao;
  if (dt < INTERVALO_VAZAO_MS) return false;

  uint32_t pulsos = lerPulsosTotais();
  dados.pulsos = pulsos - pulsosAnterior;
  dados.total = pulsos;
  dados.hz = dados.pulsos * 1000.0f / dt;
  dados.litrosMin = dados.hz / FATOR_VAZAO;
  dados.volumeML = pulsos * 1000.0f / PULSOS_POR_LITRO;
  pulsosAnterior = pulsos;
  tempoVazao = agora;
  return true;
}
