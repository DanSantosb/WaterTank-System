#include "armazenamento.h"
#include "consumo.h"

#include <Preferences.h>

Preferences prefs;
unsigned long ultimoSalvamento =  0;  // ultima gravacao na flash
float volumeTotalSalvoL =        -1;  // volume total da ultima gravacao (evita gravar sem mudanca)
// ---------- ARMAZENAMENTO LOCAL ----------
// Guarda os totais na flash (NVS) para nao perder o consumo se o ESP32 reiniciar ou ficar sem energia

void salvarArmazenamento(){
  prefs.putFloat("volTotal",      volumeTotalL);
  prefs.putFloat("consDia",       consumoDiaL);
  prefs.putFloat("consAnt",       consumoDiaAnteriorL);
  prefs.putUInt("chaveDia",       chaveDiaAtual);
  prefs.putUInt("chaveMes",       chaveMesAtual);
  prefs.putFloat("volMesAnt",     volumeMesAnteriorL);
  prefs.putFloat("contaMesAnt",   contaMesAnteriorReais);

  volumeTotalSalvoL = volumeTotalL;
  ultimoSalvamento = millis();
}

void carregarArmazenamento(){
  prefs.begin("watertank", false);   // false = leitura e escrita

  volumeTotalL          = prefs.getFloat( "volTotal",     0);
  consumoDiaL           = prefs.getFloat( "consDia",      0);
  consumoDiaAnteriorL   = prefs.getFloat( "consAnt",      0);
  chaveDiaAtual         = prefs.getUInt(  "chaveDia",     0);
  chaveMesAtual         = prefs.getUInt(  "chaveMes",     0);
  volumeMesAnteriorL    = prefs.getFloat( "volMesAnt",    0);
  contaMesAnteriorReais = prefs.getFloat( "contaMesAnt",  0);

  volumeTotalSalvoL = volumeTotalL;
  ultimoSalvamento = millis();
}
