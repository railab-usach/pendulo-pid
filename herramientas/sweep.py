#!/usr/bin/env python3
"""Barrido de estructura con ganancias fijas: compensacion (ffb), filtro (tau, dlpf) y rampa de SP.
Uno a la vez desde la base, 2 repeticiones por config; luego combina lo que mejoro y valida en 15/24/35."""
import serial, time, threading, statistics as st, sys, json
import os
PORT = os.environ.get("PUERTO", "/dev/cu.usbmodem14401")  # puerto del UNO de control
G = dict(kp=0.029, ki=0.1, kd=0.049)
U_TOPE = 15.0; T_STEP = 10.0; T_REST = 6.0; REPS = 2
ser = serial.Serial(PORT, 38400, timeout=0.1)
data = []; cmd = dict(sp=24.0, run=0, **G); stop = False; xtra = [None]
def reader():
    buf = b""
    while not stop:
        buf += ser.read(256)
        while b"\n" in buf:
            l, buf = buf.split(b"\n", 1); s = l.decode(errors="ignore").strip()
            if s.startswith("$T,"):
                v = s[3:].split(",")
                try: data.append((time.time(), float(v[0]), float(v[1]), float(v[2]), int(float(v[7]))))
                except: pass
def writer():
    while not stop:
        c = cmd
        if xtra[0]: ser.write(xtra[0].encode()); xtra[0] = None
        ser.write(f"$C,{c['sp']:.1f},{c['kp']:.3f},{c['ki']:.3f},{c['kd']:.3f},{c['run']}\n".encode()); time.sleep(0.1)
def setx(ffb, tau, dlpf, ramp):
    xtra[0] = f"$X,{ffb},{tau},{dlpf},{ramp}\n"; time.sleep(0.4)
def step(sp):
    cmd.update(sp=sp, run=1); t0 = time.time()
    while time.time() - t0 < T_STEP:
        time.sleep(0.05)
        if data and (abs(data[-1][1]) > 90 or data[-1][4] == 2): break
    cmd["run"] = 0; s = [x for x in data if x[0] >= t0]; time.sleep(T_REST)
    iae = sum(abs(x[2]) for x in s) * 0.05
    over = max(0.0, max(x[1] for x in s) - sp)
    tail = [x[1] for x in s if x[0] - t0 > T_STEP - 3]
    ss = abs(sp - st.mean(tail)); osc = st.pstdev(tail)
    return dict(cost=iae + 15*osc + 0.5*over**1.5 + 5*ss, iae=iae, over=over, ss=ss, osc=osc)
def evaluate(name, cfg, sp=24.0, reps=REPS):
    setx(*cfg); ms = [step(sp) for _ in range(reps)]
    m = {k: sum(x[k] for x in ms)/len(ms) for k in ms[0]}
    print(f"{name:<14} ffb={cfg[0]:<4} tau={cfg[1]:<5} dlpf={cfg[2]} rampa={cfg[3]:<3} SP={sp:<4} -> costo={m['cost']:.1f} IAE={m['iae']:.1f} sobrepaso={m['over']:.1f} err={m['ss']:.1f} osc={m['osc']:.2f}", flush=True)
    return m['cost']
threading.Thread(target=reader, daemon=True).start(); threading.Thread(target=writer, daemon=True).start()
time.sleep(8); print("telemetria OK" if data else "SIN telemetria", flush=True)
import os
base = tuple(json.loads(os.environ.get("BASE", "[20, 0.12, 3, 0]")))
variants = json.loads(os.environ["VARIANTS"]) if "VARIANTS" in os.environ else {"ff22": (22, 0.12, 3, 0), "rampa20": (20, 0.12, 3, 20), "rampa40": (20, 0.12, 3, 40),
            "tau0.25": (20, 0.25, 3, 0), "tau0.06": (20, 0.06, 3, 0), "dlpf4": (20, 0.12, 4, 0), "dlpf2": (20, 0.12, 2, 0)}
variants = {k: tuple(v) for k, v in variants.items()}
cb = evaluate("base", base)
res = {k: evaluate(k, v) for k, v in variants.items()}
cb2 = evaluate("base(repite)", base); cbm = (cb + cb2) / 2
print(f"\ncosto base promedio = {cbm:.1f}")
comb = list(base)
for k, v in res.items():
    if v < cbm - 3:
        for i in range(4):
            if variants[k][i] != base[i]:
                # dentro de un mismo parametro gana la variante de menor costo
                prev = [kk for kk in res if variants[kk][i] == comb[i] and kk != k]
                if comb[i] == base[i] or (prev and v < res[prev[0]]): comb[i] = variants[k][i]
comb = tuple(comb)
print(f"combinacion: {comb}", flush=True)
for sp in (15.0, 24.0, 35.0):
    evaluate("FINAL", comb, sp=sp)
json.dump(dict(comb=comb, gains=G), open("sweep_best.json", "w"))
stop = True
