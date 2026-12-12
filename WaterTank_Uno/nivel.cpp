#include "nivel.h"
#include "config.h"


void iniciarNivel() {
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
}

// Faz AMOSTRAS_NIVEL leituras e devolve a MEDIANA das validas.
// Retorna false se houver menos de MIN_VALIDAS leituras validas.
bool medirNivel(float &distanciaCm) {
  // Velocidade do som em cm/us, compensada pela temperatura do ar
  const float cmPorUs = (331.3f + 0.606f * TEMP_AR_C) / 10000.0f;

  float leituras[AMOSTRAS_NIVEL];
  byte validas = 0;

  for (byte i = 1; i <= AMOSTRAS_NIVEL; i++) {
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    unsigned long us = pulseIn(PIN_ECHO, HIGH, 40000UL);
    float cm = us * cmPorUs / 2.0f;
    bool ok = (us != 0 && cm >= DIST_MIN_CM && cm <= DIST_MAX_CM);

    if (ok) {
      leituras[validas++] = cm;
    }



    if (i < AMOSTRAS_NIVEL) delay(65);   // evita eco da leitura anterior
  }

  if (validas < MIN_VALIDAS) {
    return false;
  }

  // Ordenacao por insercao (vetor pequeno)
  for (byte i = 1; i < validas; i++) {
    float chave = leituras[i];
    int j = i - 1;
    while (j >= 0 && leituras[j] > chave) {
      leituras[j + 1] = leituras[j];
      j--;
    }
    leituras[j + 1] = chave;
  }

  // Mediana (se quantidade par, media dos dois do meio)
  if (validas % 2 == 1) {
    distanciaCm = leituras[validas / 2];
  } else {
    distanciaCm = (leituras[validas / 2 - 1] + leituras[validas / 2]) / 2.0f;
  }
  return true;
}

