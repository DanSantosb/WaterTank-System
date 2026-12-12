#include <Arduino.h>
#include <math.h>
#include <errno.h>
#include "BluetoothSerial.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED) || !defined(CONFIG_BT_SPP_ENABLED)
#error Selecione uma ESP32 classica com Bluetooth SPP.
#endif
BluetoothSerial SerialBT;
const char* NOME_BLUETOOTH = "WaterTank_ESP32"; // nome que vai aparecer na lista de pareamento

// ------------------ PINOS  -----------------
constexpr int RX_UNO = 16;
#define PIN_TDS     35   // Entrada analogica (ADC1) - TDS Sensor (pino so de entrada)
#define PIN_TDS_PWR 25   // Saida digital - alimenta o sensor TDS so durante a leitura
#define PIN_DS18B20 4    // Pino digital - DATA do DS18B20 (com pull-up de 4.7k)
#define PIN_RTC_CLK 18   // DS1302 - CLK (SCLK)
#define PIN_RTC_DAT 19   // DS1302 - DAT (I/O)
#define PIN_RTC_RST 23   // DS1302 - RST (CE)

// ---------- LIMITES DE QUALIDADE ----------
const float TDS_MAX_PPM = 500.0;

// ---------- TEMPO ----------
const unsigned long INTERVALO_LEITURA_MS = 2000; // intervalo entre ciclos de leitura dos sensores lentos

// ---------- RELOGIO (RTC DS1302) ----------
ThreeWire fioRTC(PIN_RTC_DAT, PIN_RTC_CLK, PIN_RTC_RST); // ordem: DAT (I/O), CLK (SCLK), RST (CE)
RtcDS1302<ThreeWire> Rtc(fioRTC);
const int ANO_MINIMO = 2025;   // data anterior a isso e tratada como relogio nao ajustado
bool relogioValido = false;    // so e true quando o relogio tem data confiavel

// ---------- ALERTAS ----------
// Alertas de QUALIDADE DA AGUA (sensor funcionando, mas valor fora do limite)
// Os bits mantem as posicoes da versao completa (bit 0 era o pH) para nao mudar a leitura no app
const uint8_t ALERTA_TDS = 1 << 1;   // TDS acima do maximo
uint8_t alertas = 0;                 // bits de ALERTA_* ativos

// ----------- FALHAS -----------
// Falhas de SENSOR (autodiagnostico, RNF04): o valor lido nao e confiavel
// Os bits mantem as posicoes da versao completa (bit 0 era o pH e bit 4 o nivel)
const uint8_t FALHA_TDS  = 1 << 1;
const uint8_t FALHA_TEMP = 1 << 2;
const uint8_t FALHA_RTC  = 1 << 3;
uint8_t falhas = 0;                  // bits de FALHA_* ativos
// Quantas leituras invalidas SEGUIDAS confirmam a falha (evita alarme por um ruido isolado)
const int LIMITE_FALHAS_CONSECUTIVAS = 3;
int contFalhaTDS = 0;
int contFalhaTemp = 0;
// Atualiza o contador do sensor e liga/desliga o bit de falha.
// A falha some quando uma leitura valida volta.
void registrarLeitura(uint8_t bit, int &contador, bool leituraValida, const char* nome){
  if (leituraValida) {
      contador = 0;
      if (falhas & bit) {
          falhas &= ~bit;
          Serial.printf("Sensor %s voltou ao normal.\n", nome);
      }
      return;
  }
  if (contador < LIMITE_FALHAS_CONSECUTIVAS) {
      contador++;
  }
  if (contador >= LIMITE_FALHAS_CONSECUTIVAS && !(falhas & bit)) {
      falhas |= bit;
      Serial.printf("FALHA no sensor %s: leituras invalidas seguidas.\n", nome);
  }
}

// ---------- VARIAVEIS GLOBAIS ----------
float valorTDS =            0;
float valorTemperatura =    25;  // °C (comeca em 25 para a compensacao do TDS)
// Temperatura DS18B20
OneWire oneWire(PIN_DS18B20);
DallasTemperature sensorTemp(&oneWire);
unsigned long ultimaLeitura = 0;
unsigned long ultimaPublicacao = 0;
unsigned long ultimaRecepcaoUno = 0;
const unsigned long TIMEOUT_UNO_MS = 5000;
bool unoValido = false;
bool nivelValido = false;
unsigned long pulsosIntervalo = 0, pulsosTotal = 0;
double frequenciaUno = 0, vazaoUno = 0, volumeUno = 0, nivelUno = 0;
String ultimaLinhaUno;
bool unoAtual() { return unoValido && millis() - ultimaRecepcaoUno < TIMEOUT_UNO_MS; }

// ----------- FUNCOES AUXILIARES ----------
// Mediana de 15 amostras: ignora picos isolados melhor que a media (RNF04)
float lerTensaoMediana(int pino) {
    const int AMOSTRAS = 15;
    int amostras[AMOSTRAS];
    for (int i = 0; i < AMOSTRAS; i++) {
        amostras[i] = analogReadMilliVolts(pino);
        delay(5);
    }
    // Ordenacao por insercao (vetor pequeno)
    for (int i = 1; i < AMOSTRAS; i++) {
        int chave = amostras[i];
        int j = i - 1;
        while (j >= 0 && amostras[j] > chave) {
            amostras[j + 1] = amostras[j];
            j--;
        }
        amostras[j + 1] = chave;
    }
    return amostras[AMOSTRAS / 2] / 1000.0;   // valor do meio, em volts
}

// ---------- LEITURA DOS SENSORES ----------
void lerTDS(){
  //Alimenta o sensor somente durante a leitura
  digitalWrite(PIN_TDS_PWR, HIGH);
  delay(100);
  float tensao = lerTensaoMediana(PIN_TDS);
  digitalWrite(PIN_TDS_PWR, LOW);
  // Tensao praticamente zero (sonda desconectada) ou no limite do ADC = leitura invalida
  bool leituraValida = (tensao >= 0.005 && tensao <= 3.2);
  registrarLeitura(FALHA_TDS, contFalhaTDS, leituraValida, "TDS");
  // Ignora leituras fora da faixa esperada
  if (!leituraValida) {
      return;
  }
// Compensacao de temperatura para referencia de 25 °C
  float coeficiente = 1.0 + 0.02 * (valorTemperatura - 25.0);
  if (coeficiente <= 0.0) {
      return;
  }
  float tensaoComp = tensao / coeficiente;
  // Conversao aproximada para ppm
  float tds = (133.42 * tensaoComp * tensaoComp * tensaoComp - 255.86 * tensaoComp * tensaoComp + 857.39 * tensaoComp) * 0.5;
  if (tds < 0.0) {
      tds = 0.0;
  }
  valorTDS = tds;
}
void lerTemperatura(){
  sensorTemp.requestTemperatures();
  float t = sensorTemp.getTempCByIndex(0);
  // Desconectado, fora da faixa ou exatamente 85 °C (valor de reset do DS18B20 quando a conversao falha)
  bool leituraValida = !(t == DEVICE_DISCONNECTED_C || t < -10.0 || t >= 85.0);
  registrarLeitura(FALHA_TEMP, contFalhaTemp, leituraValida, "temperatura");
  // Ignora leituras invalidas ou fora da faixa adotada
  if (!leituraValida) {
      return;
  }
  valorTemperatura = t;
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

// ---------- STATUS ----------
// Com o sensor em falha o valor nao e confiavel, entao o status e "FALHA" (e nao OK/ALTO/BAIXO)
const char* statusTDS(){
  if (falhas & FALHA_TDS) return "FALHA";
  if (valorTDS > TDS_MAX_PPM) return "ALTO";
  return "OK";
}
const char* statusTemperatura(){
  if (falhas & FALHA_TEMP) return "FALHA";
  return "OK";
}
// Recalcula os alertas de qualidade da agua (so para sensores sem falha)
void atualizarAlertas(){
  alertas = 0;
  if (!(falhas & FALHA_TDS) && valorTDS > TDS_MAX_PPM) {
      alertas |= ALERTA_TDS;
  }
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
  SerialBT.println("OK;SYNC");
}

// ---------- SAIDA NA SERIAL (DEPURACAO) ----------
// Lista as falhas ativas por nome, por exemplo "TDS,TEMP"
String descreverFalhas(){
  if (falhas == 0) {
      return "nenhuma";
  }
  String s = "";
  if (falhas & FALHA_TDS)  s += "TDS,";
  if (falhas & FALHA_TEMP) s += "TEMP,";
  if (falhas & FALHA_RTC)  s += "RTC,";
  s.remove(s.length() - 1);   // tira a ultima virgula
  return s;
}
// Uma linha por ciclo: data/hora, TDS e temperatura (valor + condicao) e falhas
void imprimirSerial(){
  Serial.println("========== WATERTANK ==========");
  if (relogioValido) {
    RtcDateTime agora = Rtc.GetDateTime();
    Serial.printf("Data: %02d/%02d/%04d\n", agora.Day(), agora.Month(), agora.Year());
    Serial.printf("Hora: %02d:%02d:%02d\n", agora.Hour(), agora.Minute(), agora.Second());
  } else {
    Serial.println("Data: indisponivel");
    Serial.println("Hora: indisponivel");
  }
  Serial.println();
  Serial.printf("Temperatura: %.2f C\n", valorTemperatura);
  Serial.printf("TDS: %.2f ppm\n", valorTDS);
  Serial.printf("Status TDS: %s\n", statusTDS());
  Serial.println();
  bool atual = unoAtual();
  if (atual && nivelValido) Serial.printf("Nivel: %.1f cm\n", nivelUno);
  else Serial.println("Nivel: indisponivel");
  Serial.printf("Status Nivel: %s\n", !atual ? "SEM_COMUNICACAO" : (nivelValido ? "OK" : "FALHA"));
  Serial.println();
  if (atual) {
    Serial.printf("Vazao: %.3f L/min\n", vazaoUno);
    Serial.printf("Volume: %.1f mL\n", volumeUno);
    Serial.printf("Pulsos totais: %lu\n", pulsosTotal);
    Serial.printf("Pulsos no intervalo: %lu\n", pulsosIntervalo);
    Serial.printf("Frequencia: %.1f Hz\n", frequenciaUno);
  } else {
    Serial.println("Vazao: indisponivel");
    Serial.println("Volume: indisponivel");
    Serial.println("Pulsos totais: indisponivel");
    Serial.println("Pulsos no intervalo: indisponivel");
    Serial.println("Frequencia: indisponivel");
  }
  Serial.println();
  Serial.printf("RTC: %s\n", relogioValido ? "OK" : "FALHA");
  Serial.printf("Falhas: %s\n", falhas == 0 ? "Nenhuma" : descreverFalhas().c_str());
  Serial.println("===============================");
  Serial.println();
}
// Formato impresso pelo sketch de vazao do Uno (uma linha por leitura).
// O campo Volume (mL) ja contem o desconto aplicado pelo Uno.
bool consumir(const char *&p, const char *literal) {
  const size_t n = strlen(literal);
  if (strncmp(p, literal, n) != 0) return false;
  p += n;
  return true;
}

bool lerContagem(const char *&p, unsigned long &n) {
  if (*p < '0' || *p > '9') return false;
  char *fim;
  errno = 0;
  n = strtoul(p, &fim, 10);
  if (errno == ERANGE) return false;
  p = fim;
  return true;
}

bool lerNumero(const char *&p, double &n) {
  char *fim;
  n = strtod(p, &fim);
  if (fim == p || !isfinite(n)) return false;
  p = fim;
  return true;
}

bool interpretarUno(const char *linha) {
  unsigned long intervalo, total;
  double hz, vazao, volume, nivel = 0;
  const char *p = linha;
  if (!(consumir(p, "Pulsos no intervalo: ") && lerContagem(p, intervalo)
     && consumir(p, " | Total: ") && lerContagem(p, total)
     && consumir(p, " | Hz: ") && lerNumero(p, hz)
     && consumir(p, " | L/min: ") && lerNumero(p, vazao)
     && consumir(p, " | Volume (mL): ") && lerNumero(p, volume)
     && consumir(p, " | Nivel (cm): "))) return false;
  bool valido = strcmp(p, "null") != 0;
  if (valido && !(lerNumero(p, nivel) && *p == 0 && nivel >= 2 && nivel <= 400)) return false;
  if (hz < 0 || vazao < 0 || volume < 0) return false;
  pulsosIntervalo = intervalo; pulsosTotal = total;
  frequenciaUno = hz; vazaoUno = vazao; volumeUno = volume;
  nivelUno = nivel; nivelValido = valido;
  ultimaLinhaUno = linha; ultimaRecepcaoUno = millis(); unoValido = true;
  return true;
}

void adicionarDadosUno(String &dados) {
  bool atual = unoAtual();
  dados += ",\"arduino_linha\":";
  dados += atual ? String("\"") + ultimaLinhaUno + "\"" : String("null");
  dados += ",\"pulsos_intervalo\":"; dados += atual ? String(pulsosIntervalo) : String("null");
  dados += ",\"pulsos_total\":"; dados += atual ? String(pulsosTotal) : String("null");
  dados += ",\"frequencia_hz\":"; dados += atual ? String(frequenciaUno, 1) : String("null");
  dados += ",\"vazao\":"; dados += atual ? String(vazaoUno, 3) : String("null");
  dados += ",\"volume_ml\":"; dados += atual ? String(volumeUno, 1) : String("null");
  dados += ",\"nivel\":"; dados += atual && nivelValido ? String(nivelUno, 1) : String("null");
  dados += ",\"nivel_status\":\""; dados += !atual ? "SEM_COMUNICACAO" : (nivelValido ? "OK" : "FALHA"); dados += "\"";
}

// ---------- ENVIO VIA BLUETOOTH ----------
void publicarDados(){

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
  dados += "\"tds\":" + String(valorTDS, 2) + ",";
  dados += "\"temperatura\":" + String(valorTemperatura, 2) + ",";
  dados += "\"falhas\":" + String(falhas);
  adicionarDadosUno(dados);
  dados += "}";
  if (SerialBT.hasClient()) SerialBT.println(dados);
  ultimaPublicacao = millis();
}

void receberArduino() {
  static char linha[256];
  static size_t usados = 0;
  static bool descartar = false;
  while (Serial2.available()) {
    int c = Serial2.read();
    if (c < 0) break;
    if (c == '\n') {
      if (!descartar && usados > 0) {
        linha[usados] = '\0';
        interpretarUno(linha);
      }
      usados = 0;
      descartar = false;
    } else if (c != '\r' && !descartar) {
      if (c < 32 || usados >= sizeof(linha) - 1) {
        descartar = true;
      } else {
        linha[usados++] = (char)c;
      }
    }
  }
}


// ---------- SETUP ----------
void setup(){
  Serial.begin(115200);
  Serial2.setRxBufferSize(1024);
  Serial2.begin(115200, SERIAL_8N1, RX_UNO, -1);
  // Pinos
  pinMode(PIN_TDS, INPUT);
  pinMode(PIN_TDS_PWR, OUTPUT);
  digitalWrite(PIN_TDS_PWR, LOW);   // sensor TDS desligado ate a hora da leitura
  // Relogio DS1302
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
  // Sensor de temperatura
  sensorTemp.begin();
  sensorTemp.setResolution(10);   // conversao em ~190 ms (em vez de ~750 ms), precisao de 0,25 °C
  // Bluetooth
  bool btPronto = static_cast<bool>(SerialBT.begin(NOME_BLUETOOTH));
  SerialBT.setTimeout(50);
  if (btPronto) Serial.println("Bluetooth iniciado. Procure por '" + String(NOME_BLUETOOTH) + "' no celular pra parear.");
  else Serial.println("Bluetooth indisponivel. A recepcao continua no Monitor Serial.");
  ultimaLeitura = millis() - INTERVALO_LEITURA_MS;
  ultimaPublicacao = ultimaLeitura;
}

// ---------- LOOP ----------
void loop(){
  receberArduino();
  lerComandosBluetooth();
  if (millis() - ultimaLeitura >= INTERVALO_LEITURA_MS) {
    ultimaLeitura = millis();
    verificarRelogio();
    lerTemperatura();
    lerTDS();
    atualizarAlertas();
    receberArduino();
    imprimirSerial();
    publicarDados();
  }
}
