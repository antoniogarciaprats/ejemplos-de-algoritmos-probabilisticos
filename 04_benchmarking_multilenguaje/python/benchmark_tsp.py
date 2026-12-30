"""Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje.

Ejercicio 4: Instrumentación de rendimiento en Python 3 (optimizado para PyCharm).
Mide tiempo de ejecución (sin sobrecarga de trazado) con `time.perf_counter_ns`
y pico de memoria del heap de Python con `tracemalloc`.

Salida CSV en stdout (redirigible a resultados_python.csv):
    lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb

Uso desde terminal o PyCharm:
    python benchmark_tsp.py > resultados_python.csv
"""

from __future__ import annotations

import time
import tracemalloc
from typing import Callable, List, Tuple

try:
    import resource  # POSIX (Linux / macOS)
    import sys

    def _rss_pico_kb() -> float:
        rss = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
        return rss / 1024.0 if sys.platform == "darwin" else float(rss)

except ImportError:

    def _rss_pico_kb() -> float:
        return 0.0


INF: int = 1_000_000_000
DP_INF: int = 10**15
SEMILLA_BASE: int = 42


def generar_matriz_lcg(n: int, semilla: int = SEMILLA_BASE) -> List[List[int]]:
    """Matriz simétrica determinista idéntica en C, C++, Java y Python."""
    matriz = [[0] * n for _ in range(n)]
    estado = semilla & 0x7FFFFFFF
    for i in range(n):
        for j in range(i + 1, n):
            estado = (estado * 1103515245 + 12345) & 0x7FFFFFFF
            peso = 10 + (estado % 90)
            matriz[i][j] = peso
            matriz[j][i] = peso
    return matriz


def bt_tsp(n: int, dist: List[List[int]]) -> int:
    visitado = [False] * n
    visitado[0] = True
    mejor = [DP_INF]
    encontrado = [False]

    def dfs(nivel: int, actual: int, costo: int) -> None:
        if nivel == n:
            ret = dist[actual][0]
            if ret < INF and costo + ret < mejor[0]:
                mejor[0] = costo + ret
                encontrado[0] = True
            return
        fila = dist[actual]
        for sig in range(1, n):
            if visitado[sig]:
                continue
            w = fila[sig]
            if w >= INF:
                continue
            nc = costo + w
            if encontrado[0] and nc >= mejor[0]:
                continue
            visitado[sig] = True
            dfs(nivel + 1, sig, nc)
            visitado[sig] = False

    dfs(1, 0, 0)
    return mejor[0] if encontrado[0] else -1


def held_karp_tsp(n: int, dist: List[List[int]]) -> int:
    num_masks = 1 << n
    dp = [DP_INF] * (num_masks * n)
    dp[n] = 0

    for mask in range(1, num_masks):
        if (mask & 1) == 0:
            continue
        base = mask * n
        for u in range(n):
            if (mask & (1 << u)) == 0:
                continue
            cu = dp[base + u]
            if cu >= DP_INF:
                continue
            fila = dist[u]
            for v in range(1, n):
                if mask & (1 << v):
                    continue
                w = fila[v]
                if w >= INF:
                    continue
                idx = (mask | (1 << v)) * n + v
                cand = cu + w
                if cand < dp[idx]:
                    dp[idx] = cand

    full = num_masks - 1
    mejor = DP_INF
    for u in range(1, n):
        cu = dp[full * n + u]
        ret = dist[u][0]
        if cu < DP_INF and ret < INF and cu + ret < mejor:
            mejor = cu + ret
    return mejor if mejor < DP_INF else -1


def vecino_cercano_tsp(n: int, dist: List[List[int]]) -> int:
    visitado = [False] * n
    actual = 0
    visitado[0] = True
    costo = 0

    for _ in range(1, n):
        mejor_v = -1
        mejor_d = INF
        fila = dist[actual]
        for v in range(n):
            if not visitado[v] and fila[v] < mejor_d:
                mejor_d = fila[v]
                mejor_v = v
        if mejor_v == -1:
            return -1
        visitado[mejor_v] = True
        costo += mejor_d
        actual = mejor_v

    ret = dist[actual][0]
    return costo + ret if ret < INF else -1


def medir_tiempo_y_memoria(
    fn: Callable[[int, List[List[int]]], int],
    n: int,
    dist: List[List[int]],
    repeticiones: int = 1,
) -> Tuple[int, float, float]:
    """Separa la medición de tiempo (sin overhead) del trazado de RAM (`tracemalloc`)."""
    t0 = time.perf_counter_ns()
    costo = -1
    for _ in range(repeticiones):
        costo = fn(n, dist)
    dt_ms = ((time.perf_counter_ns() - t0) / 1e6) / repeticiones

    tracemalloc.start()
    fn(n, dist)
    _, pico_bytes = tracemalloc.get_traced_memory()
    tracemalloc.stop()

    return costo, dt_ms, pico_bytes / 1024.0


def main() -> None:
    print("lenguaje,algoritmo,n,costo,tiempo_ms,memoria_alg_kb,rss_pico_kb")

    # Rangos acotados en Python para completar la prueba en pocos segundos
    for n in (4, 5, 6, 7, 8, 9, 10, 11):
        dist = generar_matriz_lcg(n)
        costo, dt_ms, mem_kb = medir_tiempo_y_memoria(bt_tsp, n, dist)
        print(f"Python,Backtracking,{n},{costo},{dt_ms:.4f},{mem_kb:.3f},{_rss_pico_kb():.1f}")

    for n in (4, 6, 8, 10, 12, 13, 14):
        dist = generar_matriz_lcg(n)
        costo, dt_ms, mem_kb = medir_tiempo_y_memoria(held_karp_tsp, n, dist)
        print(f"Python,Held-Karp,{n},{costo},{dt_ms:.4f},{mem_kb:.3f},{_rss_pico_kb():.1f}")

    for n in (4, 8, 12, 16, 25, 50, 100, 200, 400):
        dist = generar_matriz_lcg(n)
        reps = 100 if n <= 50 else 10
        costo, dt_ms, mem_kb = medir_tiempo_y_memoria(
            vecino_cercano_tsp, n, dist, repeticiones=reps
        )
        print(f"Python,VecinoMasCercano,{n},{costo},{dt_ms:.6f},{mem_kb:.3f},{_rss_pico_kb():.1f}")


if __name__ == "__main__":
    main()
