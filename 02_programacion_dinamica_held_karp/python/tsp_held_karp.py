"""Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje.

Ejercicio 2: Algoritmo de Held-Karp (Programación Dinámica con bitmasks)
             con reconstrucción completa de la ruta óptima.

Optimizado para PyCharm (tipado estático, docstrings y biblioteca estándar).

Complejidad temporal teórica:  O(n^2 * 2^n)
Complejidad espacial teórica:  O(n * 2^n)
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import List, Optional

INF: int = 1_000_000_000
DP_INF: int = 10**15


@dataclass
class ResultadoHeldKarp:
    """Resultado exacto obtenido mediante el algoritmo de Held-Karp."""

    encontrado: bool = False
    mejor_costo: int = -1
    mejor_ruta: List[int] = field(default_factory=list)
    estados_dp: int = 0


def resolver_tsp_held_karp(dist: List[List[int]]) -> ResultadoHeldKarp:
    """Resuelve el TSP con Programación Dinámica sobre subconjuntos (máscaras de bits).

    Usa arreglos planos 1D (`dp` y `padre`) para mejorar la eficiencia en memoria
    y evitar la sobrecarga de listas anidadas en Python.
    """
    n = len(dist)
    res = ResultadoHeldKarp()
    if n == 0 or n > 20:
        return res

    num_masks = 1 << n
    total_celdas = num_masks * n
    res.estados_dp = total_celdas

    dp = [DP_INF] * total_celdas
    padre = [-1] * total_celdas
    dp[1 * n] = 0  # mask = {0}, último nodo = 0

    for mask in range(1, num_masks):
        if (mask & 1) == 0:
            continue
        base = mask * n
        for u in range(n):
            if (mask & (1 << u)) == 0:
                continue
            costo_u = dp[base + u]
            if costo_u >= DP_INF:
                continue
            fila = dist[u]
            for v in range(1, n):
                if mask & (1 << v):
                    continue
                arista = fila[v]
                if arista >= INF:
                    continue
                next_mask = mask | (1 << v)
                idx_next = next_mask * n + v
                candidato = costo_u + arista
                if candidato < dp[idx_next]:
                    dp[idx_next] = candidato
                    padre[idx_next] = u

    full_mask = num_masks - 1
    mejor_costo = DP_INF
    ultimo = -1
    for u in range(1, n):
        costo_u = dp[full_mask * n + u]
        retorno = dist[u][0]
        if costo_u < DP_INF and retorno < INF:
            total = costo_u + retorno
            if total < mejor_costo:
                mejor_costo = total
                ultimo = u

    if ultimo == -1:
        return res

    # Reconstrucción inversa de la ruta óptima
    ruta = [0] * n
    mask_actual = full_mask
    nodo = ultimo
    for pos in range(n - 1, 0, -1):
        ruta[pos] = nodo
        prev = padre[mask_actual * n + nodo]
        mask_actual ^= 1 << nodo
        nodo = prev

    res.encontrado = True
    res.mejor_costo = mejor_costo
    res.mejor_ruta = ruta
    return res


def generar_matriz_lcg(n: int, semilla: int = 42) -> List[List[int]]:
    """Genera una matriz simétrica determinista idéntica en C, C++, Java y Python."""
    matriz = [[0] * n for _ in range(n)]
    estado = semilla & 0x7FFFFFFF
    for i in range(n):
        for j in range(i + 1, n):
            estado = (estado * 1103515245 + 12345) & 0x7FFFFFFF
            peso = 10 + (estado % 90)
            matriz[i][j] = peso
            matriz[j][i] = peso
    return matriz


def mostrar(
    titulo: str, matriz: List[List[int]], nombres: Optional[List[str]] = None
) -> None:
    res = resolver_tsp_held_karp(matriz)
    print(f"=== {titulo} (n = {len(matriz)}) ===")
    if not res.encontrado:
        print("No existe un ciclo hamiltoniano factible.\n")
        return

    print(f"Costo minimo optimo: {res.mejor_costo}")
    con_nombres = nombres is not None and len(nombres) == len(matriz)
    etiquetas = [
        f"{nodo} ({nombres[nodo]})" if con_nombres and nombres else str(nodo)
        for nodo in res.mejor_ruta
    ]
    cierre = f"0 ({nombres[0]})" if con_nombres and nombres else "0"
    print(f"Ruta optima: {' -> '.join(etiquetas)} -> {cierre}")
    print(f"Estados DP (n * 2^n): {res.estados_dp}\n")


def main() -> None:
    nombres = [
        "Almacen Central",
        "Poligono Norte",
        "Puerto Logistico",
        "Centro Urbano",
        "Parque Tecnologico",
        "Estacion Sur",
    ]
    matriz_fija = [
        [0, 18, 32, 25, 40, 29],
        [18, 0, 21, 34, INF, 37],
        [32, 21, 0, 16, 28, 23],
        [25, 34, 16, 0, 19, 31],
        [40, INF, 28, 19, 0, 15],
        [29, 37, 23, 31, 15, 0],
    ]
    mostrar(
        "Red Logistica con Restriccion (1 <-> 4 bloqueada)", matriz_fija, nombres
    )
    mostrar(
        "Instancia Determinista LCG (semilla = 42, n = 10)",
        generar_matriz_lcg(10, 42),
    )
    mostrar(
        "Instancia Determinista LCG (semilla = 42, n = 15)",
        generar_matriz_lcg(15, 42),
    )


if __name__ == "__main__":
    main()
