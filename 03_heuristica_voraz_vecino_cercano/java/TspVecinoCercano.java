/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 3: Heurística Voraz del Vecino Más Cercano (Nearest Neighbor)
 *              para el Problema del Viajante (TSP) con rutas restringidas.
 *
 * Complejidad temporal teórica:  O(n^2)
 * Complejidad espacial teórica:  O(n) auxiliar
 *
 * Compilación y ejecución (JDK 17+):
 *   javac TspVecinoCercano.java
 *   java TspVecinoCercano
 */
public class TspVecinoCercano {

    public static final int INF = 1_000_000_000;

    public static final class Resultado {
        public boolean encontrado = false;
        public long costo = 0L;
        public int[] ruta;
    }

    public static Resultado resolver(int[][] dist, int origen) {
        Resultado res = new Resultado();
        int n = dist.length;
        if (n <= 0 || origen < 0 || origen >= n) {
            return res;
        }

        boolean[] visitado = new boolean[n];
        int[] ruta = new int[n];
        int actual = origen;
        visitado[actual] = true;
        ruta[0] = actual;
        long costoTotal = 0L;

        for (int paso = 1; paso < n; paso++) {
            int mejorVecino = -1;
            int mejorDist = INF;

            for (int candidato = 0; candidato < n; candidato++) {
                if (visitado[candidato]) {
                    continue;
                }
                int w = dist[actual][candidato];
                if (w < mejorDist) {
                    mejorDist = w;
                    mejorVecino = candidato;
                }
            }
            if (mejorVecino == -1) {
                return res;
            }
            visitado[mejorVecino] = true;
            ruta[paso] = mejorVecino;
            costoTotal += mejorDist;
            actual = mejorVecino;
        }

        int retorno = dist[actual][origen];
        if (retorno >= INF) {
            return res;
        }

        res.encontrado = true;
        res.costo = costoTotal + retorno;
        res.ruta = ruta;
        return res;
    }

    public static int[][] generarMatrizLcg(int n, long semilla) {
        int[][] matriz = new int[n][n];
        long estado = semilla & 0x7FFFFFFFL;
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                estado = (estado * 1103515245L + 12345L) & 0x7FFFFFFFL;
                int w = 10 + (int) (estado % 90L);
                matriz[i][j] = w;
                matriz[j][i] = w;
            }
        }
        return matriz;
    }

    private static void mostrar(String titulo, int[][] dist, String[] nombres, int origen) {
        Resultado res = resolver(dist, origen);
        int n = dist.length;
        System.out.printf("=== %s (n = %d, origen = %d) ===%n", titulo, n, origen);
        if (!res.encontrado) {
            System.out.println("La heuristica no encontro una ruta factible.\n");
            return;
        }

        System.out.println("Costo heuristico: " + res.costo);
        if (n <= 20) {
            StringBuilder sb = new StringBuilder("Ruta voraz: ");
            boolean conNombres = (nombres != null && nombres.length == n);
            for (int nodo : res.ruta) {
                sb.append(nodo);
                if (conNombres) {
                    sb.append(" (").append(nombres[nodo]).append(")");
                }
                sb.append(" -> ");
            }
            sb.append(origen);
            if (conNombres) {
                sb.append(" (").append(nombres[origen]).append(")");
            }
            System.out.println(sb + "\n");
        } else {
            System.out.printf("Ruta voraz: %d -> %d -> %d -> ... -> %d -> %d (ruta de %d nodos)%n%n",
                    res.ruta[0], res.ruta[1], res.ruta[2], res.ruta[n - 1], origen, n);
        }
    }

    public static void main(String[] args) {
        String[] nombres = {
            "Almacen Central",
            "Poligono Norte",
            "Puerto Logistico",
            "Centro Urbano",
            "Parque Tecnologico",
            "Estacion Sur"
        };
        int[][] matrizFija = {
            {  0,  18,  32,  25,  40,  29 },
            { 18,   0,  21,  34, INF,  37 },
            { 32,  21,   0,  16,  28,  23 },
            { 25,  34,  16,   0,  19,  31 },
            { 40, INF,  28,  19,   0,  15 },
            { 29,  37,  23,  31,  15,   0 }
        };
        mostrar("Red Logistica con Restriccion (1 <-> 4 bloqueada)", matrizFija, nombres, 0);
        mostrar("Instancia Determinista LCG (semilla = 42, n = 10)", generarMatrizLcg(10, 42L), null, 0);
        mostrar("Instancia Escalable LCG (semilla = 42, n = 200)", generarMatrizLcg(200, 42L), null, 0);
    }
}
