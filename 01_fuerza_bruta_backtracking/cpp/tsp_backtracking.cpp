/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 1: Problema del Viajante (TSP) mediante Fuerza Bruta / Backtracking
 *              con poda por cota superior y soporte de rutas restringidas.
 *
 * Complejidad temporal teórica:  O((n - 1)!) en el peor caso.
 * Complejidad espacial teórica:  O(n) auxiliar en pila y vectores.
 *
 * Compilación recomendada:
 *   g++ -O2 -Wall -Wextra -std=c++17 tsp_backtracking.cpp -o tsp_backtracking
 */

#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

constexpr int INF = 1'000'000'000;

struct ResultadoTSP {
    bool encontrado = false;
    long long mejor_costo = std::numeric_limits<long long>::max();
    std::vector<int> mejor_ruta;
    long long nodos_explorados = 0;
    long long podas_realizadas = 0;
};

class SolucionadorBacktracking {
public:
    explicit SolucionadorBacktracking(const std::vector<std::vector<int>>& matriz)
        : n_(static_cast<int>(matriz.size())),
          dist_(matriz),
          visitado_(n_, false),
          ruta_actual_(n_, -1) {}

    ResultadoTSP resolver() {
        resultado_ = ResultadoTSP{};
        if (n_ == 0) {
            return resultado_;
        }
        visitado_[0] = true;
        ruta_actual_[0] = 0;
        explorar(1, 0, 0);
        return resultado_;
    }

private:
    void explorar(int nivel, int ciudad_actual, long long costo_actual) {
        resultado_.nodos_explorados++;

        if (nivel == n_) {
            const int retorno = dist_[ciudad_actual][0];
            if (retorno < INF) {
                const long long total = costo_actual + retorno;
                if (total < resultado_.mejor_costo) {
                    resultado_.mejor_costo = total;
                    resultado_.mejor_ruta = ruta_actual_;
                    resultado_.encontrado = true;
                }
            }
            return;
        }

        for (int siguiente = 1; siguiente < n_; ++siguiente) {
            if (visitado_[siguiente]) {
                continue;
            }
            const int arista = dist_[ciudad_actual][siguiente];
            if (arista >= INF) {
                continue; // Arista bloqueada / restricción logística
            }
            const long long nuevo_costo = costo_actual + arista;
            if (resultado_.encontrado && nuevo_costo >= resultado_.mejor_costo) {
                resultado_.podas_realizadas++;
                continue; // Poda por cota superior
            }

            visitado_[siguiente] = true;
            ruta_actual_[nivel] = siguiente;
            explorar(nivel + 1, siguiente, nuevo_costo);
            visitado_[siguiente] = false;
        }
    }

    int n_;
    const std::vector<std::vector<int>>& dist_;
    std::vector<bool> visitado_;
    std::vector<int> ruta_actual_;
    ResultadoTSP resultado_;
};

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

void imprimir_resultado(const std::string& titulo,
                        const std::vector<std::vector<int>>& matriz,
                        const std::vector<std::string>& nombres = {}) {
    SolucionadorBacktracking solver(matriz);
    ResultadoTSP res = solver.resolver();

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
    std::cout << "Nodos explorados: " << res.nodos_explorados
              << " | Podas realizadas: " << res.podas_realizadas << "\n\n";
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
    imprimir_resultado("Red Logistica con Restriccion (1 <-> 4 bloqueada)", matriz_fija, nombres);

    const auto matriz_lcg = generar_matriz_lcg(10, 42ULL);
    imprimir_resultado("Instancia Determinista LCG (semilla = 42)", matriz_lcg);

    return 0;
}
