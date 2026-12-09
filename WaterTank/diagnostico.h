#pragma once
#include <Arduino.h>

extern uint8_t alertas, falhas;
extern int contFalhaPH, contFalhaTDS, contFalhaTemp, contFalhaNivel;

const char* statusPH();
const char* statusTDS();
const char* statusTemperatura();

void registrarLeitura(uint8_t bit, int &contador, bool leituraValida, const char* nome);
void atualizarAlertas();
String descreverFalhas();
