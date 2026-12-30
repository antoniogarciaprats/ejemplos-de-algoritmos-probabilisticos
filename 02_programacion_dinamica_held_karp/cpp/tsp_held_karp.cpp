/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 2: Algoritmo de Held-Karp (Programación Dinámica con bitmasks)
 *              con reconstrucción de la ruta óptima.
 *
 * Complejidad temporal teórica:  O(n^2 * 2^n)
 * Complejidad espacial teórica:  O(n * 2^n)
 *
 * Compilación recomendada:
 *   g++ -O2 -Wall -Wextra -std=c++17 tsp_held_karp.cpp -o tsp_held_karp
 */

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

constexpr int INF = 1'000'000'000;

struct ResultadoHeldKarp {
    bool encontrado = false;
    long long mejor_costo = std::numeric_limits<long long>::max();
    std::vector<int> mejor_ruta;
    std::size_t estados_dp = 0;
    std::size_t memoria_tablas_bytes = 0;
};

ResultadoHeldKarp resolver_held_karp(const std::vector<std::vector<int>>& dist) {
    ResultadoHeldKarp res;
    const int n = static_cast<int>(dist.size());
    if (n <= 0 || n > 22) {
        return res;
    }

    const std::size_t num_masks = static_cast<std::size_t>(1) << n;
    const std::size_t total_celdas = num_masks * static_cast<std::size_t>(n);
    constexpr long long DP_INF = std::numeric_limits<long long>::max() / 4;

    std::vector<long long> dp(total_celdas, DP_INF);
    std::vector<int> padre(total_celdas, -1);

    dp[static_cast<std::size_t>(1) * n + 0] = 0;

    for (std::size_t mask = 1; mask < num_masks; ++mask) {
        if ((mask & 1U) == 0) {
            continue;
        }
        const std::size_t base = mask * static_cast<std::size_t>(n);
        for (int u = 0; u < n; ++u) {
            if ((mask & (static_cast<std::size_t>(1) << u)) == 0) {
                continue;
            }
            const long long costo_u = dp[base + u];
            if (costo_u >= DP_INF) {
                continue;
            }
            for (int v = 1; v < n; ++v) {
                if ((mask & (static_cast<std::size_t>(1) << v)) != 0) {
                    continue;
                }
                const int arista = dist[u][v];
                if (arista >= INF) {
                    continue;
                }
                const std::size_t next_mask = mask | (static_cast<std::size_t>(1) << v);
                const std::size_t idx_next = next_mask * static_cast<std::size_t>(n) + v;
                const long long candidato = costo_u + arista;
                if (candidato < dp[idx_next]) {
                    dp[idx_next] = candidato;
                    padre[idx_next] = u;
                }
            }
        }
    }

    const std::size_t full_mask = num_masks - 1;
    long long mejor = DP_INF;
    int ultimo = -1;
    for (int u = 1; u < n; ++u) {
        const long long costo_u = dp[full_mask * static_cast<std::size_t>(n) + u];
        const int retorno = dist[u][0];
        if (costo_u < DP_INF && retorno < INF) {
            const long long total = costo_u + retorno;
            if (total < mejor) {
                mejor = total;
                ultimo = u;
            }
        }
    }

    res.estados_dp = total_celdas;
    res.memoria_tablas_bytes = total_celdas * (sizeof(long long) + sizeof(int));

    if (ultimo == -1) {
        return res;
    }

    res.encontrado = true;
    res.mejor_costo = mejor;
    res.mejor_ruta.assign(n, 0);

    std::size_t mask_actual = full_mask;
    int nodo = ultimo;
    for (int pos = n - 1; pos >= 1; --pos) {
        res.mejor_ruta[pos] = nodo;
        const int prev = padre[mask_actual * static_cast<std::size_t>(n) + nodo];
        mask_actual ^= (static_cast<std::size_t>(1) << nodo);
        nodo = prev;
    }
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
             const std::vector<std::vector<int>>& matriz,
             const std::vector<std::string>& nombres = {}) {
    ResultadoHeldKarp res = resolver_held_karp(matriz);
    std::cout << "=== " << titulo << " (n = " << matriz.size() << ") ===\n";
    if (!res.encontrado) {
        std::cout << "No existe un ciclo hamiltoniano factible.\n\n";
        return;
    }
    std::cout << "Costo minimo optimo: " << res.mejor_costo << '\n';
    std::cout << "Ruta optima: ";
    const bool con_nombres = nombres.size() == matriz.size();
    for (int nodo : res.mejor_ruta) {
        std::cout << nodo;
        if (con_nombres) {
            std::cout << " (" << nombres[nodo] << ")";
        }
        std::cout << " -> ";
    }
    std::cout << "0";
    if (con_nombres) {
        std::cout << " (" << nombres[0] << ")";
    }
    std::cout << '\n';
    std::cout << std::fixed << std::setprecision(2)
              << "Estados DP (n * 2^n): " << res.estados_dp
              << " | Memoria tablas DP: "
              << static_cast<double>(res.memoria_tablas_bytes) / 1024.0
              << " KB\n\n";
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
    mostrar("Red Logistica con Restriccion (1 <-> 4 bloqueada)", matriz_fija, nombres);
    mostrar("Instancia Determinista LCG (semilla = 42, n = 10)", generar_matriz_lcg(10, 42ULL));
    mostrar("Instancia Determinista LCG (semilla = 42, n = 15)", generar_matriz_lcg(15, 42ULL));
    return 0;
}
