// TRABALHO PARA A P2 - PARALELIZAÇÃO DE ALGORITMOS
// GIOVANNI DE OLIVEIRA MADRIGNANI, RENAN WENDERROSCKY HOTTZ
// CENTRO FEDERAL DE EDUCAÇÃO TECNOLÓGICA CELSO SUCKOW DA FONSECA
// PROGRAMAÇÃO PARALELA E CONCORRENTE - PROF. BRUNO FREITAS
// NOVA FRIBURGO, 26 DE JANEIRO DE 2025

// ALGORITMO 04 - CALCULO DA INTEGRAL (PARALELO)


#include <iostream>
#include <iomanip>
#include <cmath>
#include <pthread.h>
#include <ctime>

#define THREADS 4


double global_sum = 0.0;
pthread_mutex_t mutex;


double functionH(double x) {
    return ( 0.5 * sin(2 * M_PI * x) );
}


double functionG(double x) {
    return ( (1.0 / 3.0) * pow(x, 2) + 4 * x + 2 );
}


double functionF(double x) {
    int trunc_x = static_cast<int>(x);
    double sum = 0.0;

    for (int y = 1; y <= trunc_x; y++) {
        sum += pow(x, y) / tgamma(y + 1);
    }

    return sum;
}


double integrand(double x) {
    return ( functionF(x) * functionG(functionH(x)) );
}


struct ThreadArgs {
    double a;
    double b;
    int n;
    int thread_id;
};


void* trapezoidalThread(void* args) {
    ThreadArgs* threadArgs = static_cast<ThreadArgs*>(args);
    double a = threadArgs->a;
    double b = threadArgs->b;
    int n = threadArgs->n;
    int thread_id = threadArgs->thread_id;

    double delta_x = (b - a) / n;
    int subintervals_per_thread = n / THREADS;
    int start = thread_id * subintervals_per_thread;
    int end = (thread_id == THREADS - 1) ? n : (thread_id + 1) * subintervals_per_thread;

    double local_sum = 0.0;
    for (int i = start; i < end; i++) {
        double x = a + i * delta_x;
        double weight = (i == 0 || i == n) ? 1 : 2;
        local_sum += weight * integrand(x);
    }

    pthread_mutex_lock(&mutex);
    global_sum += local_sum;
    pthread_mutex_unlock(&mutex);

    pthread_exit(NULL);
}


double trapezoidalIntegralParallel(double inferior, double superior, int subintervals) {
    pthread_t threads[THREADS];
    ThreadArgs threadArgs[THREADS];
    pthread_mutex_init(&mutex, NULL);

    for (int i = 0; i < THREADS; i++) {
        threadArgs[i] = {inferior, superior, subintervals, i};
        pthread_create(&threads[i], NULL, trapezoidalThread, &threadArgs[i]);
    }

    for (int i = 0; i < THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    double delta_x = ( (superior - inferior) / subintervals );
    double result = ( (global_sum * delta_x) / 2.0 );

    pthread_mutex_destroy(&mutex);
    return result;
}


int main() {
    std::cout << "ALGORITMO 04 - CALCULO DA INTEGRAL (PARALELO)\n";
    std::cout << "CASO NECESSARIO, ALTERAR NUMERO DE THREADS NA CONSTANTE\n";
    double inferior = 01.0;
    double superior = 20.0;
    int subintervals;
    double result, elapsed_time;

    std::cout << "Digite o nivel de sub-intervalos para precisao do calculo (1 a 5): ";
    std::cin >> subintervals;
    if (subintervals == 1) { subintervals = 100;
    } else if (subintervals == 2) { subintervals = 1000;
    } else if (subintervals == 3) { subintervals = 10000;
    } else if (subintervals == 4) { subintervals = 1000000;
    } else if (subintervals == 5) { subintervals = 10000000;
    } else {
        std::cout << "Entrada invalida. Por favor, digite um número de 1 a 5." << std::endl;
        return 1;
    }

    clock_t start_time = clock();
    result = trapezoidalIntegralParallel(inferior, superior, subintervals);
    clock_t end_time = clock();
    elapsed_time = double(end_time - start_time) / CLOCKS_PER_SEC;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\nTEMPO DE EXECUCAO: " << elapsed_time << " SEGUNDOS" << std::endl;
    std::cout << "RESULTADO APROXIMADO DA INTEGRAL: " << result << std::endl;

    std::cout << "\n";
    return 0;
}
