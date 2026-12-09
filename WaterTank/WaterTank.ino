/*
  Requisitos 
  RF01  Informacoes no celular 
  RF02  Qualidade da agua ................. pH, TDS e temperatura
  RF03  Grandezas elevadas ou nao ......... campos *_status (OK / ALTO / BAIXO)
  RF05/06 Relatarios e historico .......... o ESP32 envia os dados com tempo 
                                            o app e quem guarda o historico e gera os relatorios
  RF04  Estimar a conta ................... o app calcula, usando consumo_dia_l / vazao_total_l
  RNF01 Nao alterar a agua ................ sensor TDS so e energizado durante a leitura
  RNF04 Precisao .......................... media/mediana de amostras, compensacao de temperatura,
                                            alerta de sensor com defeito (autodiagnostico)
*/
#include "config.h"
#include "relogio.h"
#include "consumo.h"
#include "armazenamento.h"
#include "ph.h"
#include "tds.h"
#include "temperatura.h"
#include "vazao.h"
#include "nivel.h"
#include "diagnostico.h"
#include "comunicacao.h"
#include "depuracao.h"

unsigned long ultimaLeitura = 0;

void setup(){
  Serial.begin(115200);

  // Recupera os totais gravados antes do ultimo desligamento
  carregarArmazenamento();

  // Pinos
  pinMode(PIN_PH, INPUT);
  pinMode(PIN_TDS, INPUT);
  pinMode(PIN_TDS_PWR, OUTPUT);
  digitalWrite(PIN_TDS_PWR, LOW);   // sensor TDS desligado ate a hora da leitura

  iniciarVazao();
  iniciarNivel();
  iniciarRelogio();
  iniciarTemperatura();
  iniciarBluetooth();
}

// ---------- LOOP ----------
void loop(){
  lerComandosBluetooth();

  unsigned long agora = millis();

  // Executa um ciclo a cada INTERVALO_LEITURA_MS, sem travar o loop com delay longo
  if (agora - ultimaLeitura >= INTERVALO_LEITURA_MS) {
    ultimaLeitura = agora;

    lerTemperatura();   
    lerPH();
    lerTDS();
    atualizarAlertas();
    medirNivelAgua();
    imprimirSerial();
    enviarDadosBluetooth();
  }

  if (millis() - ultimoCalculoVazao >= INTERVALO_VAZAO_MS) {
    calcularVazao();
    atualizarPeriodos();
    analisarConsumo();
  }
}
