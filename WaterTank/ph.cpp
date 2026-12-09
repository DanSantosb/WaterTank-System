#include "ph.h"
#include "config.h"
#include "amostragem.h"
#include "diagnostico.h"

float valorPH = 0;

void lerPH(){
  // Tensao medida pelo ESP32
  float tensaoPino = lerTensaoMediana(PIN_PH);

  // Estima a tensao original na saida do PH-4502C
  float tensao = tensaoPino * FATOR_DIVISOR_PH;

  // Estimativa inicial- calibrar com solucoes
  float ph = 7.0 + ((2.5 - tensao) / 0.18);

  // Tensao no limite do ADC (sensor desconectado/em curto) ou pH impossivel = leitura invalida
  bool leituraValida = !(tensaoPino < 0.05 || tensaoPino > 3.1 || ph < 0.0 || ph > 140.0);

  registrarLeitura(FALHA_PH, contFalhaPH, leituraValida, "pH");

  // Nao substitui o ultimo valor valido por uma leitura invalida
  if (!leituraValida){
      return;
  }

  valorPH = ph;
}
