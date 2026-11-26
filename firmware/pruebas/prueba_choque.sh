#!/bin/sh
# Prueba en el PC (sin Arduino) de la deteccion de choque: copia checkCrash() del firmware
# y la corre con 4 escenarios simulados. Uso, desde la raiz del repo:  sh firmware/pruebas/prueba_choque.sh
# Esperado: escenario 0 -> causa 0 | 1 -> 6 (golpe) | 2 -> 7 (no empuja) | 3 -> 8 (vibracion)
set -e
F=firmware/pendulo_control/pendulo_control.ino; T=$(mktemp -d)
{ cat <<'X'
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <algorithm>
using std::min;
static uint32_t T=0; uint32_t millis(){return T;}
enum State : uint8_t { DISARMED=0, RUNNING=1, FAULT=2 }; State state=RUNNING;
float gyro=0,u=0; const float U_MAX=15;
X
sed -n '/^const float    CRASH_DGYRO/,/^const uint32_t GUARD_MS/p' $F
sed -n '/^float accG = 1.0f/,/^}/p' $F
cat <<'X'
// escenario: devuelve primer codigo
int run(int kind){ state=DISARMED; gyro=0;u=0; T=0; checkCrash(0,-16384,0,0,.005,0); state=RUNNING;
 for(int i=0;i<4000;i++){ T=i*5; float gp=gyro; float e=0; int16_t ax=0,ay=-16384,az=0; u=7;
  gyro = 3*sin(i*0.05)+ ((i%7)-3)*0.3;           // normal: temblor leve
  if(kind==1 && i>800 && i<810){ gyro = (i%2)?200:-200; ay=-40000/1.3; }  // golpe
  if(kind==2 && i>600){ u=15; e=12; }             // helice no empuja
  if(kind==3 && i>600){ gyro = 80*sin(i*2.5); }   // vibracion fuerte ~80 Hz
  int c=checkCrash(ax,ay,az,gp,.005,e); if(c) return c*100000+T; }
 return 0; }
int main(){ for(int k=0;k<4;k++){int r=run(k); printf("escenario %d -> causa %d a t=%d ms\n",k,r/100000,r%100000);} }
X
} > $T/t.cpp
c++ -std=c++17 $T/t.cpp -o $T/t && $T/t
