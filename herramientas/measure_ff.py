#!/usr/bin/env python3
"""Mide el acelerador de equilibrio u_eq(theta) con el PID actual y ajusta u = A + B*sin(theta)."""
import serial, sys, time, threading, math, statistics as st
import os
PORT = os.environ.get("PUERTO", "/dev/cu.usbmodem14401")  # puerto del UNO de control
G = dict(kp=0.021, ki=0.4, kd=0.035)
SPS = [10, 20, 30, 40, 50]
ser = serial.Serial(PORT, 38400, timeout=0.1)
data = []; cmd = dict(sp=10.0, run=0, **G); stop = False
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
        c = cmd; ser.write(f"$C,{c['sp']:.1f},{c['kp']:.3f},{c['ki']:.3f},{c['kd']:.3f},{c['run']}\n".encode()); time.sleep(0.1)
threading.Thread(target=reader, daemon=True).start(); threading.Thread(target=writer, daemon=True).start()
time.sleep(8); print("telemetria:", data[-1] if data else None)
pts = []
for sp in SPS:
    cmd.update(sp=float(sp), run=1); t0 = time.time(); ok = True
    while time.time() - t0 < 14:
        time.sleep(0.05)
        if data and (data[-1][1] > 90 or data[-1][3] == 2): ok = False; break
    cmd["run"] = 0
    w = [x for x in data if x[0] > t0 + 9]
    if ok and w:
        a = st.mean(x[1] for x in w); u = st.mean(x[2] for x in w)
        print(f"SP={sp:>3}  ang={a:5.1f}  u_eq={u:5.2f} %  (max u {max(x[2] for x in w):.1f})")
        if abs(a - sp) < 2 and u < 14.5: pts.append((math.sin(math.radians(a)), u))
    time.sleep(6)
if len(pts) >= 2:
    n = len(pts); sx = sum(p[0] for p in pts); sy = sum(p[1] for p in pts)
    sxx = sum(p[0]**2 for p in pts); sxy = sum(p[0]*p[1] for p in pts)
    B = (n*sxy - sx*sy) / (n*sxx - sx*sx); A = (sy - B*sx) / n
    print(f"\nAJUSTE: u_eq = {A:.2f} + {B:.2f}*sin(theta)   (puntos validos: {n})")
stop = True
