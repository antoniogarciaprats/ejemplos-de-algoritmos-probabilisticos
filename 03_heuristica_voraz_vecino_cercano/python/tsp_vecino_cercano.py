"""Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje.

Ejercicio 3: Heurística Voraz del Vecino Más Cercano (Nearest Neighbor)
             para el Problema del Viajante (TSP) con rutas restringidas.

Optimizado para PyCharm (tipado estático, docstrings y biblioteca estándar).

Complejidad temporal teórica:  O(n^2)
Complejidad espacial teórica:  O(n) auxiliar
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import List, Optional

INF: int = 1_000_000_000


@dataclass
class ResultadoVoraz:
    """Ruta factible y costo aproximado obtenidos por la heurística voraz."""

    encontrado: bool = False
    costo: int = 0
    ruta: List[int] = field(default_factory=list)


def resolver_vecino_mas_cercano(
    dist: List[List[int]], origen: int = 0
) -> ResultadoVoraz:
    """Construye un ciclo TSP seleccionando siempre el nodo no visitado más próximo."""
    n = len(dist)
    res = ResultadoVoraz()
    if n == 0 or not (0 <= origen < n):
        return res

    visitado = [False] * n
    actual = origen
    visitado[actual] = True
    ruta = [actual]
    costo_total = 0

    for _ in range(1, n):
        mejor_vecino = -1
        mejor_dist = INF
        fila = dist[actual]

        for candidato in range(n):
            if not visitado[candidato] and fila[candidato] < mejor_dist:
                mejor_dist = fila[candidato]
                mejor_vecino = candidato

        if mejor_vecino == -1:
            return res  # Callejón sin salida por restricción vial

        visitado[mejor_vecino] = True
        ruta.append(mejor_vecino)
        costo_total += mejor_dist
        actual = mejor_vecino

    retorno = dist[actual][origen]
    if retorno >= INF:
        return res

    res.encontrado = True
    res.costo = costo_total + retorno
    res.ruta = ruta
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
    titulo: str,
    dist: List[List[int]],
    nombres: Optional[List[str]] = None,
    origen: int = 0,
) -> None:
    n = len(dist)
    res = resolver_vecino_mas_cercano(dist, origen)
    print(f"=== {titulo} (n = {n}, origen = {origen}) ===")
    if not res.encontrado:
        print("La heuristica no encontro una ruta factible.\n")
        return

    print(f"Costo heuristico: {res.costo}")
    if n <= 20:
        con_nombres = nombres is not None and len(nombres) == n
        etiquetas = [
            f"{nodo} ({nombres[nodo]})" if con_nombres and nombres else str(nodo)
            for nodo in res.ruta
        ]
        cierre = f"{origen} ({nombres[origen]})" if con_nombres and nombres else str(origen)
        print(f"Ruta voraz: {' -> '.join(etiquetas)} -> {cierre}\n")
    else:
        print(
            f"Ruta voraz: {res.ruta[0]} -> {res.ruta[1]} -> {res.ruta[2]} "
            f"-> ... -> {res.ruta[-1]} -> {origen} (ruta de {n} nodos)\n"
        )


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
        "Red Logistica con Restriccion (1 <-> 4 bloqueada)",
        matriz_fija,
        nombres,
        origen=0,
    )
    mostrar(
        "Instancia Determinista LCG (semilla = 42, n = 10)",
        generar_matriz_lcg(10, 42),
    )
    mostrar(
        "Instancia Escalable LCG (semilla = 42, n = 200)",
        generar_matriz_lcg(200, 42),
    )


if __name__ == "__main__":
    main()
