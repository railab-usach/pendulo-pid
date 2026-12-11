// ============================================================
// Pendulo PID v3 - UNO de CONTROL
// IMU MPU-6050 (A4/A5) -> filtro complementario -> PID -> ESC (D9)
// Enlace con UNO pantalla por Serial hardware D0/D1 a 38400.
// Al cargar programa: DESCONECTAR el cable de D0.
// ============================================================
#include <Wire.h>
#include <Servo.h>
#include <EEPROM.h>

// ---------- Configuracion ----------
const uint8_t  PIN_ESC = 9;
const uint32_t LINK_BAUD = 38400;
const uint32_t LOOP_US = 5000;            // 200 Hz
const uint16_t ESC_MIN_US = 1000;
const uint16_t ESC_FULL_US = 2000;
const uint16_t ESC_SAFE_MAX_US = 1150;    // 15 % (Camilo 2026-11-26: motor sobrado). Subir si no alcanza el SP
const uint32_t ESC_ARM_MS = 3000;
const float    U_MAX = 100.0f * (ESC_SAFE_MAX_US - ESC_MIN_US) / (ESC_FULL_US - ESC_MIN_US); // % maximo
float FF_A = 0.0f, FF_B = 18.0f;   // u_ff = FF_A + FF_B*sin(SP) [%]; medido u_eq = 22*sin; 18 gano en barrido 2026-11-26. Ajustable con $X
const float    ANGLE_MIN = -135.0f, ANGLE_MAX = 135.0f;   // fuera de esto -> FALLA
// Rangos seguros (ADR-0005): el control los impone aunque la orden venga del PC o de otra pantalla.
const float    SP_MIN = 0.0f, SP_MAX = 35.0f;   // con tope 15 % sostiene ~40 grados; 35 deja margen
const float    KP_MIN = 0.0f,  KP_MAX = 0.060f;
const float    KI_MIN = 0.0f,  KI_MAX = 0.30f;
const float    KD_MIN = 0.020f, KD_MAX = 0.100f;   // Kd minimo: siempre algo de amortiguamiento
const float    I_LIMIT = 200.0f;          // limite del estado integral (grado*s)
const uint32_t LINK_TIMEOUT_MS = 500;     // sin noticias de la pantalla -> motor apagado
const uint32_t TELEM_MS = 50;             // 20 Hz
// ---- Deteccion de choque o rotura (ADR 0004, propuesta: umbrales por validar en banco) ----
const float    CRASH_DGYRO = 150.0f;      // salto de gyro en un paso de 5 ms [grados/s] (= 30 000 grados/s^2)
const float    CRASH_GYRO_SAT = 240.0f;   // gyro cerca de su tope de 250 grados/s
const float    CRASH_ACC_HI = 2.5f, CRASH_ACC_LO = 0.3f;   // |aceleracion| fuera de esto [g] = golpe o caida libre
const uint8_t  CRASH_N = 2;               // eventos de golpe dentro de CRASH_WIN pasos para confirmar
const uint8_t  CRASH_WIN = 20;            // ventana de 20 pasos = 100 ms
const float    NORESP_U = 0.9f;           // u sobre 90 % del tope...
const float    NORESP_ERR = 6.0f;         // ...con el brazo mas de 6 grados bajo el SP...
const uint32_t NORESP_MS = 3000;          // ...durante 3 s = la helice no empuja (rota, suelta o ESC sin potencia)
const float    VIB_RMS = 40.0f;           // vibracion: RMS del gyro de alta frecuencia [grados/s]
const uint32_t VIB_MS = 500;              // sostenida 0,5 s
const uint32_t GUARD_MS = 1000;           // al arrancar el motor se ignoran golpe y vibracion por 1 s
//             // 20 Hz
float    TAU = 0.40f;                     // filtro complementario [s] (ajustable con $X)
float    RAMP = 0.0f;                     // rampa del SP [grados/s], 0 = salto (ajustable con $X)
float    spEff = 0;
const uint8_t  MPU = 0x68;
const float    SIGN = -1.0f;              // +angulo = hacia donde empuja la helice (invertido 2026-11-26)

// ---------- Estado ----------
struct Params { uint16_t magic; float sp, kp, ki, kd; };
const uint16_t MAGIC = 0xB1D4;   // cambiar invalida lo guardado en EEPROM
Params P = {MAGIC, 24.0f, 0.029f, 0.1f, 0.049f};   // ganancias del ajuste 2026-11-26 si la EEPROM esta vacia
bool runReq = false;
enum State : uint8_t { DISARMED = 0, RUNNING = 1, FAULT = 2 };
State state = DISARMED;
// Causa de la falla: 0 ninguna, 1 IMU no responde, 2 angulo bajo el minimo, 3 angulo sobre el maximo, 4 IMU no inicio, 5 calibracion con brazo en movimiento,
// 6 golpe (salto de gyro/acel), 7 la helice no empuja (u alto sin respuesta), 8 vibracion anormal
uint8_t faultCode = 0;
void fault(uint8_t c) { if (state != FAULT) faultCode = c; state = FAULT; }

Servo esc;
float angle = 0, gyro = 0, err = 0, u = 0, integ = 0;
float gyroBias = 0, accZero = 0;
uint32_t lastLinkMs = 0;
char rx[48]; uint8_t rxn = 0;
// Inyeccion de fallas para probar sin golpes reales ($Z,tipo,valor desde el PC). Se borra al reiniciar.
// tipo 0 borra todo | 1 salto de gyro de 'valor' grados/s por 3 pasos | 2 desplaza el angulo medido 'valor' grados (brazo "bloqueado")
// tipo 3 vibracion senoidal de 'valor' grados/s en el gyro | 9 modo seco: valor 1 = ESC fijo en minimo aunque el PID calcule
float injJump = 0, injOffset = 0, injVib = 0; uint8_t injJumpN = 0; bool dryRun = false;

// ---------- IMU ----------
bool wr(uint8_t r, uint8_t v) { Wire.beginTransmission(MPU); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
bool readRaw(int16_t &ay, int16_t &az, int16_t &gx, int16_t *ax = nullptr) {
  Wire.beginTransmission(MPU); Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, (uint8_t)14) != 14) return false;
  int16_t v[7];
  for (uint8_t i = 0; i < 7; i++) v[i] = (Wire.read() << 8) | Wire.read();
  if (ax) *ax = v[0];
  ay = v[1]; az = v[2]; gx = v[4];
  return true;
}
float accAngle(int16_t ay, int16_t az) { return atan2((float)az, -(float)ay) * 57.29578f; }

bool initIMU() {
  if (!wr(0x6B, 0x01)) return false;  // despertar, reloj PLL gyro X
  delay(50);
  wr(0x19, 4);      // 1 kHz/(1+4) = 200 Hz
  wr(0x1A, 3);      // DLPF ~44 Hz
  wr(0x1B, 0x00);   // +/-250 dps
  wr(0x1C, 0x00);   // +/-2 g
  return true;
}
// Calibracion: exige brazo QUIETO (gyro con poca dispersion y acelerometro estable). Reintenta hasta 10 veces.
bool calibrate() {
  for (uint8_t intento = 0; intento < 10; intento++) {
    float sg = 0, sg2 = 0, sa = 0, amin = 999, amax = -999; uint16_t n = 0, malas = 0; float a0 = 0;
    while (n < 300) {
      if (malas > 50) return false;   // IMU sin responder: no quedarse pegado (antes colgaba sin telemetria)
      int16_t ay, az, gx;
      esc.writeMicroseconds(ESC_MIN_US);
      if (readRaw(ay, az, gx)) {
        float a = accAngle(ay, az);
        if (n == 0) a0 = a;
        a -= a0; while (a > 180) a -= 360; while (a < -180) a += 360;  // relativo a la 1a lectura: no salta en +-180
        sg += gx; sg2 += (float)gx * gx; sa += a; n++;
        if (a < amin) amin = a; if (a > amax) amax = a;
      } else malas++;
      delay(5);
    }
    float mean = sg / n, sdDps = sqrt(max(0.0f, sg2 / n - mean * mean)) / 131.0f;
    if (sdDps < 1.5f && amax - amin < 4.0f) { gyroBias = mean; accZero = a0 + sa / n; angle = 0; return true; }
  }
  return false;
}

// ---------- EEPROM ----------
void loadBest() {
  Params e; EEPROM.get(0, e);
  if (e.magic == MAGIC && !isnan(e.kp) && !isnan(e.ki) && !isnan(e.kd) && !isnan(e.sp)) {
    P = e; P.sp = constrain(P.sp, SP_MIN, SP_MAX); P.kp = constrain(P.kp, KP_MIN, KP_MAX);
    P.ki = constrain(P.ki, KI_MIN, KI_MAX); P.kd = constrain(P.kd, KD_MIN, KD_MAX);
  }
}
void saveBest() { P.magic = MAGIC; EEPROM.put(0, P); }

// ---------- Enlace ----------
// Pantalla -> control:  $C,sp,kp,ki,kd,run   |  $S (guardar mejores)  |  $L (cargar mejores)
// Control -> pantalla:  $T,angulo,error,u,sp,kp,ki,kd,estado,causa_falla
void handleLine(char *s) {
  if (s[0] != '$') return;
  lastLinkMs = millis();
  if (s[1] == 'S') { saveBest(); return; }
  if (s[1] == 'L') { loadBest(); runReq = false; return; }
  if (s[1] == 'X') {  // $X,ffb,tau,dlpf,ramp
    float v[4]; uint8_t k = 0; char *tok = strtok(s + 3, ",");
    while (tok && k < 4) { v[k++] = atof(tok); tok = strtok(NULL, ","); }
    if (k == 4) { FF_B = constrain(v[0], 0, 40); TAU = constrain(v[1], 0.01f, 2.0f); wr(0x1A, (uint8_t)constrain(v[2], 0, 6)); RAMP = constrain(v[3], 0, 500); }
    return;
  }
  if (s[1] == 'Z') {
    uint8_t t = atoi(s + 3); char *c = strchr(s + 3, ','); float v = c ? atof(c + 1) : 0;
    if (t == 0) { injJump = injOffset = injVib = 0; injJumpN = 0; }
    else if (t == 1) { injJump = v; injJumpN = 3; }
    else if (t == 2) injOffset = constrain(v, -60, 60);
    else if (t == 3) injVib = constrain(v, 0, 200);
    else if (t == 9) dryRun = v > 0.5f;
    return;
  }
  if (s[1] == 'F') { FF_A = constrain(atof(s + 3), 0, U_MAX); char *c = strchr(s + 3, ','); if (c) FF_B = constrain(atof(c + 1), 0, U_MAX); return; }
  if (s[1] != 'C') return;
  float v[5]; uint8_t k = 0;
  char *tok = strtok(s + 3, ",");
  while (tok && k < 5) { v[k++] = atof(tok); tok = strtok(NULL, ","); }
  if (k != 5) return;
  P.sp = constrain(v[0], SP_MIN, SP_MAX);
  P.kp = constrain(v[1], KP_MIN, KP_MAX);
  P.ki = constrain(v[2], KI_MIN, KI_MAX);
  P.kd = constrain(v[3], KD_MIN, KD_MAX);
  bool r = v[4] > 0.5f;
  if (!r && state == FAULT && faultCode != 5) { state = DISARMED; faultCode = 0; }  // STOP limpia la falla
  runReq = r;
}
void pollLink() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') { if (rxn) { rx[rxn] = 0; handleLine(rx); rxn = 0; } }
    else if (rxn < sizeof(rx) - 1) rx[rxn++] = c;
    else rxn = 0;
  }
}
void sendTelemetry() {
  if (Serial.availableForWrite() < 60) return;  // nunca bloquear el lazo
  Serial.print(F("$T,"));
  Serial.print(angle, 1); Serial.print(',');
  Serial.print(err, 1);   Serial.print(',');
  Serial.print(u, 1);     Serial.print(',');
  Serial.print(P.sp, 1);  Serial.print(',');
  Serial.print(P.kp, 3);  Serial.print(',');
  Serial.print(P.ki, 3);  Serial.print(',');
  Serial.print(P.kd, 3);  Serial.print(',');
  Serial.print(state); Serial.print(','); Serial.println(faultCode);
}

// ---------- Control ----------
void motorOff() { u = 0; esc.writeMicroseconds(ESC_MIN_US); }

// Vigilancia de choque/rotura. Devuelve la causa (6, 7, 8) o 0. Solo actua con el motor andando.
float accG = 1.0f, vibRms = 0;   // para telemetria/depuracion
uint8_t checkCrash(int16_t ax, int16_t ay, int16_t az, float gyroPrev, float dt, float e) {
  static uint8_t hits = 0, win = 0; static uint32_t noRespMs = 0, vibMs = 0, runMs = 0; static float gLow = 0;
  accG = sqrt((float)ax * ax + (float)ay * ay + (float)az * az) / 16384.0f;
  float hp = gyro - gLow; gLow += (gyro - gLow) * dt / (0.2f + dt);     // pasa-altos de 0,8 Hz
  vibRms = sqrt(vibRms * vibRms + (hp * hp - vibRms * vibRms) * dt / (0.1f + dt));
  if (state != RUNNING) { hits = win = 0; noRespMs = vibMs = 0; runMs = millis(); gLow = gyro; vibRms = 0; return 0; }
  uint32_t now = millis(); bool guard = now - runMs < GUARD_MS;
  bool golpe = fabs(gyro - gyroPrev) > CRASH_DGYRO || fabs(gyro) > CRASH_GYRO_SAT || accG < CRASH_ACC_LO;   // sin |a| alta: la vibracion del motor da 2,5-2,7 g sin golpe (banco 11 dic)
  if (golpe) { if (hits < 255) hits++; win = CRASH_WIN; } else if (win && !--win) hits = 0;
  if (!guard && hits >= CRASH_N) return 6;
  if (u >= NORESP_U * U_MAX && e > NORESP_ERR) { if (!noRespMs) noRespMs = now; if (now - noRespMs > NORESP_MS) return 7; } else noRespMs = 0;
  if (!guard && vibRms > VIB_RMS) { if (!vibMs) vibMs = now; if (now - vibMs > VIB_MS) return 8; } else vibMs = 0;
  return 0;
}

void controlStep(float dt) {
  int16_t ax, ay, az, gx;
  static uint8_t imuFails = 0;
  float gyroPrev = gyro;
  if (!readRaw(ay, az, gx, &ax)) {
    if (++imuFails >= 10) fault(1);
    motorOff(); return;
  }
  imuFails = 0;

  gyro = SIGN * (gx - gyroBias) / 131.0f;
  static uint16_t vibK = 0;
  if (injJumpN) { gyro += injJump; injJumpN--; }
  if (injVib > 0) gyro += injVib * ((++vibK & 2) ? 1 : -1);   // cuadrada de 50 Hz
  float acc = SIGN * (accAngle(ay, az) - accZero) + injOffset;
  float pred = angle + gyro * dt;
  while (acc - pred > 180) acc -= 360;
  while (acc - pred < -180) acc += 360;
  float a = TAU / (TAU + dt);
  angle = a * pred + (1 - a) * acc;
  err = P.sp - angle;

  bool linkOK = millis() - lastLinkMs < LINK_TIMEOUT_MS;
  if (angle < ANGLE_MIN) fault(2);
  if (angle > ANGLE_MAX) fault(3);
  uint8_t c = checkCrash(ax, ay, az, gyroPrev, dt, err);
  if (c) fault(c);
  if (state == FAULT || !runReq || !linkOK) {
    if (state != FAULT) state = DISARMED;
    integ = 0; spEff = angle; motorOff(); return;
  }
  state = RUNNING;
  if (RAMP <= 0) spEff = P.sp;
  else spEff += constrain(P.sp - spEff, -RAMP * dt, RAMP * dt);
  float e = spEff - angle;

  // PID con derivada sobre la medicion (sin golpe al cambiar setpoint) y anti-windup
  float pTerm = P.kp * e;
  float dTerm = -P.kd * gyro;
  float ff = FF_A + FF_B * sin(spEff / 57.29578f);   // con el SP, NO con el angulo medido (eso realimenta positivo)
  float iCand = constrain(integ + e * dt, -I_LIMIT, I_LIMIT);
  float out = ff + pTerm + P.ki * iCand + dTerm;
  bool satHi = out > U_MAX, satLo = out < 0;
  if ((!satHi && !satLo) || (satHi && e < 0) || (satLo && e > 0)) integ = iCand;
  u = constrain(ff + pTerm + P.ki * integ + dTerm, 0, U_MAX);
  esc.writeMicroseconds(dryRun ? ESC_MIN_US : ESC_MIN_US + (uint16_t)(u * (ESC_FULL_US - ESC_MIN_US) / 100.0f));
}

void setup() {
  esc.attach(PIN_ESC, ESC_MIN_US, ESC_FULL_US);
  esc.writeMicroseconds(ESC_MIN_US);
  Serial.begin(LINK_BAUD);
  Wire.begin(); Wire.setClock(100000); Wire.setWireTimeout(3000, true);
  loadBest();
  if (!initIMU()) fault(4);
  else if (!calibrate()) { int16_t a, b, c; fault(readRaw(a, b, c) ? 5 : 1); }  // 1 = IMU dejo de responder   // 5 = brazo no quedo quieto al calibrar
  uint32_t t0 = millis();
  while (millis() - t0 < ESC_ARM_MS) { esc.writeMicroseconds(ESC_MIN_US); delay(20); }
}

void loop() {
  static uint32_t next = micros(), last = micros(), lastTel = 0;
  pollLink();
  if ((int32_t)(micros() - next) < 0) return;
  uint32_t now = micros();
  next += LOOP_US;
  if ((int32_t)(now - next) > (int32_t)LOOP_US) next = now + LOOP_US;  // si se atraso, no acumular
  float dt = (now - last) * 1e-6f; last = now;
  controlStep(dt);
  if (millis() - lastTel >= TELEM_MS) { lastTel = millis(); sendTelemetry(); }
}
