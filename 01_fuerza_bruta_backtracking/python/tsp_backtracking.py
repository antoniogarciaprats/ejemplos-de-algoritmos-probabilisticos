"""Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje.

Ejercicio 1: Problema del Viajante (TSP) mediante Fuerza Bruta / Backtracking
             con poda por cota superior y soporte de rutas restringidas.

Optimizado para PyCharm (tipado estático, docstrings y biblioteca estándar).

Complejidad temporal teórica:  O((n - 1)!) en el peor caso.
Complejidad espacial teórica:  O(n) auxiliar en pila de recursión y listas.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import List, Optional

INF: int = 1_000_000_000


@dataclass
class ResultadoTSP:
    """Estructura de salida con la mejor ruta encontrada y métricas de búsqueda."""

    encontrado: bool = False
    mejor_costo: int = -1
    mejor_ruta: List[int] = field(default_factory=list)
    nodos_explorados: int = 0
    podas_realizadas: int = 0


def resolver_tsp_backtracking(dist: List[List[int]]) -> ResultadoTSP:
    """Resuelve el TSP de forma exacta mediante Backtracking con poda simple.

    Args:
        dist: Matriz cuadrada de costos/distancias (INF representa arista bloqueada).

    Returns:
        ResultadoTSP con costo óptimo, ciclo hamiltoniano (sin repetir nodo 0 al final)
        y contadores de nodos explorados y podas efectuadas.
    """
    n = len(dist)
    resultado = ResultadoTSP()
    if n == 0:
        return resultado

    visitado = [False] * n
    ruta_actual = [0] * n
    visitado[0] = True
    mejor_costo_ref = [float("inf")]

    def explorar(nivel: int, ciudad_actual: int, costo_actual: int) -> None:
        resultado.nodos_explorados += 1

        if nivel == n:
            retorno = dist[ciudad_actual][0]
            if retorno < INF:
                total = costo_actual + retorno
                if total < mejor_costo_ref[0]:
                    mejor_costo_ref[0] = total
                    resultado.mejor_costo = total
                    resultado.mejor_ruta = ruta_actual.copy()
                    resultado.encontrado = True
            return

        fila = dist[ciudad_actual]
        for siguiente in range(1, n):
            if visitado[siguiente]:
                continue
            arista = fila[siguiente]
            if arista >= INF:
                continue  # Restricción vial / enlace prohibido

            nuevo_costo = costo_actual + arista
            if resultado.encontrado and nuevo_costo >= mejor_costo_ref[0]:
                resultado.podas_realizadas += 1
                continue  # Poda por cota superior

            visitado[siguiente] = True
            ruta_actual[nivel] = siguiente
            explorar(nivel + 1, siguiente, nuevo_costo)
            visitado[siguiente] = False

    explorar(1, 0, 0)
    return resultado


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


def imprimir_resultado(
    titulo: str, matriz: List[List[int]], nombres: Optional[List[str]] = None
) -> None:
    """Imprime en formato legible la solución óptima y estadísticas de poda."""
    res = resolver_tsp_backtracking(matriz)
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
    print(
        f"Nodos explorados: {res.nodos_explorados} | "
        f"Podas realizadas: {res.podas_realizadas}\n"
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
    imprimir_resultado(
        "Red Logistica con Restriccion (1 <-> 4 bloqueada)", matriz_fija, nombres
    )

    matriz_lcg = generar_matriz_lcg(10, semilla=42)
    imprimir_resultado("Instancia Determinista LCG (semilla = 42)", matriz_lcg)


if __name__ == "__main__":
    main()
