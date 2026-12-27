// Computer da spinning - ESP32-2432S028: hardware e ciclo principale
#include <Arduino.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <WiFi.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <time.h>

#define LGFX_USE_V1
#if defined(FORZA_ST7789) || defined(FORZA_ILI9341)
#include <LovyanGFX.hpp>
class LGFX : public lgfx::LGFX_Device {
#ifdef FORZA_ST7789
  lgfx::Panel_ST7789 p;
#else
  lgfx::Panel_ILI9341 p;
#endif
  lgfx::Bus_SPI b; lgfx::Light_PWM l; lgfx::Touch_XPT2046 t;
 public:
  LGFX() {
    { auto c = b.config(); c.spi_host = HSPI_HOST; c.freq_write = 40000000; c.freq_read = 16000000; c.pin_sclk = 14; c.pin_mosi = 13; c.pin_miso = 12; c.pin_dc = 2; b.config(c); p.setBus(&b); }
    { auto c = p.config(); c.pin_cs = 15; c.pin_rst = -1; c.bus_shared = false;
#ifdef FORZA_ILI9341
      c.offset_rotation = 2;
#endif
      p.config(c); }
    { auto c = l.config(); c.pin_bl = 21; c.pwm_channel = 7; l.config(c); p.setLight(&l); }
    { auto c = t.config(); c.x_min = 300; c.x_max = 3900; c.y_min = 3700; c.y_max = 200; c.pin_int = -1; c.bus_shared = false; c.spi_host = -1;
      c.pin_sclk = 25; c.pin_mosi = 32; c.pin_miso = 39; c.pin_cs = 33;
#ifdef FORZA_ST7789
      c.offset_rotation = 2;
#endif
      t.config(c); p.setTouch(&t); }
    setPanel(&p);
  }
};
#else
#define LGFX_ESP32_2432S028
#include <LGFX_AUTODETECT.hpp>
#include <LovyanGFX.hpp>
#endif

#include "battito.h"
#include "cadenza.h"
#include "config.h"
#include "impulsi.h"
#include "ui.h"

static LGFX lcd;
static lgfx::LGFX_Sprite tela(&lcd);
static Archivio arch("/littlefs");
static Piattaforma piatt;
static UI ui(tela, arch, piatt);
static Cadenza cadenza;
static Battito battito;
static BattitoImpulsi impulsiB;
static portMUX_TYPE muxP = portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t mtxB;

// ---- pedalata: interrupt sul fronte di discesa, con antirimbalzo ----
static volatile uint32_t codaP[16]; static volatile uint8_t testaP = 0, fineP = 0; static volatile uint32_t ultimoP = 0;
static void IRAM_ATTR isrPedale() {
  const uint32_t t = micros();
  portENTER_CRITICAL_ISR(&muxP);
  if (t - ultimoP > ANTIRIMBALZO_US) { codaP[testaP & 15] = t; testaP = testaP + 1; }
  ultimoP = t;      // ogni fronte riavvia l'attesa: anche i rimbalzi all'apertura vengono scartati
  portEXIT_CRITICAL_ISR(&muxP);
}
static void leggiPedale() {
  for (;;) {
    uint32_t t = 0; bool c = false;
    portENTER_CRITICAL(&muxP); if (fineP != testaP) { t = codaP[fineP & 15]; fineP = fineP + 1; c = true; } portEXIT_CRITICAL(&muxP);
    if (!c) return;
    cadenza.impulso(t);
  }
}
// ---- battito: onda dell'AD8232 (250 campioni/s) oppure impulsi della schedina originale (interrupt) ----
struct FronteB { uint32_t t; bool liv; };
static constexpr uint32_t LCB = 64;
static FronteB codaB[LCB]; static volatile uint32_t testaB = 0, fineB = 0;
static portMUX_TYPE muxB = portMUX_INITIALIZER_UNLOCKED;
static void IRAM_ATTR isrBattito() {
  const uint32_t t = micros(); const bool l = digitalRead(PIN_ECG);
  portENTER_CRITICAL_ISR(&muxB);
  if (testaB - fineB < LCB) { codaB[testaB % LCB] = {t, l}; testaB = testaB + 1; }   // coda piena = disturbo: si scarta
  portEXIT_CRITICAL_ISR(&muxB);
}
static volatile bool aImpulsi = true;       // richiesto dalle impostazioni; il cambio lo fa il task, unico a usare il piedino
static void taskBattito(void*) {
  TickType_t t = xTaskGetTickCount(); int modo = -1;
  for (;;) {
    vTaskDelayUntil(&t, pdMS_TO_TICKS(4));
    const bool im = aImpulsi;
    if (modo != (int)im) {
      detachInterrupt(digitalPinToInterrupt(PIN_ECG));
      if (im) { rtc_gpio_deinit((gpio_num_t)PIN_ECG); pinMode(PIN_ECG, INPUT); }   // dall'ADC al circuito digitale
      else { adcAttachPin(PIN_ECG); analogSetPinAttenuation(PIN_ECG, ADC_11db); }
      portENTER_CRITICAL(&muxB); fineB = testaB; portEXIT_CRITICAL(&muxB);
      xSemaphoreTake(mtxB, portMAX_DELAY); battito = Battito(); impulsiB.azzera(); xSemaphoreGive(mtxB);
      if (im) attachInterrupt(digitalPinToInterrupt(PIN_ECG), isrBattito, CHANGE);
      modo = im;
    }
    if (im) {
      xSemaphoreTake(mtxB, portMAX_DELAY);
      for (uint32_t k = 0; k < LCB; k++) {
        FronteB f; bool c = false;
        portENTER_CRITICAL(&muxB); if (fineB != testaB) { f = codaB[fineB % LCB]; fineB = fineB + 1; c = true; } portEXIT_CRITICAL(&muxB);
        if (!c) break;
        impulsiB.fronte(f.t, f.liv); impulsiB.aggiorna(f.t);
      }
      portENTER_CRITICAL(&muxB); const bool vuota = fineB == testaB; const uint32_t ora = micros(); portEXIT_CRITICAL(&muxB);
      if (vuota) impulsiB.aggiorna(ora);
      xSemaphoreGive(mtxB);
    } else {
      int s = 0; for (int i = 0; i < 4; i++) s += analogReadMilliVolts(PIN_ECG);
      xSemaphoreTake(mtxB, portMAX_DELAY); battito.campione(s / 4); xSemaphoreGive(mtxB);
    }
  }
}

// ---- Wi-Fi: solo per l'ora, poi si spegne ----
static uint32_t wifiDa = 0; static const char* wifiMsg = "data non impostata";
static bool oraOk() { return time(nullptr) > 1700000000; }
static void collegaWifi() {
  if (!arch.imp.wifi[0]) { wifiMsg = "manca il nome della rete"; return; }
  WiFi.mode(WIFI_STA); WiFi.begin(arch.imp.wifi, arch.imp.pass);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com"); wifiDa = millis() | 1; wifiMsg = "collegamento...";
}
static void seguiWifi() {
  if (!wifiDa) return;
  const bool ok = oraOk();
  if (!ok && millis() - wifiDa < 20000) return;
  wifiMsg = ok ? "" : WiFi.status() == WL_CONNECTED ? "ora non ricevuta" : "rete non raggiunta";
  WiFi.disconnect(true); WiFi.mode(WIFI_OFF); wifiDa = 0;
}

static int esportaSD() {
  SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
  if (!SD.begin(PIN_SD_CS, SPI)) { SD.end(); return -1; }
  const int n = arch.esporta("/sd"); SD.end(); return n;
}
static bool calibraTouch() {
  uint16_t d[8]; lcd.fillScreen(TFT_BLACK); lcd.setTextColor(TFT_WHITE); lcd.setFont(&lgfx::fonts::DejaVu12); lcd.setTextDatum(textdatum_t::middle_center);
  lcd.drawString("Tocca con il pennino la punta delle frecce", 160, 120);
  lcd.calibrateTouch(d, TFT_ORANGE, TFT_BLACK, 20);
  memcpy(arch.imp.touch, d, sizeof d); arch.imp.touchOk = true; return arch.salvaImpostazioni();
}
static void suono(int hz, int ms) { tone(PIN_AUDIO, hz, ms); }
static int lumAttuale = -1;
static void luce(int perc) { if (perc != lumAttuale) { lumAttuale = perc; lcd.setBrightness(perc * 255 / 100); } }
static void applica() { aImpulsi = arch.imp.aImpulsi; cadenza.impostaImpulsiPerPedalata(arch.imp.impulsi); lcd.invertDisplay(arch.imp.inverti); lcd.setRotation(arch.imp.ruota ? 3 : 1); luce(arch.imp.luminosita); }

static void dormi() {
  ui.salvaSeInCorso(); luce(0); lcd.sleep();
  // si risveglia quando il contatto del pedale cambia stato: vale anche se il magnete e' fermo sul sensore
  const gpio_num_t p = (gpio_num_t)PIN_PEDALE; const int liv = digitalRead(PIN_PEDALE);
  rtc_gpio_pullup_en(p); rtc_gpio_pulldown_dis(p);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON); esp_sleep_enable_ext0_wakeup(p, !liv);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  rtc_gpio_deinit((gpio_num_t)PIN_PEDALE);
  for (int p : {PIN_LED_R, PIN_LED_G, PIN_LED_B}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }   // LED spento
  pinMode(PIN_BOOT, INPUT_PULLUP); pinMode(PIN_PEDALE, INPUT_PULLUP);
  const bool vis = lcd.init(); lcd.fillScreen(TFT_BLACK);
  Serial.printf("Display %s, scheda %d, %dx%d\n", vis ? "ok" : "NON riconosciuto", (int)lcd.getBoard(), (int)lcd.width(), (int)lcd.height());
  if (!LittleFS.begin(true)) Serial.println("Errore memoria interna (LittleFS)");
  arch.carica();
  tela.setColorDepth(4); if (!tela.createSprite(320, 240)) Serial.println("Memoria insufficiente per lo schermo");
  UI::tavolozza(tela);
  piatt.suono = suono; piatt.applicaImpostazioni = applica; piatt.calibraTouch = calibraTouch; piatt.esportaSD = esportaSD;
  piatt.collegaWifi = collegaWifi; piatt.statoWifi = [] { return wifiMsg; };
  applica(); if (arch.imp.touchOk) lcd.setTouchCalibrate(arch.imp.touch);
  mtxB = xSemaphoreCreateMutex();
  attachInterrupt(digitalPinToInterrupt(PIN_PEDALE), isrPedale, FALLING);   // prima del task: anche lui usa gli interrupt
  xTaskCreatePinnedToCore(taskBattito, "battito", 4096, nullptr, 5, nullptr, 0);
  if (arch.imp.wifi[0]) collegaWifi();
}

void loop() {
  static uint32_t attivo = millis(), impPrec = 0, bootDa = 0, ultimoDisegno = 0; static bool giu = false; static int16_t tr[Battito::LT];
  static bool pendente = false; static int px = 0, py = 0;
  const uint32_t ora = millis(); leggiPedale(); seguiWifi();

  int32_t x, y; const bool tocca = lcd.getTouch(&x, &y);
  if (tocca && !giu) { if (ora - attivo > ATTENUA_MS) {} else { pendente = true; px = x; py = y; } attivo = ora; }   // il primo tocco riaccende soltanto
  giu = tocca;
  if (cadenza.totale() != impPrec) { impPrec = cadenza.totale(); attivo = ora; }
  // calibrazione di emergenza: schermo premuto per 10 s in un punto qualsiasi, oppure BOOT per 2 s
  static uint32_t toccoDa = 0;
  if (tocca) { if (!toccoDa) toccoDa = ora | 1; else if (ora - toccoDa > 10000) { while (lcd.getTouch(&x, &y)) delay(20); calibraTouch(); toccoDa = 0; attivo = millis(); } } else toccoDa = 0;
  if (digitalRead(PIN_BOOT) == LOW) { if (!bootDa) bootDa = ora | 1; else if (ora - bootDa > 2000) { calibraTouch(); bootDa = 0; } } else bootDa = 0;

  luce(ora - attivo > ATTENUA_MS ? 8 : arch.imp.luminosita);
  if (ora - attivo > SPEGNI_MS) dormi();

  if (pendente || ora - ultimoDisegno >= 100) {
    ultimoDisegno = ora; Ingressi in; in.ms = ora; in.tocco = pendente; in.tx = px; in.ty = py; pendente = false;
    in.rpm = cadenza.rpm(micros()); in.impulsi = cadenza.totale(); in.ora = oraOk() ? (int64_t)time(nullptr) : 0;
    xSemaphoreTake(mtxB, portMAX_DELAY);
    if (arch.imp.aImpulsi) {
      in.fc = impulsiB.bpm(); in.contatto = impulsiB.contatto(); impulsiB.copiaTraccia(tr);
      in.battiti = impulsiB.battiti(); in.durataUs = impulsiB.durataUs(); in.positivo = impulsiB.positivo(); in.disturbo = impulsiB.disturbo();
    } else { in.fc = battito.bpm(); in.contatto = battito.contatto(); battito.copiaTraccia(tr); }
    xSemaphoreGive(mtxB);
    in.traccia = tr; in.nTraccia = Battito::LT;
    ui.fotogramma(in); tela.pushSprite(0, 0);
  }
  delay(5);
}
