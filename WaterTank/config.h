#pragma once
#include <Arduino.h>

// ------------------ PINOS  -----------------
#define PIN_PH      34   // Entrada analogica (ADC1) - PH4502C (pino so de entrada)
#define PIN_TDS     35   // Entrada analogica (ADC1) - TDS Sensor (pino so de entrada)
#define PIN_TDS_PWR 25   // Saida digital - alimenta o sensor TDS so durante a leitura
#define PIN_DS18B20 4    // Pino digital - DATA do DS18B20 (com pull-up de 4.7k)
#define PIN_VAZAO   27   // Entrada digital com interrupcao - sensor de vazao
#define PIN_TRIG    32   // HC-SR04 - TRIG
#define PIN_ECHO    33   // HC-SR04 - ECHO com divisor de tensao
#define PIN_RTC_CLK 18   // DS1302 - CLK (SCLK)
#define PIN_RTC_DAT 19   // DS1302 - DAT (I/O)
#define PIN_RTC_RST 23   // DS1302 - RST (CE)

// ---------- LIMITES DE QUALIDADE ----------
const float PH_MIN = 6.0;
const float PH_MAX = 9.0;
const float TDS_MAX_PPM = 500.0;

// ---------- TEMPO ----------
const unsigned long INTERVALO_LEITURA_MS = 2000; // intervalo entre ciclos de leitura dos sensores lentos
const unsigned long INTERVALO_VAZAO_MS = 1000;   // calculo da vazao a cada 1 s

// ---------- SENSOR DE VAZAO YF-S201 ----------
// Frequencia (Hz) = 7,5 * vazao (L/min)  ->  ~450 pulsos por litro
const float PULSOS_POR_LITRO = 450.0;
const float FATOR_VAZAO = 60;

const int ANO_MINIMO = 2025;   // data anterior a isso e tratada como relogio nao ajustado
// Alertas de QUALIDADE DA AGUA (sensor funcionando, mas valor fora do limite)

const uint8_t ALERTA_PH  = 1 << 0;   // pH abaixo do minimo ou acima do maximo
const uint8_t ALERTA_TDS = 1 << 1;   // TDS acima do maximo
// Falhas de SENSOR (autodiagnostico, RNF04): o valor lido nao e confiavel
const uint8_t FALHA_PH   = 1 << 0;
const uint8_t FALHA_TDS  = 1 << 1;
const uint8_t FALHA_TEMP = 1 << 2;
const uint8_t FALHA_RTC  = 1 << 3;
const uint8_t FALHA_NIVEL = 1 << 4;

// Quantas leituras invalidas SEGUIDAS confirmam a falha (evita alarme por um ruido isolado)
const int LIMITE_FALHAS_CONSECUTIVAS = 3;
const int AMOSTRAS_NIVEL = 5;

const unsigned long INTERVALO_SALVAR_MS = 10UL * 60UL * 1000UL;  // grava na flash no maximo a cada 10 min

// Divisor de tensao do pH: 10 kΩ em serie com a saida do modulo e 20 kΩ do pino do ESP32 ao GND.
// O pino recebe 20/(10+20) = 2/3 da tensao do modulo, entao o fator e 30/20 = 1,5.
// Se mudar os resistores: FATOR = (R1 + R2) / R2
const float FATOR_DIVISOR_PH = 1.5;
