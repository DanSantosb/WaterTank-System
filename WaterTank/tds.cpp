#include "tds.h"
#include "config.h"
#include "amostragem.h"
#include "diagnostico.h"
#include "temperatura.h"

float valorTDS =    0;
void lerTDS(){
  //Alimenta o sensor somente durante a leitura
  digitalWrite(PIN_TDS_PWR, HIGH);
  delay(100);

  float tensao = lerTensaoMediana(PIN_TDS);

  digitalWrite(PIN_TDS_PWR, LOW);

  // Tensao praticamente zero (sonda desconectada) ou no limite do ADC = leitura invalida
  bool leituraValida = (tensao >= 0.005 && tensao <= 3.2);

  registrarLeitura(FALHA_TDS, contFalhaTDS, leituraValida, "TDS");

  // Ignora leituras fora da faixa esperada
  if (!leituraValida) {
      return;
  }

  // Compensacao de temperatura para referencia de 25 °C
  float coeficiente = 1.0 + 0.02 * (valorTemperatura - 25.0);

  if (coeficiente <= 0.0) {
      return;
  }

  float tensaoComp = tensao / coeficiente;

  // Conversao aproximada para ppm
  float tds = (133.42 * tensaoComp * tensaoComp * tensaoComp - 255.86 * tensaoComp * tensaoComp + 857.39 * tensaoComp) * 0.5;

  if (tds < 0.0) {
      tds = 0.0;
  }

  valorTDS = tds;
}
