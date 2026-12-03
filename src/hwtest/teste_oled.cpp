// Teste do OLED: procura o display no I2C e mostra padroes que revelam pixels
// mortos, linhas faltando e mau contato. Nao faz parte do Localfy; e gravado
// pelo ambiente proprio:  pio run -e teste-oled -t upload
//
// Ligacao: SDA no GPIO 21, SCL no 22, VCC no 3V3, GND no GND.

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>

#include "config/Config.h"

namespace {
constexpr uint32_t STEP_MS = 2000;

Adafruit_SSD1306 s_oled(cfg::oled::WIDTH, cfg::oled::HEIGHT, &Wire, -1);
bool s_hasOled = false;

// Lista no serial tudo que responde no I2C (o OLED costuma ser 0x3C ou 0x3D).
void scanI2c() {
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] dispositivo em 0x%02X\n", addr);
      found++;
    }
  }
  if (!found) Serial.println("[I2C] nada encontrado: confira SDA=21, SCL=22, VCC=3V3 e GND");
}

void title(const char* text) {
  s_oled.setTextSize(1);
  s_oled.setTextColor(SSD1306_INVERSE);
  s_oled.setCursor(2, 2);
  s_oled.print(text);
}

void step(int n) {
  int w = cfg::oled::WIDTH, h = cfg::oled::HEIGHT;
  s_oled.clearDisplay();
  switch (n) {
    case 0:   // tudo aceso: pixel apagado aqui = pixel morto
      s_oled.fillRect(0, 0, w, h, SSD1306_WHITE);
      break;
    case 1:   // xadrez de 1 pixel: faixas borradas = linha/coluna com defeito
      for (int y = 0; y < h; y++)
        for (int x = (y & 1); x < w; x += 2) s_oled.drawPixel(x, y, SSD1306_WHITE);
      break;
    case 2:   // moldura: as 4 bordas tem que aparecer inteiras
      s_oled.drawRect(0, 0, w, h, SSD1306_WHITE);
      s_oled.drawLine(0, 0, w - 1, h - 1, SSD1306_WHITE);
      s_oled.drawLine(w - 1, 0, 0, h - 1, SSD1306_WHITE);
      title("MOLDURA");
      break;
    case 3: { // texto e contador de tempo
      s_oled.setTextColor(SSD1306_WHITE);
      s_oled.setTextSize(2);
      s_oled.setCursor(10, 8);
      s_oled.print("OLED OK");
      s_oled.setTextSize(1);
      s_oled.setCursor(10, 36);
      s_oled.printf("ligado ha %lus", (unsigned long)(millis() / 1000));
      s_oled.setCursor(10, 50);
      s_oled.print("Localfy - teste");
      break;
    }
  }
  s_oled.display();
  Serial.printf("[OLED] padrao %d\n", n);
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Teste do OLED ===");
  Wire.begin(cfg::pin::OLED_SDA, cfg::pin::OLED_SCL);
  scanI2c();
  s_hasOled = s_oled.begin(SSD1306_SWITCHCAPVCC, cfg::oled::ADDRESS);
  if (!s_hasOled) Serial.printf("[OLED] nao respondeu em 0x%02X\n", cfg::oled::ADDRESS);
}

void loop() {
  static int n = 0;
  if (!s_hasOled) {
    scanI2c();   // repete a busca: ajuda a achar mau contato mexendo nos fios
    delay(STEP_MS);
    return;
  }
  step(n);
  n = (n + 1) % 4;
  delay(STEP_MS);
}
