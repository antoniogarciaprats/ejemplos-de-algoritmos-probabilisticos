import java.util.Arrays;

/**
 * Módulo 9 - Proyecto Final Integrador y Benchmarking Multilenguaje
 * Ejercicio 1: Problema del Viajante (TSP) mediante Fuerza Bruta / Backtracking
 *              con poda por cota superior y soporte de rutas restringidas.
 *
 * Complejidad temporal teórica:  O((n - 1)!) en el peor caso.
 * Complejidad espacial teórica:  O(n) auxiliar en pila y arreglos.
 *
 * Compilación y ejecución (JDK 17+):
 *   javac TspBacktracking.java
 *   java TspBacktracking
 */
public class TspBacktracking {

    public static final int INF = 1_000_000_000;

    public static final class Resultado {
        public boolean encontrado = false;
        public long mejorCosto = Long.MAX_VALUE;
        public int[] mejorRuta;
        public long nodosExplorados = 0;
        public long podasRealizadas = 0;
    }

    private final int n;
    private final int[][] dist;
    private final boolean[] visitado;
    private final int[] rutaActual;
    private final Resultado resultado;

    public TspBacktracking(int[][] matriz) {
        this.n = matriz.length;
        this.dist = matriz;
        this.visitado = new boolean[n];
        this.rutaActual = new int[n];
        this.resultado = new Resultado();
    }

    public Resultado resolver() {
        if (n == 0) {
            return resultado;
        }
        visitado[0] = true;
        rutaActual[0] = 0;
        explorar(1, 0, 0L);
        return resultado;
    }

    private void explorar(int nivel, int ciudadActual, long costoActual) {
        resultado.nodosExplorados++;

        if (nivel == n) {
            int retorno = dist[ciudadActual][0];
            if (retorno < INF) {
                long total = costoActual + retorno;
                if (total < resultado.mejorCosto) {
                    resultado.mejorCosto = total;
                    resultado.mejorRuta = Arrays.copyOf(rutaActual, n);
                    resultado.encontrado = true;
                }
            }
            return;
        }

        for (int siguiente = 1; siguiente < n; siguiente++) {
            if (visitado[siguiente]) {
                continue;
            }
            int arista = dist[ciudadActual][siguiente];
            if (arista >= INF) {
                continue; // Arista restringida
            }
            long nuevoCosto = costoActual + arista;
            if (resultado.encontrado && nuevoCosto >= resultado.mejorCosto) {
                resultado.podasRealizadas++;
                continue; // Poda por cota superior
            }

            visitado[siguiente] = true;
            rutaActual[nivel] = siguiente;
            explorar(nivel + 1, siguiente, nuevoCosto);
            visitado[siguiente] = false;
        }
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

    private static void imprimirResultado(String titulo, int[][] matriz, String[] nombres) {
        TspBacktracking solver = new TspBacktracking(matriz);
        Resultado res = solver.resolver();

        System.out.printf("=== %s (n = %d) ===%n", titulo, matriz.length);
        if (!res.encontrado) {
            System.out.println("No existe un ciclo hamiltoniano factible.\n");
            return;
        }

        System.out.println("Costo minimo optimo: " + res.mejorCosto);
        StringBuilder sb = new StringBuilder("Ruta optima: ");
        boolean conNombres = (nombres != null && nombres.length == matriz.length);
        for (int nodo : res.mejorRuta) {
            sb.append(nodo);
            if (conNombres) {
                sb.append(" (").append(nombres[nodo]).append(")");
            }
            sb.append(" -> ");
        }
        sb.append("0");
        if (conNombres) {
            sb.append(" (").append(nombres[0]).append(")");
        }
        System.out.println(sb);
        System.out.printf("Nodos explorados: %d | Podas realizadas: %d%n%n",
                res.nodosExplorados, res.podasRealizadas);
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
        imprimirResultado("Red Logistica con Restriccion (1 <-> 4 bloqueada)", matrizFija, nombres);

        int[][] matrizLcg = generarMatrizLcg(10, 42L);
        imprimirResultado("Instancia Determinista LCG (semilla = 42)", matrizLcg, null);
    }
}
