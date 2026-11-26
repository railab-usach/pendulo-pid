"""Genera los graficos de docs/graficos/ a partir de los registros de datos/.
Uso: python3 herramientas/graficos.py   (necesita matplotlib)"""
import re, math, pathlib
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

D = pathlib.Path(__file__).resolve().parent.parent / "datos/ensayos-2026-11-26"
O = pathlib.Path(__file__).resolve().parent.parent / "docs/graficos"
AZUL, NAR, GRIS = "#2a6fdb", "#e8590c", "#868e96"
plt.rcParams.update({"font.size": 11, "axes.spines.top": False, "axes.spines.right": False})

# 1) Acelerador necesario para sostener cada angulo (compensacion de gravedad)
pts = [tuple(map(float, m)) for m in re.findall(r"SP=\s*(\d+)\s+ang=\s*([\d.]+)\s+u_eq=\s*([\d.]+)", (D / "ff_log.txt").read_text())]
fig, ax = plt.subplots(figsize=(6.4, 3.6))
th = [i for i in range(0, 46)]
ax.plot(th, [22.01 * math.sin(math.radians(t)) - 0.12 for t in th], color=GRIS, ls="--", label="ajuste: 22·sin(θ)")
ax.plot(th, [18 * math.sin(math.radians(t)) for t in th], color=NAR, label="usado en el firmware: 18·sin(SP)")
ok = [p for p in pts if p[2] < 15]
ax.scatter([p[1] for p in ok], [p[2] for p in ok], color=AZUL, zorder=3, label="medido en el banco")
ax.axhline(15, color="k", lw=0.8); ax.text(1, 15.3, "tope del ESC (15 %)", fontsize=9)
ax.set_xlabel("ángulo del brazo [°]"); ax.set_ylabel("acelerador [%]")
ax.set_title("¿Cuánto acelerador sostiene cada ángulo?"); ax.legend(frameon=False, fontsize=9)
fig.tight_layout(); fig.savefig(O / "compensacion-gravedad.svg"); plt.close(fig)

# 2) Prueba de uso real: cambios de setpoint con las ganancias finales
txt = (D / "seq_sweep.txt").read_text().split("===")[1]
rows = re.findall(r"SP\s+(\d+)->(\d+)\s+sobrepaso=\s*([\d.]+).*?err_final=([\d.]+)", txt)
lab = [f"{a}→{b}°" for a, b, *_ in rows]
fig, ax = plt.subplots(figsize=(6.4, 3.6))
x = range(len(rows)); w = 0.38
ax.bar([i - w / 2 for i in x], [float(r[2]) for r in rows], w, color=AZUL, label="sobrepaso [°]")
ax.bar([i + w / 2 for i in x], [float(r[3]) for r in rows], w, color=NAR, label="error final [°]")
ax.set_xticks(list(x), lab); ax.set_ylabel("grados")
ax.set_title("Cambios de setpoint en marcha (Kp 0.029, Ki 0.1, Kd 0.049)"); ax.legend(frameon=False)
fig.tight_layout(); fig.savefig(O / "cambios-de-setpoint.svg"); plt.close(fig)

# 3) Ajuste automatico: costo de cada prueba (menor es mejor)
c = [float(v) for v in re.findall(r"costo=([\d.]+) IAE", (D / "autotune_log7.txt").read_text())]
best = [min(c[: i + 1]) for i in range(len(c))]
fig, ax = plt.subplots(figsize=(6.4, 3.4))
ax.plot(range(1, len(c) + 1), c, "o", color=GRIS, ms=5, label="cada prueba")
ax.plot(range(1, len(c) + 1), best, color=AZUL, lw=2, label="mejor hasta ahora")
ax.set_xlabel("prueba n°"); ax.set_ylabel("costo (menor = mejor)")
ax.set_title("Ajuste automático de las ganancias"); ax.legend(frameon=False)
fig.tight_layout(); fig.savefig(O / "ajuste-automatico.svg"); plt.close(fig)
print("OK:", *sorted(p.name for p in O.glob("*.svg")))
