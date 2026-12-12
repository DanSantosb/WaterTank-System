#pragma once
#include <Arduino.h>

// ------------------ PINOS ------------------
#define PIN_VAZAO 2   // Entrada com interrupcao (D2 ou D3 no Uno) - sensor de vazao
#define PIN_TRIG  6   // HC-SR04 - TRIG
#define PIN_ECHO  7   // HC-SR04 - ECHO

// ---------- SENSOR DE VAZAO ZJ-S201 ----------
// Calibracao medida em ensaio. Se recalibrar, mude SO esta linha.
const float PULSOS_POR_LITRO = 700;
// Hz gerados para cada 1 L/min (sempre derivado da calibracao acima)
const float FATOR_VAZAO = PULSOS_POR_LITRO / 10;
const unsigned long INTERVALO_VAZAO_MS = 1000;   // calculo da vazao a cada 1 s

// ---------- NIVEL (HC-SR04) ----------
const byte  AMOSTRAS_NIVEL = 5;      // leituras por medicao
const byte  MIN_VALIDAS    = 3;      // minimo de leituras validas para aceitar a medicao
const float DIST_MIN_CM    = 2.0;    // abaixo disso o HC-SR04 nao mede
const float DIST_MAX_CM    = 400.0;
const float TEMP_AR_C      = 25.0;   // temperatura do AR (compensa a velocidade do som)
const unsigned long INTERVALO_NIVEL_MS = 2000;   // medicao de nivel a cada 2 s

const unsigned long INTERVALO_SERIAL_MS = 2000;
