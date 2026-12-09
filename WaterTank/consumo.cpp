#include "consumo.h"
#include "config.h"
#include "relogio.h"
#include "armazenamento.h"

float volumeTotalL =        0;  // litros que passaram pelo sensor de vazao no mes atual (zera a cada mes)
float volumeMesAnteriorL =  0;  // total de litros do ultimo mes fechado
float consumoDiaL =         0;  // consumo acumulado no dia atual (pela data do RTC)
float consumoDiaAnteriorL = 0;  // consumo do ultimo dia fechado

// Estimativa da conta de agua
float tarifaReaisPorM3 =      0;  // AJUSTAR: tarifa da concessionaria em R$ por m3 (1 m3 = 1000 L)
float contaEstimadaReais =    0;  // valor aproximado da conta do mes atual (R$)
float contaMesAnteriorReais = 0;  // conta estimada do ultimo mes fechado (R$)
uint32_t chaveDiaAtual =          0;  // dia em curso no formato AAAAMMDD (0 = ainda nao definido)
uint32_t chaveMesAtual =          0;  // mes em curso no formato AAAAMM

// ---------- CONSUMO ----------
// Estima o valor da conta a partir do volume do mes e da tarifa (RF04)
void analisarConsumo(){
  float volumeM3 = volumeTotalL / 1000.0;   // litros -> metros cubicos

  contaEstimadaReais = volumeM3 * tarifaReaisPorM3;
}

// Fecha o dia e o mes quando a data do RTC muda, e grava o consumo na flash
void atualizarPeriodos(){
  if (!verificarRelogio()) {
    return;   // sem data confiavel nao fecha nada
  }

  RtcDateTime agora = Rtc.GetDateTime();
  uint32_t chaveDia = agora.Year() * 10000UL + agora.Month() * 100UL + agora.Day();
  uint32_t chaveMes = agora.Year() * 100UL + agora.Month();

  // Primeira vez com relogio valido: so marca o periodo atual
  if (chaveDiaAtual == 0) {
    chaveDiaAtual = chaveDia;
    chaveMesAtual = chaveMes;
    salvarArmazenamento();
    return;
  }

  // Data anterior a ultima gravada (relogio voltou): nao fecha nada
  if (chaveDia < chaveDiaAtual) {
    return;
  }

  bool fechou = false;

  // Virou o mes: guarda o total do mes e zera o volume
  if (chaveMes > chaveMesAtual) {
    volumeMesAnteriorL = volumeTotalL;
    contaMesAnteriorReais = (volumeTotalL / 1000.0) * tarifaReaisPorM3;
    volumeTotalL = 0;
    contaEstimadaReais = 0;
    chaveMesAtual = chaveMes;
    fechou = true;
  }

  // Virou o dia: guarda o consumo do dia e zera
  if (chaveDia > chaveDiaAtual) {
    consumoDiaAnteriorL = consumoDiaL;
    consumoDiaL = 0;
    chaveDiaAtual = chaveDia;
    fechou = true;
  }

  if (fechou) {
    salvarArmazenamento();
    return;
  }

  // Durante o dia, grava de tempos em tempos e so se o volume mudou
  if (millis() - ultimoSalvamento >= INTERVALO_SALVAR_MS && volumeTotalL != volumeTotalSalvoL) {
    salvarArmazenamento();
  }
}
