#include "relogio.h"
#include "config.h"
#include "diagnostico.h"

ThreeWire fioRTC(PIN_RTC_DAT, PIN_RTC_CLK, PIN_RTC_RST); // ordem: DAT (I/O), CLK (SCLK), RST (CE)
RtcDS1302<ThreeWire> Rtc(fioRTC);
bool relogioValido = false;    // so fecha dia/mes quando o relogio tem data confiavel

void iniciarRelogio(){
  Rtc.Begin();
  if (Rtc.GetIsWriteProtected()) {
      Rtc.SetIsWriteProtected(false);
  }
  if (!Rtc.GetIsRunning()) {
      Rtc.SetIsRunning(true);
  }
  if (!verificarRelogio()) {
      Serial.println("RTC sem data valida. Sincronize pelo app (SYNC).");
  }
}

// ---------- RELOGIO ----------
// Confere se o DS1302 esta funcionando e com uma data plausivel
bool verificarRelogio(){
  if (!Rtc.GetIsRunning() || !Rtc.IsDateTimeValid()) {
      relogioValido = false;
  } else {
      RtcDateTime agora = Rtc.GetDateTime();
      relogioValido = (agora.Year() >= ANO_MINIMO);
  }

  if (relogioValido) {
      falhas &= ~FALHA_RTC;
  } else {
      falhas |= FALHA_RTC;
  }

  return relogioValido;
}
