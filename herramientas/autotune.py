#!/usr/bin/env python3
"""
Autoajuste del PID del pendulo desde el Mac (UNO de control por USB, D0 desconectado de la pantalla).

1) Ensayo de rele: Kp muy alto => el motor conmuta 0 <-> tope y el brazo oscila en torno al SP.
   De la amplitud a y periodo Tu sale la ganancia ultima Ku = 4d/(pi a)  (d = tope/2).
2) Ganancias iniciales Tyreus-Luyben (mas suaves que Ziegler-Nichols).
3) Busqueda local: ensayos de escalon desde colgando; costo = IAE + castigo a oscilacion y sobrepaso.
4) Deja el mejor en el control y lo guarda en EEPROM ($S).

Seguridad: si el angulo pasa de ANG_ABORT o hay falla, apaga (run=0) y sigue/aborta.
"""
import serial, sys, time, threading, math, statistics as st

import os
PORT = os.environ.get("PUERTO", "/dev/cu.usbmodem14401")  # puerto del UNO de control
SP = 24.0
U_TOPE = 15.0          # % (ESC_SAFE_MAX_US = 1150)
ANG_ABORT = 90.0
T_STEP = 10.0          # s por ensayo de escalon
T_REST = 6.0           # s apagado entre ensayos para que vuelva a colgar

ser = serial.Serial(PORT, 38400, timeout=0.1)
data = []              # (t, ang, err, u, state, fault)
lock = threading.Lock()
cmd = {"sp": SP, "kp": 0.0, "ki": 0.0, "kd": 0.0, "run": 0}
stop = False

def reader():
    buf = b""
    while not stop:
        buf += ser.read(256)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            s = line.decode(errors="ignore").strip()
            if s.startswith("$T,"):
                v = s[3:].split(",")
                try:
                    with lock:
                        data.append((time.time(), float(v[0]), float(v[1]), float(v[2]),
                                     int(float(v[7])), int(float(v[8])) if len(v) > 8 else 0))
                except (ValueError, IndexError):
                    pass

def writer():
    while not stop:
        c = cmd
        ser.write(f"$C,{c['sp']:.1f},{c['kp']:.3f},{c['ki']:.3f},{c['kd']:.3f},{c['run']}\n".encode())
        time.sleep(0.1)

def last():
    with lock:
        return data[-1] if data else None

def run_for(sec, **g):
    """Aplica ganancias, corre `sec` s y devuelve las muestras. Aborta si el angulo se dispara."""
    cmd.update(g); cmd["run"] = 1
    t0 = time.time()
    while time.time() - t0 < sec:
        time.sleep(0.05)
        d = last()
        if d and (abs(d[1]) > ANG_ABORT or d[4] == 2):
            cmd["run"] = 0
            print(f"   ! abortado: ang={d[1]:.1f} estado={d[4]} falla={d[5]}")
            break
    cmd["run"] = 0
    with lock:
        return [x for x in data if x[0] >= t0]

def rest():
    cmd["run"] = 0
    time.sleep(T_REST)

def metrics(s):
    if len(s) < 20:
        return None
    t0 = s[0][0]
    iae = sum(abs(x[2]) for x in s) * 0.05
    ang = [x[1] for x in s]
    over = max(0.0, max(ang) - SP)
    tail = [x[1] for x in s if x[0] - t0 > T_STEP - 3]
    ss = abs(SP - st.mean(tail)) if tail else 99
    osc = st.pstdev(tail) if len(tail) > 2 else 99
    usat = st.mean([x[3] >= U_TOPE - 0.2 for x in s])
    cost = iae + 15 * osc + 0.5 * over ** 1.5 + 5 * ss
    return dict(iae=iae, over=over, ss=ss, osc=osc, usat=usat, cost=cost)

threading.Thread(target=reader, daemon=True).start()
threading.Thread(target=writer, daemon=True).start()

print("Esperando arranque del control (calibra colgando 2 s + arma ESC 3 s)...")
time.sleep(8)
if not last():
    print("No llega telemetria. Revisa el puerto."); sys.exit(1)
print(f"OK telemetria: ang={last()[1]:.1f}")

import os
START = os.environ.get("START")   # "kp,ki,kd" -> salta el rele
# ---------- 1) Rele ----------
if START:
    kp0, ki0, kd0 = map(float, START.split(","))
else:
    print("\n[1] Ensayo de rele (Kp=30): oscilacion en torno a 24 grados, 14 s")
    s = run_for(14, kp=30.0, ki=0.0, kd=0.0)
    rest()
    t0 = s[0][0]
    w = [x for x in s if x[0] - t0 > 6]                     # descarta la subida inicial
    ang = [x[1] for x in w]; ts = [x[0] for x in w]
    cross = [ts[i] for i in range(1, len(ang)) if ang[i-1] < SP <= ang[i]]
    if len(cross) >= 3 and max(ang) - min(ang) > 1:
        Tu = st.mean([b - a for a, b in zip(cross, cross[1:])])
        a = (max(ang) - min(ang)) / 2
        Ku = 4 * (U_TOPE / 2) / (math.pi * a)
        print(f"   Tu={Tu:.2f} s  amplitud={a:.1f} grados  Ku={Ku:.3f} %/grado")
        kp0, ki0, kd0 = Ku / 2.2, (Ku / 2.2) / (2.2 * Tu), (Ku / 2.2) * Tu / 6.3   # Tyreus-Luyben PID
    else:
        print(f"   Sin oscilacion clara (rango {min(ang):.1f}..{max(ang):.1f}); uso partida manual")
        kp0, ki0, kd0 = 0.5, 0.1, 0.1
print(f"   Partida: Kp={kp0:.3f} Ki={ki0:.3f} Kd={kd0:.3f}")

# ---------- 2) Busqueda local ----------
results = []
REPS = int(os.environ.get('REPS', 1))
FACT = [(0, float(x)) for x in os.environ.get('FKP', '0.7,1.4').split(',')] + \
       [(2, float(x)) for x in os.environ.get('FKD', '1.8,0.5').split(',')] + \
       [(1, float(x)) for x in os.environ.get('FKI', '2.0,0.5').split(',')]
def trial(kp, ki, kd, sp=None):
    kp, ki, kd = round(max(kp, 0), 3), round(max(ki, 0), 3), round(max(kd, 0), 3)
    ms = []
    for _ in range(REPS):
        s = run_for(T_STEP, kp=kp, ki=ki, kd=kd)
        rest()
        m1 = metrics(s)
        ms.append(m1 if m1 else dict(cost=1e9, iae=0, over=0, ss=0, osc=0, usat=0))
    m = {k: sum(x[k] for x in ms) / len(ms) for k in ms[0]}
    results.append(((kp, ki, kd), m))
    print(f"   Kp={kp:.3f} Ki={ki:.3f} Kd={kd:.3f} -> costo={m['cost']:.1f} "
          f"IAE={m['iae']:.1f} sobrepaso={m['over']:.1f} err_final={m['ss']:.1f} osc={m['osc']:.2f} sat={m['usat']:.0%}")
    return m["cost"]

print("\n[2] Ensayos de escalon desde colgando (10 s + 6 s de descanso c/u)")
best = (kp0, ki0, kd0); bc = trial(*best)
for rnd in range(int(os.environ.get('ROUNDS', 2))):
    improved = False
    for i, f in FACT:
        g = list(best); g[i] *= f
        if g[i] == 0 and i == 2: g[i] = 0.05
        if g[i] == 0 and i == 1: g[i] = 0.05
        c = trial(*g)
        if c < bc:
            best, bc = tuple(g), c
            improved = True
    print(f"   Mejor tras ronda {rnd+1}: Kp={best[0]:.3f} Ki={best[1]:.3f} Kd={best[2]:.3f} costo={bc:.1f}")
    if not improved:
        print("   Sin mejora en la ronda: convergio"); break

# ---------- Validacion en otros SP ----------
for vsp in [float(x) for x in os.environ.get('VALID', '').split(',') if x]:
    SP = vsp; cmd['sp'] = vsp
    print(f"\n[V] Validacion SP={vsp}")
    trial(*best)
SP = 24.0; cmd['sp'] = 24.0
# ---------- 3) Guardar ----------
cmd.update(kp=round(best[0], 3), ki=round(best[1], 3), kd=round(best[2], 3), run=0)
time.sleep(0.5)
ser.write(b"$S\n"); time.sleep(0.5)
print(f"\nGUARDADO en EEPROM: SP={SP} Kp={cmd['kp']} Ki={cmd['ki']} Kd={cmd['kd']}")
stop = True
time.sleep(0.3)
