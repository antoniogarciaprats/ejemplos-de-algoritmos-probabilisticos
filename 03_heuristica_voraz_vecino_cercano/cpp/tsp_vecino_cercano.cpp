/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 3: Heurística Voraz del Vecino Más Cercano (Nearest Neighbor)
 *              para el Problema del Viajante (TSP) con rutas restringidas.
 *
 * Complejidad temporal teórica:  O(n^2)
 * Complejidad espacial teórica:  O(n) auxiliar
 *
 * Compilación recomendada:
 *   g++ -O2 -Wall -Wextra -std=c++17 tsp_vecino_cercano.cpp -o tsp_vecino_cercano
 */

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

constexpr int INF = 1'000'000'000;

struct ResultadoVoraz {
    bool encontrado = false;
    long long costo = 0;
    std::vector<int> ruta;
};

ResultadoVoraz vecino_mas_cercano(const std::vector<std::vector<int>>& dist, int origen = 0) {
    ResultadoVoraz res;
    const int n = static_cast<int>(dist.size());
    if (n <= 0 || origen < 0 || origen >= n) {
        return res;
    }

    std::vector<bool> visitado(n, false);
    res.ruta.reserve(n);
    int actual = origen;
    visitado[actual] = true;
    res.ruta.push_back(actual);

    for (int paso = 1; paso < n; ++paso) {
        int mejor_vecino = -1;
        int mejor_dist = INF;
        for (int candidato = 0; candidato < n; ++candidato) {
            if (visitado[candidato]) {
                continue;
            }
            const int w = dist[actual][candidato];
            if (w < mejor_dist) {
                mejor_dist = w;
                mejor_vecino = candidato;
            }
        }
        if (mejor_vecino == -1) {
            res.ruta.clear();
            return res;
        }
        visitado[mejor_vecino] = true;
        res.ruta.push_back(mejor_vecino);
        res.costo += mejor_dist;
        actual = mejor_vecino;
    }

    const int retorno = dist[actual][origen];
    if (retorno >= INF) {
        res.ruta.clear();
        return res;
    }
    res.costo += retorno;
    res.encontrado = true;
    return res;
}

std::vector<std::vector<int>> generar_matriz_lcg(int n, std::uint64_t semilla) {
    std::vector<std::vector<int>> matriz(n, std::vector<int>(n, 0));
    std::uint64_t estado = semilla & 0x7FFFFFFFULL;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            estado = (estado * 1103515245ULL + 12345ULL) & 0x7FFFFFFFULL;
            int w = 10 + static_cast<int>(estado % 90ULL);
            matriz[i][j] = w;
            matriz[j][i] = w;
        }
    }
    return matriz;
}

void mostrar(const std::string& titulo,
             const std::vector<std::vector<int>>& dist,
             const std::vector<std::string>& nombres = {},
             int origen = 0) {
    const int n = static_cast<int>(dist.size());
    ResultadoVoraz res = vecino_mas_cercano(dist, origen);

    std::cout << "=== " << titulo << " (n = " << n << ", origen = " << origen << ") ===\n";
    if (!res.encontrado) {
        std::cout << "La heuristica no encontro una ruta factible.\n\n";
        return;
    }

    std::cout << "Costo heuristico: " << res.costo << '\n';
    std::cout << "Ruta voraz: ";
    const bool con_nombres = nombres.size() == dist.size();
    if (n <= 20) {
        for (int nodo : res.ruta) {
            std::cout << nodo;
            if (con_nombres) {
                std::cout << " (" << nombres[nodo] << ")";
            }
            std::cout << " -> ";
        }
        std::cout << origen;
        if (con_nombres) {
            std::cout << " (" << nombres[origen] << ")";
        }
        std::cout << "\n\n";
    } else {
        std::cout << res.ruta[0] << " -> " << res.ruta[1] << " -> " << res.ruta[2]
                  << " -> ... -> " << res.ruta.back() << " -> " << origen
                  << " (ruta de " << n << " nodos)\n\n";
    }
}

int main() {
    const std::vector<std::string> nombres = {
        "Almacen Central",
        "Poligono Norte",
        "Puerto Logistico",
        "Centro Urbano",
        "Parque Tecnologico",
        "Estacion Sur"
    };
    const std::vector<std::vector<int>> matriz_fija = {
        {  0,  18,  32,  25,  40,  29 },
        { 18,   0,  21,  34, INF,  37 },
        { 32,  21,   0,  16,  28,  23 },
        { 25,  34,  16,   0,  19,  31 },
        { 40, INF,  28,  19,   0,  15 },
        { 29,  37,  23,  31,  15,   0 }
    };
    mostrar("Red Logistica con Restriccion (1 <-> 4 bloqueada)", matriz_fija, nombres, 0);
    mostrar("Instancia Determinista LCG (semilla = 42, n = 10)", generar_matriz_lcg(10, 42ULL));
    mostrar("Instancia Escalable LCG (semilla = 42, n = 200)", generar_matriz_lcg(200, 42ULL));
    return 0;
}
