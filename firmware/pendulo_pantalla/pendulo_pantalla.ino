// ============================================================
// Pendulo PID v3 - UNO de PANTALLA
// LCD 1602 I2C (0x27) = menu | OLED 128x32 (0x3C) = grafico del error
// Botones a GND: MODE D4, PLAY D5, + D6, - D7
// Enlace: SoftwareSerial RX=D2 (<- D1 control), TX=D3 (-> D0 control), 38400
// ============================================================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SoftwareSerial.h>

const uint8_t B_MODE = 4, B_PLAY = 5, B_PLUS = 6, B_MINUS = 7;
const float E_RANGE = 30.0f;  // el grafico muestra el error entre -30 y +30 grados

LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_SSD1306 oled(128, 32, &Wire, -1);
SoftwareSerial link(2, 3);

// Parametros que edita el alumno
float sp = 24, kp = 0.029f, ki = 0.1f, kd = 0.049f;
bool run = false, synced = false;
// Telemetria del control
float tAng = 0, tErr = 0, tU = 0; int tState = -1, tFault = 0;
int latched = 0;   // ultima falla: queda en la LCD hasta confirmarla con PLAY
uint32_t lastTelMs = 0;

// Menu
enum Item { I_SP, I_KP, I_KI, I_KD, I_RESET, N_ITEMS };
uint8_t item = I_SP;
const char *names[] = {"SP ", "Kp ", "Ki ", "Kd ", "Restablecer +"};
// Valores optimos del ajuste 2026-11-26 (ADR-0003/0005). "Restablecer" vuelve a estos.
const float OPT[] = {24.0f, 0.029f, 0.1f, 0.049f};
// Rangos seguros para ferias y clases (ADR-0005). Deben calzar con los limites del UNO de control.
//                      SP     Kp      Ki     Kd
const float steps[] = {1.0f,  0.002f, 0.01f, 0.005f};
const float mins[]  = {0.0f,  0.0f,   0.0f,  0.020f};
const float maxs[]  = {35.0f, 0.060f, 0.30f, 0.100f};
const uint8_t decs[] = {0, 3, 2, 3};   // decimales en la LCD
float *vals[] = {&sp, &kp, &ki, &kd};
char msg[17] = ""; uint32_t msgUntil = 0;

int8_t plot[128]; uint8_t plotHead = 0;
char rx[64]; uint8_t rxn = 0;

// ---------- Botones con antirrebote y repeticion al mantener ----------
struct Btn { uint8_t pin; bool st; uint32_t tChg, tRep; };
Btn btn[4] = {{B_MODE,1,0,0},{B_PLAY,1,0,0},{B_PLUS,1,0,0},{B_MINUS,1,0,0}};
// devuelve true en pulsacion (y en repeticion si rep=true)
bool pressed(uint8_t i, bool rep) {
  Btn &b = btn[i]; bool r = digitalRead(b.pin); uint32_t now = millis();
  if (r != b.st && now - b.tChg > 25) {
    b.st = r; b.tChg = now; b.tRep = now + 500;
    return r == LOW;
  }
  if (rep && b.st == LOW && now >= b.tRep) { b.tRep = now + 80; return true; }
  return false;
}

void flash(const char *m) { strncpy(msg, m, 16); msg[16] = 0; msgUntil = millis() + 1500; }

void adjust(int8_t dir) {
  if (item <= I_KD) {
    float &v = *vals[item];
    v = constrain(round((v + dir * steps[item]) / steps[item]) * steps[item], mins[item], maxs[item]);
  } else if (dir > 0 && item == I_RESET) {
    for (uint8_t i = 0; i < 4; i++) *vals[i] = OPT[i];
    sendCmd(); flash("Optimos listos");
  }
}

void sendCmd() {
  if (!synced) { link.println(F("$H")); return; }  // latido mientras no hay datos del control
  link.print(F("$C,"));
  link.print(sp, 1); link.print(',');
  link.print(kp, 3); link.print(',');
  link.print(ki, 3); link.print(',');
  link.print(kd, 3); link.print(',');
  link.println(run ? 1 : 0);
}

void handleLine(char *s) {
  if (strncmp(s, "$T,", 3) != 0) return;
  float v[9]; uint8_t k = 0;
  char *tok = strtok(s + 3, ",");
  while (tok && k < 9) { v[k++] = atof(tok); tok = strtok(NULL, ","); }
  if (k < 8) return;
  tAng = v[0]; tErr = v[1]; tU = v[2]; tState = (int)v[7]; tFault = k > 8 ? (int)v[8] : 0;
  lastTelMs = millis();
  if (!synced) { sp = v[3]; kp = v[4]; ki = v[5]; kd = v[6]; for (uint8_t i = 0; i < 4; i++) *vals[i] = constrain(*vals[i], mins[i], maxs[i]); synced = true; }  // el control manda al inicio
  if (tState == 2) { run = false; if (tFault) latched = tFault; }  // falla: queda fija hasta confirmar con PLAY
  plot[plotHead] = (int8_t)constrain(tErr / E_RANGE * 8.0f, -8, 8);
  plotHead = (plotHead + 1) & 127;
}

void pollLink() {
  while (link.available()) {
    char c = link.read();
    if (c == '\n' || c == '\r') { if (rxn) { rx[rxn] = 0; handleLine(rx); rxn = 0; } }
    else if (rxn < sizeof(rx) - 1) rx[rxn++] = c;
    else rxn = 0;
  }
}

void drawLCD() {
  char l0[17], l1[17], a[8], b[8];
  bool linkOK = millis() - lastTelMs < 500;
  dtostrf(tAng, 5, 1, a);
  int f = latched ? latched : (tState == 2 ? tFault : 0);
  const char *st = !linkOK ? "SIN " : f ? (f == 1 ? "F-IMU" : f == 2 ? "F-MIN" : f == 3 ? "F-MAX" : f == 5 ? "F-CAL" : f == 6 ? "F-GOL" : f == 7 ? "F-EMP" : f == 8 ? "F-VIB" : "FALLA") : run ? "RUN " : "STOP";
  snprintf(l0, 17, "Ang%s %-5s   ", a, st);
  if (millis() < msgUntil) snprintf(l1, 17, "%-16s", msg);
  else if (item <= I_KD) { dtostrf(*vals[item], 6, decs[item], b); snprintf(l1, 17, ">%s%s u%3d%%", names[item], b, (int)tU); }
  else snprintf(l1, 17, ">%-15s", names[item]);
  lcd.setCursor(0, 0); lcd.print(l0);
  lcd.setCursor(0, 1); lcd.print(l1);
}

void drawOLED() {
  oled.clearDisplay();
  oled.drawRect(0, 11, 128, 21, SSD1306_WHITE);   // marco del grafico: filas 11-31
  for (uint8_t x = 2; x < 126; x += 4) oled.drawPixel(x, 21, SSD1306_WHITE);  // cero punteado
  for (uint8_t x = 1; x < 126; x++) {
    uint8_t i0 = (plotHead + x) & 127, i1 = (plotHead + x + 1) & 127;
    oled.drawLine(x, 21 - plot[i0], x + 1, 21 - plot[i1], SSD1306_WHITE);
  }
  oled.fillRect(0, 0, 128, 11, SSD1306_BLACK); oled.setCursor(0, 0); oled.print(F("error ")); oled.print(tErr, 1); oled.print(F(" +/-30"));
  oled.display();
}

void setup() {
  for (auto &b : btn) pinMode(b.pin, INPUT_PULLUP);
  Serial.begin(115200);
  link.begin(38400);
  lcd.init(); lcd.backlight();
  lcd.print(F("Pendulo PID v3")); lcd.setCursor(0, 1); lcd.print(F("RAI Lab"));
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println(F("OLED no responde"));
  oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  memset(plot, 0, sizeof(plot));
  delay(1000); lcd.clear();
}

void loop() {
  static uint32_t tCmd = 0, tLcd = 0, tOled = 0;
  pollLink();
  if (pressed(0, false)) item = (item + 1) % N_ITEMS;
  if (pressed(1, false)) { if (latched) latched = 0; else if (synced) run = !run; sendCmd(); }  // con falla, PLAY solo la confirma
  if (pressed(2, true)) adjust(+1);
  if (pressed(3, true)) adjust(-1);
  uint32_t now = millis();
  if (now - tCmd >= 100) { tCmd = now; sendCmd(); }
  if (now - tLcd >= 200) { tLcd = now; drawLCD(); }
  if (now - tOled >= 100) { tOled = now; drawOLED(); }
}
