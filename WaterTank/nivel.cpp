#include "nivel.h"
#include "config.h"
#include "diagnostico.h"

float distanciaMediaCM = 0;
bool nivelValido = false;
float volumeCaixaL =        0;  // volume atual de agua dentro da caixa (litros)

void iniciarNivel(){
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
}

void medirNivelAgua(){
  float soma = 0.0;
  int validas = 0;

  for (int i = 0; i < AMOSTRAS_NIVEL; i++) {
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    unsigned long duracao = pulseIn(PIN_ECHO, HIGH, 40000);
    float distancia = duracao * 0.0343f / 2.0f;

    if (duracao != 0 && distancia >= 2.0f && distancia <= 400.0f) {
      soma += distancia;
      validas++;
      Serial.printf("HC-SR04 leitura %d/%d: %.2f cm\n", i + 1, AMOSTRAS_NIVEL, distancia);
    } else {
      Serial.printf("HC-SR04 leitura %d/%d: INVALIDA\n", i + 1, AMOSTRAS_NIVEL);
    }

    if (i < AMOSTRAS_NIVEL - 1) delay(60);
  }

  nivelValido = (validas == AMOSTRAS_NIVEL);
  registrarLeitura(FALHA_NIVEL, contFalhaNivel, nivelValido, "nivel");
  if (nivelValido) {
    distanciaMediaCM = soma / AMOSTRAS_NIVEL;
  }
  // Volume e percentual dependem das dimensoes internas da caixa.
}
