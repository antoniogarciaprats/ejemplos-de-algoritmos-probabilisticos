"""Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje.

Genera gráficas empíricas de tiempo de ejecución y consumo de memoria RAM
frente al tamaño de entrada `n`, contrastando los resultados medidos en
C, C++, Java y Python frente a las cotas teóricas O((n-1)!), O(n^2 * 2^n) y O(n^2).

Dependencias opcionales (instalar en el venv de PyCharm):
    pip install matplotlib numpy pandas

Uso:
    python graficas_benchmarking.py resultados_c.csv resultados_cpp.csv resultados_java.csv resultados_python.csv
"""

from __future__ import annotations

import math
import sys
from pathlib import Path
from typing import List

try:
    import matplotlib.pyplot as plt
    import numpy as np
    import pandas as pd
except ImportError as exc:
    raise SystemExit(
        "Faltan librerías para graficar. Ejecuta: pip install matplotlib numpy pandas"
    ) from exc


def cargar_csvs(rutas: List[str]) -> pd.DataFrame:
    """Combina los archivos CSV producidos por los ejecutables de cada lenguaje."""
    marcos = []
    for ruta in rutas:
        path = Path(ruta)
        if not path.exists():
            print(f"[Aviso] Archivo no encontrado, se omite: {path}")
            continue
        marcos.append(pd.read_csv(path))

    if not marcos:
        raise SystemExit("No se pudo cargar ningún archivo CSV válido.")
    return pd.concat(marcos, ignore_index=True)


def curva_teorica_normalizada(ns: np.ndarray, tiempos: np.ndarray, formula: str) -> np.ndarray:
    """Escala una cota asintótica teórica al último punto empírico positivo."""
    valores = np.zeros_like(ns, dtype=float)
    for i, n_val in enumerate(ns):
        n_int = int(n_val)
        if formula == "factorial":
            valores[i] = float(math.factorial(max(n_int - 1, 1)))
        elif formula == "held_karp":
            valores[i] = float((n_int**2) * (2**n_int))
        elif formula == "cuadratica":
            valores[i] = float(n_int**2)
    ultimo_val = valores[-1] if valores[-1] > 0 else 1.0
    escala = max(float(tiempos[-1]), 1e-6) / ultimo_val
    return valores * escala


def generar_panel_comparativo(df: pd.DataFrame, salida: Path) -> None:
    """Genera una figura 2x3: tiempo (fila superior) y RAM (fila inferior) por paradigma."""
    algoritmos = [
        ("Backtracking", "O((n-1)!)", "factorial"),
        ("Held-Karp", "O(n² · 2ⁿ)", "held_karp"),
        ("VecinoMasCercano", "O(n²)", "cuadratica"),
    ]
    colores = {
        "C": "#1f4e79",
        "C++": "#2e75b6",
        "Java": "#c55a11",
        "Python": "#548235",
    }

    fig, axes = plt.subplots(2, 3, figsize=(16, 9), constrained_layout=True)
    fig.suptitle(
        "Módulo 9: Benchmarking Multilenguaje TSP (Empírico vs. Cotas Teóricas)",
        fontsize=14,
        fontweight="bold",
    )

    for col, (alg, etiqueta_o, formula) in enumerate(algoritmos):
        sub = df[df["algoritmo"] == alg].sort_values("n")
        ax_t = axes[0, col]
        ax_m = axes[1, col]

        for lang, grupo in sub.groupby("lenguaje"):
            color = colores.get(str(lang), None)
            ax_t.plot(
                grupo["n"],
                grupo["tiempo_ms"],
                marker="o",
                linewidth=2,
                label=str(lang),
                color=color,
            )
            ax_m.plot(
                grupo["n"],
                grupo["memoria_alg_kb"],
                marker="s",
                linewidth=2,
                label=str(lang),
                color=color,
            )

        # Cota teórica de referencia anclada a Python o al lenguaje más lento disponible
        if not sub.empty:
            ref_lang = "Python" if "Python" in sub["lenguaje"].values else sub["lenguaje"].iloc[0]
            ref = sub[sub["lenguaje"] == ref_lang].sort_values("n")
            ns_ref = ref["n"].to_numpy()
            ts_ref = ref["tiempo_ms"].to_numpy()
            if len(ns_ref) >= 2:
                y_teo = curva_teorica_normalizada(ns_ref, ts_ref, formula)
                ax_t.plot(
                    ns_ref,
                    y_teo,
                    linestyle="--",
                    color="#444444",
                    linewidth=1.5,
                    label=f"Ref. {etiqueta_o}",
                )

        ax_t.set_title(f"{alg} — Tiempo ({etiqueta_o})")
        ax_t.set_xlabel("Tamaño de entrada (n ciudades)")
        ax_t.set_ylabel("Tiempo de ejecución (ms)")
        if alg in ("Backtracking", "Held-Karp"):
            ax_t.set_yscale("log")
        ax_t.grid(True, linestyle=":", alpha=0.6)
        ax_t.legend(fontsize=8)

        ax_m.set_title(f"{alg} — Memoria del algoritmo")
        ax_m.set_xlabel("Tamaño de entrada (n ciudades)")
        ax_m.set_ylabel("Memoria asignada / pico (KB)")
        if alg == "Held-Karp":
            ax_m.set_yscale("log")
        ax_m.grid(True, linestyle=":", alpha=0.6)
        ax_m.legend(fontsize=8)

    fig.savefig(salida, dpi=180)
    plt.close(fig)
    print(f"Gráfica guardada en: {salida.resolve()}")


def main() -> None:
    rutas = sys.argv[1:]
    if not rutas:
        # Por defecto busca archivos resultados_*.csv en el directorio actual
        rutas = sorted(str(p) for p in Path(".").glob("resultados_*.csv"))
    if not rutas:
        raise SystemExit(
            "Uso: python graficas_benchmarking.py resultados_c.csv resultados_cpp.csv ..."
        )

    df = cargar_csvs(rutas)
    print("\n=== Resumen de verificación de costos idénticos (n = 10) ===")
    verif = df[df["n"] == 10][["lenguaje", "algoritmo", "n", "costo", "tiempo_ms"]]
    if not verif.empty:
        print(verif.to_string(index=False))

    generar_panel_comparativo(df, Path("comparativa_benchmarking_tsp.png"))


if __name__ == "__main__":
    main()
