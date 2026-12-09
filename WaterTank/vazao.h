#pragma once
#include <Arduino.h>

extern float vazaoLMin;
extern unsigned long ultimoCalculoVazao;

void iniciarVazao();
void calcularVazao();
