#!/usr/bin/env python3
"""Prueba de uso real: SP cambiando con el motor andando + espera larga (deriva).
Uso: python3 seq_test.py kp ki kd"""
import serial, time, threading, statistics as st, sys
args = [float(x) for x in " ".join(sys.argv[1:]).split()]
kp, ki, kd = args[:3]
ffb = args[3] if len(args) > 3 else None
import os
ser = serial.Serial(os.environ.get("PUERTO", "/dev/cu.usbmodem14401"), 38400, timeout=0.1)
data = []; cmd = dict(sp=15.0, run=0); stop = False
def reader():
    buf = b""
    while not stop:
        buf += ser.read(256)
        while b"\n" in buf:
            l, buf = buf.split(b"\n", 1); s = l.decode(errors="ignore").strip()
            if s.startswith("$T,"):
                v = s[3:].split(",")
                try: data.append((time.time(), float(v[0]), float(v[2]), int(float(v[7]))))
                except: pass
def writer():
    while not stop:
        ser.write(f"$C,{cmd['sp']:.1f},{kp:.3f},{ki:.3f},{kd:.3f},{cmd['run']}\n".encode()); time.sleep(0.1)
threading.Thread(target=reader, daemon=True).start(); threading.Thread(target=writer, daemon=True).start()
time.sleep(8)
if not data or data[-1][3] == 2: print("SIN telemetria o FALLA al calibrar", data[-1] if data else None); stop = True; sys.exit(1)
if ffb is not None: ser.write(f"$X,{ffb},0.4,3,0\n".encode()); time.sleep(0.3)
print(f"ff={ffb} Ganancias Kp={kp} Ki={ki} Kd={kd}")
cmd["run"] = 1; prev = 0.0; score = []
for sp, dur in [(15, 10), (30, 8), (20, 8), (35, 8), (10, 8), (24, 30)]:
    cmd["sp"] = float(sp); t0 = time.time()
    while time.time() - t0 < dur:
        time.sleep(0.05)
        if data and (abs(data[-1][1]) > 90 or data[-1][3] == 2): cmd["run"] = 0; print("ABORTADO", data[-1]); stop = True; sys.exit(1)
    seg = [x for x in data if x[0] >= t0]
    up = sp > prev
    peak = max(x[1] for x in seg) - sp if up else sp - min(x[1] for x in seg)
    settle = next((x[0] - t0 for i, x in enumerate(seg) if all(abs(y[1] - sp) < 1.0 for y in seg[i:])), None)
    tail = [x[1] for x in seg if x[0] - t0 > dur - 3]
    line = f"SP {prev:>4.0f}->{sp:<3} sobrepaso={max(0,peak):4.1f}  asentamiento(±1°)={'>'+str(dur) if settle is None else f'{settle:4.1f}'} s  err_final={abs(sp-st.mean(tail)):.2f}  temblor={st.pstdev(tail):.2f}  u={st.mean(x[2] for x in seg[-40:]):.1f}%"
    if dur >= 30:
        a = [x[1] for x in seg if 5 < x[0] - t0 < 15]; b = [x[1] for x in seg if x[0] - t0 > dur - 10]
        line += f"  deriva(10s->30s)={st.mean(b)-st.mean(a):+.2f}°"
    print(line, flush=True); prev = sp
    score.append((settle if settle is not None else dur) + 5 * abs(sp - st.mean(tail)) + 2 * max(0, peak))
cmd["run"] = 0
print(f"PUNTAJE (menor es mejor) = {sum(score):.1f}", flush=True)
time.sleep(10); stop = True
