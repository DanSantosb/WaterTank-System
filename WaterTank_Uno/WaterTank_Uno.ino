#include <Arduino.h>
#include "config.h"
#include "nivel.h"
#include "vazao.h"

DadosVazao vazao = {};
float distanciaCm = 0;
bool nivelValido = false;
bool vazaoValida = false;
unsigned long ultimoNivel = 0;
unsigned long ultimoSerial = 0;

void setup() {
  Serial.begin(115200);
  iniciarNivel();
  iniciarVazao();
  ultimoNivel = ultimoSerial = millis();
}

void loop() {
  verificarComandos();
  if (atualizarVazao(vazao)) vazaoValida = true;

  if (millis() - ultimoNivel >= INTERVALO_NIVEL_MS) {
    ultimoNivel = millis();
    nivelValido = medirNivel(distanciaCm);
  }

  if (atualizarVazao(vazao)) vazaoValida = true;

  if (millis() - ultimoSerial >= INTERVALO_VAZAO_MS) {
    ultimoSerial = millis();
    imprimirDados();
  }
}

void imprimirDados() {
  if (!vazaoValida) return;

  Serial.print(F("Pulsos no intervalo: "));
  Serial.print(vazao.pulsos);
  Serial.print(F(" | Total: "));
  Serial.print(vazao.total);
  Serial.print(F(" | Hz: "));
  Serial.print(vazao.hz, 1);
  Serial.print(F(" | L/min: "));
  Serial.print(vazao.litrosMin, 3);
  Serial.print(F(" | Volume (mL): "));
  Serial.print(vazao.volumeML, 1);
  Serial.print(F(" | Nivel (cm): "));
  if (nivelValido) Serial.println(distanciaCm, 1);
  else Serial.println(F("null"));
}

void verificarComandos() {
  while (Serial.available() > 0) {
    char comando = Serial.read();
    if (comando == 'R' || comando == 'r') {
      zerarVazao();
      vazao = DadosVazao{};
      vazaoValida = false;
    }
  }
}
