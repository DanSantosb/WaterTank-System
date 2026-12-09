#pragma once
#include <Arduino.h>

extern float distanciaMediaCM, volumeCaixaL;
extern bool nivelValido;

void iniciarNivel();
void medirNivelAgua();
