#include "depuracao.h"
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

// Uma linha por ciclo: data/hora, pH, TDS, temperatura (valor + condicao), vazao e falhas
void imprimirSerial(){
  char dataHora[24];

  if (relogioValido) {
    RtcDateTime agora = Rtc.GetDateTime();
    snprintf(dataHora, sizeof(dataHora), "%04d-%02d-%02d %02d:%02d:%02d",
      agora.Year(), agora.Month(), agora.Day(),
      agora.Hour(), agora.Minute(), agora.Second());
  } else {
    strcpy(dataHora, "sem data");
  }

  Serial.printf("[%s] pH=%.2f %s | TDS=%.0f ppm %s | T=%.1f C %s | Vazao=%.2f L/min | falhas=%s\n",
    dataHora,
    valorPH, statusPH(),
    valorTDS, statusTDS(),
    valorTemperatura, statusTemperatura(),
    vazaoLMin,
    descreverFalhas().c_str());
  if (nivelValido) {
    Serial.printf("HC-SR04 media de 5 leituras: %.2f cm | OK\n", distanciaMediaCM);
  } else {
    Serial.printf("HC-SR04 media: indisponivel | %s\n", (falhas & FALHA_NIVEL) ? "FALHA" : "LEITURA INVALIDA");
  }
  Serial.println("----------------------------------------");
}
