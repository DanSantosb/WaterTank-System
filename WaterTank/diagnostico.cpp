#include "diagnostico.h"
#include "config.h"
#include "ph.h"
#include "tds.h"
#include "temperatura.h"

uint8_t alertas = 0;                 // bits de ALERTA_* ativos
uint8_t falhas = 0;                  // bits de FALHA_* ativos
int contFalhaPH = 0;
int contFalhaTDS = 0;
int contFalhaTemp = 0;
int contFalhaNivel = 0;

// Atualiza o contador do sensor e liga/desliga o bit de falha.
// A falha some quando uma leitura valida volta.
void registrarLeitura(uint8_t bit, int &contador, bool leituraValida, const char* nome){
  if (leituraValida) {
    contador = 0;

    if (falhas & bit) {
      falhas &= ~bit;
      Serial.printf("Sensor %s voltou ao normal.\n", nome);
    }
    return;
  }

  if (contador < LIMITE_FALHAS_CONSECUTIVAS) {
    contador++;
  }

  if (contador >= LIMITE_FALHAS_CONSECUTIVAS && !(falhas & bit)) {
    falhas |= bit;
    Serial.printf("FALHA no sensor %s: leituras invalidas seguidas.\n", nome);
  }
}

// ---------- STATUS ----------
// Com o sensor em falha o valor nao e confiavel, entao o status e "FALHA" (e nao OK/ALTO/BAIXO)
const char* statusPH(){
  if (falhas & FALHA_PH) return "FALHA";
  if (valorPH < PH_MIN) return "BAIXO";
  if (valorPH > PH_MAX) return "ALTO";

  return "OK";
}

const char* statusTDS(){
  if (falhas & FALHA_TDS) return "FALHA";
  if (valorTDS > TDS_MAX_PPM) return "ALTO";

  return "OK";
}

const char* statusTemperatura(){
  if (falhas & FALHA_TEMP) return "FALHA";

  return "OK";
}

// Recalcula os alertas de qualidade da agua (so para sensores sem falha)
void atualizarAlertas(){
  alertas = 0;

  if (!(falhas & FALHA_PH) && (valorPH < PH_MIN || valorPH > PH_MAX)) {
    alertas |= ALERTA_PH;
  }

  if (!(falhas & FALHA_TDS) && valorTDS > TDS_MAX_PPM) {
    alertas |= ALERTA_TDS;
  }
}

// Lista as falhas ativas por nome, por exemplo "pH,TEMP"
String descreverFalhas(){
  if (falhas == 0) {
    return "nenhuma";
  }

  String s = "";
  if (falhas & FALHA_PH)   s += "pH,";
  if (falhas & FALHA_TDS)  s += "TDS,";
  if (falhas & FALHA_TEMP) s += "TEMP,";
  if (falhas & FALHA_RTC)  s += "RTC,";
  if (falhas & FALHA_NIVEL) s += "NIVEL,";

  s.remove(s.length() - 1);   // tira a ultima virgula
  return s;
}
