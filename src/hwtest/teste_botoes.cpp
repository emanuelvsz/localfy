// Teste da placa de botoes: mostra no OLED (e na serial) o estado de cada
// botao e quantas vezes foi apertado. Nao faz parte do Localfy; e gravado
// pelo ambiente proprio:  pio run -e teste-botoes -t upload
//
// Ligacao: cada botao entre o seu GPIO e o GND (sem resistor, o pull-up e
// interno). OLED: SDA no GPIO 21, SCL no 22, VCC no 3V3, GND no GND.
// No ESP8266 (NodeMCU, ambiente teste-botoes-8266): botoes em D5, D6, D7 e
// D3; OLED com SDA no D2, SCL no D1.

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>

#include "config/Config.h"

namespace {
constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t STUCK_MS = 3000;   // apertado direto por mais que isso: suspeito

struct TestButton {
  const char* name;
  int pin;
  bool pressed = false;
  bool lastRaw = false;
  uint32_t changedAt = 0;
  uint32_t pressedAt = 0;
  uint32_t count = 0;

  TestButton(const char* n, int p) : name(n), pin(p) {}
};

#ifdef ESP8266
// D0 nao tem pull-up e D8 tem pull-down: ficam de fora. D3 (GPIO0) serve, mas
// nao pode estar apertado ao ligar, senao a placa entra em modo de gravacao.
TestButton s_buttons[] = {
    {"Verde", D5},
    {"Vermelho", D6},
    {"Azul dir", D7},
    {"Azul esq", D3},
};
constexpr int OLED_SDA = D2;
constexpr int OLED_SCL = D1;
#else
TestButton s_buttons[] = {
    {"Verde", cfg::pin::BTN_PLAY},
    {"Vermelho", cfg::pin::BTN_MODE},
    {"Azul dir", cfg::pin::BTN_NEXT},
    {"Azul esq", cfg::pin::BTN_PREV},
};
constexpr int OLED_SDA = cfg::pin::OLED_SDA;
constexpr int OLED_SCL = cfg::pin::OLED_SCL;
#endif

Adafruit_SSD1306 s_oled(cfg::oled::WIDTH, cfg::oled::HEIGHT, &Wire, -1);
bool s_hasOled = false;

void poll(TestButton& b) {
  uint32_t now = millis();
  bool raw = digitalRead(b.pin) == LOW;   // pull-up: apertado = LOW
  if (raw != b.lastRaw) {
    b.lastRaw = raw;
    b.changedAt = now;
  }
  if (raw == b.pressed || now - b.changedAt < DEBOUNCE_MS) return;
  b.pressed = raw;
  if (raw) {
    b.count++;
    b.pressedAt = now;
  }
  Serial.printf("[BTN] %-8s (GPIO%d) %s  total=%lu\n", b.name, b.pin,
                raw ? "APERTADO" : "solto", (unsigned long)b.count);
}

bool stuck(const TestButton& b) {
  return b.pressed && millis() - b.pressedAt > STUCK_MS;
}

void render() {
  s_oled.clearDisplay();
  s_oled.setTextSize(1);
  s_oled.setTextColor(SSD1306_WHITE);
  s_oled.setCursor(0, 0);
  s_oled.print("TESTE DOS BOTOES");
  s_oled.drawFastHLine(0, 10, cfg::oled::WIDTH, SSD1306_WHITE);

  for (int i = 0; i < 4; i++) {
    const TestButton& b = s_buttons[i];
    int y = 14 + i * 12;
    if (b.pressed) {
      s_oled.fillRect(0, y - 2, cfg::oled::WIDTH, 11, SSD1306_WHITE);
      s_oled.setTextColor(SSD1306_BLACK);
    } else {
      s_oled.setTextColor(SSD1306_WHITE);
    }
    char line[22];
    snprintf(line, sizeof(line), "%-8s %2d %-5s%3lu", b.name, b.pin,
             stuck(b) ? "PRESO" : (b.pressed ? "ON" : "-"), (unsigned long)(b.count % 1000));
    s_oled.setCursor(0, y);
    s_oled.print(line);
  }
  s_oled.display();
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Teste dos botoes ===");
  for (TestButton& b : s_buttons) {
    pinMode(b.pin, INPUT_PULLUP);
    Serial.printf("  %-8s GPIO%d\n", b.name, b.pin);
  }

  Wire.begin(OLED_SDA, OLED_SCL);
  s_hasOled = s_oled.begin(SSD1306_SWITCHCAPVCC, cfg::oled::ADDRESS);
  if (!s_hasOled) Serial.println("[OLED] nao encontrado: confira SDA=21, SCL=22, VCC=3V3 e GND");

  // Um botao que ja comeca apertado quase sempre e solda em curto ou as
  // duas pernas do mesmo lado ligadas.
  delay(50);
  for (TestButton& b : s_buttons) {
    if (digitalRead(b.pin) == LOW)
      Serial.printf("[AVISO] %s ja comecou APERTADO: curto ou pernas erradas?\n", b.name);
  }
}

void loop() {
  for (TestButton& b : s_buttons) poll(b);
  static uint32_t lastDraw = 0;
  if (s_hasOled && millis() - lastDraw > 50) {
    lastDraw = millis();
    render();
  }
  delay(2);
}
