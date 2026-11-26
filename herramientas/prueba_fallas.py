"""Prueba en el banco la deteccion de choque inyectando fallas por software ($Z), sin golpes reales.
Uso: python3 herramientas/prueba_fallas.py /dev/cu.usbmodemXXXX [--motor]
Sin --motor todo corre en "modo seco" (ESC fijo en minimo). Con --motor agrega un ensayo con la helice
girando a SP 10 grados, dentro del tope de 15 %. El cable D0 de la pantalla debe estar suelto."""
import sys, time, serial

port = sys.argv[1]; MOTOR = "--motor" in sys.argv
s = serial.Serial(port, 38400, timeout=0.02)
GAINS = (0.029, 0.1, 0.049)
tel = {}

def send(line): s.write((line + "\n").encode())

def pump(sp, gains, run, secs, inject=None, at=None):
    """Mantiene vivo el enlace (10 Hz) por 'secs' s; devuelve [(t, ang, u, estado, causa)]."""
    out, t0, done, buf = [], time.time(), False, b""
    while time.time() - t0 < secs:
        t = time.time() - t0
        if inject and not done and t >= at: send(inject); done = True
        send("$C,%.1f,%.3f,%.3f,%.3f,%d" % (sp, *gains, run))
        end = time.time() + 0.1
        while time.time() < end:
            buf += s.read(200)
            while b"\n" in buf:
                ln, buf = buf.split(b"\n", 1); f = ln.decode(errors="ignore").strip().split(",")
                if f[0] == "$T" and len(f) >= 10:
                    try: out.append((round(t, 2), float(f[1]), float(f[3]), int(f[8]), int(f[9])))
                    except ValueError: pass
    return out

def stop():
    pump(0, (0, 0, 0), 0, 1.0); send("$Z,0"); send("$Z,9,1")

def report(name, rows, want):
    fl = [r for r in rows if r[3] == 2]
    got = fl[0][4] if fl else 0
    t = fl[0][0] if fl else None
    umax_after = max((r[2] for r in fl), default=0)
    ok = got == want and (not fl or umax_after == 0)
    print(f"{'OK ' if ok else 'MAL'} {name}: causa {got} (esperada {want})" + (f" a t={t:.1f}s, u tras la falla={umax_after}%" if fl else "") +
          f" | angulo {min(r[1] for r in rows):.1f}..{max(r[1] for r in rows):.1f}, u max {max(r[2] for r in rows):.1f}%")
    return ok

print("Esperando arranque (calibra 2 s + arma ESC 3 s)..."); time.sleep(7); s.reset_input_buffer()
send("$Z,0"); send("$Z,9,1")
r = pump(0, (0, 0, 0), 0, 2); print("Detenido: estado", r[-1][3], "causa", r[-1][4], "angulo", r[-1][1])
res = []
res.append(report("1 corre en seco 10 s, sin inyeccion (falsa alarma)", pump(0, (0, 0, 0), 1, 10), 0)); stop()
res.append(report("2 salto de gyro 200 °/s", pump(0, (0, 0, 0), 1, 4, "$Z,1,200", 2), 6)); stop()
res.append(report("3 salto de gyro durante el 1er s (debe ignorarse)", pump(0, (0, 0, 0), 1, 4, "$Z,1,200", 0.3), 0)); stop()
res.append(report("4 salto chico 100 °/s (no debe disparar)", pump(0, (0, 0, 0), 1, 4, "$Z,1,100", 2), 0)); stop()
res.append(report("5 vibracion 60 °/s", pump(0, (0, 0, 0), 1, 5, "$Z,3,60", 2), 8)); stop()
res.append(report("6 vibracion 20 °/s (no debe disparar)", pump(0, (0, 0, 0), 1, 5, "$Z,3,20", 2), 0)); stop()
res.append(report("7 brazo bloqueado: angulo -20°, SP 10, PID real en seco", pump(10, GAINS, 1, 8, "$Z,2,-20", 1.5), 7)); stop()
r = pump(0, (0, 0, 0), 0, 1.5); res.append(r[-1][3] == 0); print(("OK " if res[-1] else "MAL") + " 8 STOP limpia la falla: estado", r[-1][3])
if MOTOR:
    send("$Z,9,0")
    res.append(report("9 MOTOR real SP 10, 20 s (falsa alarma)", pump(10, GAINS, 1, 20), 0))
    res.append(report("10 MOTOR real SP 10 + salto de gyro: debe cortar", pump(10, GAINS, 1, 6, "$Z,1,200", 3), 6))
    stop()
print(f"\n{sum(res)}/{len(res)} pruebas OK")
