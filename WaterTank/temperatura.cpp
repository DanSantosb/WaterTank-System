#include "temperatura.h"
#include "config.h"
#include "diagnostico.h"

#include <OneWire.h>
#include <DallasTemperature.h>

float valorTemperatura =  25;  // °C (comeca em 25 para a compensacao do TDS)
OneWire oneWire(PIN_DS18B20);
DallasTemperature sensorTemp(&oneWire);

void iniciarTemperatura(){
  sensorTemp.begin();
  sensorTemp.setResolution(10);   // conversao em ~190 ms (em vez de ~750 ms), precisao de 0,25 °C
}

void lerTemperatura(){
  sensorTemp.requestTemperatures();

  float t = sensorTemp.getTempCByIndex(0);

  // Desconectado, fora da faixa ou exatamente 85 °C (valor de reset do DS18B20 quando a conversao falha)
  bool leituraValida = !(t == DEVICE_DISCONNECTED_C || t < -10.0 || t >= 85.0);

  registrarLeitura(FALHA_TEMP, contFalhaTemp, leituraValida, "temperatura");

  // Ignora leituras invalidas ou fora da faixa adotada
  if (!leituraValida) {
      return;
  }

  valorTemperatura = t;
}
