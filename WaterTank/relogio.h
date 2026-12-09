#pragma once
#include <Arduino.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>

extern RtcDS1302<ThreeWire> Rtc;
extern bool relogioValido;

void iniciarRelogio();
bool verificarRelogio();
