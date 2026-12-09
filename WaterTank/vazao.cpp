#include "vazao.h"
#include "config.h"
#include "consumo.h"

volatile unsigned long contadorPulsos = 0;
portMUX_TYPE muxVazao = portMUX_INITIALIZER_UNLOCKED;
unsigned long ultimoCalculoVazao = 0;
float vazaoLMin = 0;  // vazao atual (L/min)

void IRAM_ATTR contarPulso() {
  portENTER_CRITICAL_ISR(&muxVazao);
  contadorPulsos++;
  portEXIT_CRITICAL_ISR(&muxVazao);
}

void iniciarVazao(){
  pinMode(PIN_VAZAO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_VAZAO), contarPulso, FALLING);
  ultimoCalculoVazao = millis();
}

void calcularVazao(){
  unsigned long agora = millis();
  float segundos = (agora - ultimoCalculoVazao) / 1000.0;

  if (segundos <= 0.0) {
      return;
  }

  // Le e zera o contador sem risco de a interrupcao mexer nele no meio
  portENTER_CRITICAL(&muxVazao);
  unsigned long pulsos = contadorPulsos;
  contadorPulsos = 0;
  portEXIT_CRITICAL(&muxVazao);

  ultimoCalculoVazao = agora;

  // Vazao instantanea: Q (L/min) = (pulsos / segundos) / 7,5
  vazaoLMin = (pulsos / segundos) / FATOR_VAZAO;

  // Litros deste ciclo: litros = pulsos / 450
  float litros = pulsos / PULSOS_POR_LITRO;

  volumeTotalL += litros;   // total do mes atual
  consumoDiaL  += litros;   // total do dia atual
}
