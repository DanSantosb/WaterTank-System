#include "comunicacao.h"
#include "config.h"
#include "relogio.h"
#include "consumo.h"
#include "armazenamento.h"
#include "ph.h"
#include "tds.h"
#include "temperatura.h"
#include "vazao.h"
#include "nivel.h"
#include "diagnostico.h"

#include "BluetoothSerial.h"
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth classico precisa estar habilitado. Va em "Tools > Partition Scheme" e confirme que o Bluetooth esta ativo para essa placa.
#endif

BluetoothSerial SerialBT;
const char* NOME_BLUETOOTH = "WaterTank_ESP32"; // nome que vai aparecer na lista de pareamento

void iniciarBluetooth(){
  SerialBT.begin(NOME_BLUETOOTH);
  SerialBT.setTimeout(50);
  Serial.println("Bluetooth iniciado. Procure por '" + String(NOME_BLUETOOTH) + "' no celular pra parear.");
}

// ---------- COMANDOS DO APP (BLUETOOTH) ----------
// Formato esperado: SYNC;AAAA-MM-DD HH:MM:SS  (hora local do celular), terminado em quebra de linha
void lerComandosBluetooth(){
  if (!SerialBT.available()) {
      return;
  }

  String linha = SerialBT.readStringUntil('\n');
  linha.trim();

  if (!linha.startsWith("SYNC;")) {
    return;
  }

  int ano, mes, dia, hora, minuto, segundo;

  if (sscanf(linha.c_str(), "SYNC;%d-%d-%d %d:%d:%d", &ano, &mes, &dia, &hora, &minuto, &segundo) != 6) {
    SerialBT.println("ERRO;SYNC");
    return;
  }

  // Rejeita datas e horas absurdas
  if (ano < ANO_MINIMO || ano > 2099 || mes < 1 || mes > 12 || dia < 1 || dia > 31 ||
      hora < 0 || hora > 23 || minuto < 0 || minuto > 59 || segundo < 0 || segundo > 59) {
    SerialBT.println("ERRO;SYNC");
    return;
  }

  // Libera a escrita, garante que o relogio esta rodando e ajusta
  if (Rtc.GetIsWriteProtected()) {
    Rtc.SetIsWriteProtected(false);
  }
  if (!Rtc.GetIsRunning()) {
    Rtc.SetIsRunning(true);
  }
  Rtc.SetDateTime(RtcDateTime(ano, mes, dia, hora, minuto, segundo));

  if (!verificarRelogio()) {
    SerialBT.println("ERRO;SYNC");
    return;
  }

  // Se o ajuste voltou a data para antes da gravada, realinha os periodos sem fechar nada
  uint32_t novaChaveDia = ano * 10000UL + mes * 100UL + dia;
  uint32_t novaChaveMes = ano * 100UL + mes;

  if (chaveDiaAtual != 0 && novaChaveDia < chaveDiaAtual) {
    chaveDiaAtual = novaChaveDia;
    chaveMesAtual = novaChaveMes;
    salvarArmazenamento();
  }

  SerialBT.println("OK;SYNC");
}
// ---------- ENVIO VIA BLUETOOTH ----------
void enviarDadosBluetooth(){

  if (!SerialBT.hasClient()) {
    return;
  }

  // ---------- DATA E HORA DO RTC ----------

  char dataHora[24];

  if (relogioValido) {

    RtcDateTime agora = Rtc.GetDateTime();

    snprintf(dataHora, sizeof(dataHora),
             "%04d-%02d-%02d %02d:%02d:%02d",
             agora.Year(),
             agora.Month(),
             agora.Day(),
             agora.Hour(),
             agora.Minute(),
             agora.Second());

  } else {
    strcpy(dataHora, "sem data");
  }

  // ---------- MONTAGEM DO JSON ----------

  String dados = "{";

  dados += "\"data_hora\":\"" + String(dataHora) + "\",";
  dados += "\"rtc_valido\":" + String(relogioValido ? "true" : "false") + ",";
  dados += "\"ph\":" + String(valorPH, 2) + ",";
  dados += "\"tds\":" + String(valorTDS, 2) + ",";
  dados += "\"temperatura\":" + String(valorTemperatura, 2) + ",";
  dados += "\"vazao\":" + String(vazaoLMin, 2) + ",";
  dados += "\"distancia_cm\":";
  dados += nivelValido ? String(distanciaMediaCM, 2) : String("null");
  dados += ",\"nivel_valido\":";
  dados += nivelValido ? "true" : "false";
  dados += ",\"falhas\":" + String(falhas);

  dados += "}";

  SerialBT.println(dados);
}
