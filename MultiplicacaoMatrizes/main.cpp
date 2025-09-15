// TRABALHO PARA A P2 - PARALELIZAÇÃO DE ALGORITMOS
// GIOVANNI DE OLIVEIRA MADRIGNANI, RENAN WENDERROSCKY HOTTZ
// CENTRO FEDERAL DE EDUCAÇÃO TECNOLÓGICA CELSO SUCKOW DA FONSECA
// PROGRAMAÇÃO PARALELA E CONCORRENTE - PROF. BRUNO FREITAS
// NOVA FRIBURGO, 26 DE JANEIRO DE 2025

// ALGORITMO 01 - MULTIPLICAÇÃO MATRICIAL

#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <unistd.h>
#include <pthread.h>

const int NLINES = 1000;
const int NCOLS = 1000;

void initialize_matrix(std::vector<std::vector<int> > &matrix, int rows, int cols) {
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            matrix[i][j] = rand() % 100;
        }
    }
}

void save_matrix_to_file(const std::vector<std::vector<int> > &matrix, const std::string &filename) {
    std::ofstream file(filename.c_str(), std::ios::binary);
    for (size_t i = 0; i < matrix.size(); ++i) {
        file.write(reinterpret_cast<const char *>(&matrix[i][0]), matrix[i].size() * sizeof(int));
    }
}

void load_matrix_from_file(std::vector<std::vector<int> > &matrix, const std::string &filename) {
    std::ifstream file(filename.c_str(), std::ios::binary);
    for (size_t i = 0; i < matrix.size(); ++i) {
        file.read(reinterpret_cast<char *>(&matrix[i][0]), matrix[i].size() * sizeof(int));
    }
}

void multiply_matrices_serial(const std::vector<std::vector<int> > &A,
                               const std::vector<std::vector<int> > &B,
                               std::vector<std::vector<int> > &C) {
    for (int i = 0; i < NLINES; ++i) {
        for (int j = 0; j < NCOLS; ++j) {
            C[i][j] = 0;
            for (int k = 0; k < NCOLS; ++k) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

struct ThreadData {
    const std::vector<std::vector<int> > *A;
    const std::vector<std::vector<int> > *B;
    std::vector<std::vector<int> > *C;
    int start;
    int end;
};

void* worker(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    for (int i = data->start; i < data->end; ++i) {
        for (int j = 0; j < NCOLS; ++j) {
            (*data->C)[i][j] = 0;
            for (int k = 0; k < NCOLS; ++k) {
                (*data->C)[i][j] += (*data->A)[i][k] * (*data->B)[k][j];
            }
        }
    }
    return NULL;
}

void multiply_matrices_parallel(const std::vector<std::vector<int> > &A,
                                const std::vector<std::vector<int> > &B,
                                std::vector<std::vector<int> > &C,
                                int num_threads) {
    pthread_t threads[num_threads];
    ThreadData thread_data[num_threads];
    int chunk_size = NLINES / num_threads;

    for (int t = 0; t < num_threads; ++t) {
        thread_data[t].A = &A;
        thread_data[t].B = &B;
        thread_data[t].C = &C;
        thread_data[t].start = t * chunk_size;
        thread_data[t].end = (t == num_threads - 1) ? NLINES : (t + 1) * chunk_size;
        pthread_create(&threads[t], NULL, worker, &thread_data[t]);
    }

    for (int t = 0; t < num_threads; ++t) {
        pthread_join(threads[t], NULL);
    }
}

bool compare_matrices(const std::string &file1, const std::string &file2) {
    std::ifstream f1(file1.c_str(), std::ios::binary | std::ios::ate);
    std::ifstream f2(file2.c_str(), std::ios::binary | std::ios::ate);

    if (!f1.is_open() || !f2.is_open()) {
        std::cerr << "Erro ao abrir os arquivos para comparação." << std::endl;
        return false;
    }

    if (f1.tellg() != f2.tellg()) {
        std::cerr << "Os arquivos têm tamanhos diferentes." << std::endl;
        return false;
    }

    f1.seekg(0, std::ios::beg);
    f2.seekg(0, std::ios::beg);

    char byte1, byte2;
    while (f1.get(byte1) && f2.get(byte2)) {
        if (byte1 != byte2) {
            return false;
        }
    }

    return true;
}

int main() {
    std::cout << "ALGORITMO 01 - MULTIPLICACAO MATRICIAL\n";
    std::cout << "CASO NECESSARIO, ALTERAR O TAMANHO DAS MATRIZES NA CONSTANTE.\n";
    std::cout << "SE O TAMANHO DAS MATRIZES FOR ALTERADO, ANTES EXCLUA ARQUIVOS COM OS DADOS DAS MATRIZES.\n\n";
    std::vector<std::vector<int> > A(NLINES, std::vector<int>(NCOLS));
    std::vector<std::vector<int> > B(NLINES, std::vector<int>(NCOLS));
    std::vector<std::vector<int> > C(NLINES, std::vector<int>(NCOLS, 0));

    if (access("m1.dat", F_OK) != 0 || access("m2.dat", F_OK) != 0) {
        std::cout << "Gerando novas matrizes e salvando em m1.dat e m2.dat..." << std::endl;
        srand(static_cast<unsigned>(time(0)));
        initialize_matrix(A, NLINES, NCOLS);
        initialize_matrix(B, NLINES, NCOLS);
        save_matrix_to_file(A, "m1.dat");
        save_matrix_to_file(B, "m2.dat");
    } else {
        std::cout << "Carregando matrizes de m1.dat e m2.dat...\n" << std::endl;
        load_matrix_from_file(A, "m1.dat");
        load_matrix_from_file(B, "m2.dat");
    }

    int choice;
    std::cout << "Escolha o modo de execucao:\n1. Serial\n2. Paralelo (2 threads)\n3. Paralelo (4 threads)\n4. Comparar resultados\n\n";
    std::cin >> choice;

    if (choice == 1) {
        clock_t start_time = clock();
        multiply_matrices_serial(A, B, C);
        clock_t end_time = clock();
        save_matrix_to_file(C, "mr_serial.dat");
        double elapsed_time = double(end_time - start_time) / CLOCKS_PER_SEC;
        std::cout << "\nTEMPO DE EXECUCAO (MULTIPLICACAO MATRIZES SERIAL): " << elapsed_time << " SEGUNDOS." << std::endl;
    } else if (choice == 2 || choice == 3) {
        int num_threads = (choice == 2) ? 2 : 4;
        clock_t start_time = clock();
        multiply_matrices_parallel(A, B, C, num_threads);
        clock_t end_time = clock();
        save_matrix_to_file(C, "mr_paralelo.dat");
        double elapsed_time = double(end_time - start_time) / CLOCKS_PER_SEC;
        std::cout << "\nTEMPO DE EXECUCAO (MULTIPLICACAO MATRIZES PARALELO (" << num_threads << " THREADS): " << elapsed_time << " SEGUNDOS." << std::endl;
    } else if (choice == 4) {
        if (access("mr_serial.dat", F_OK) == 0 && access("mr_paralelo.dat", F_OK) == 0) {
            if (compare_matrices("mr_serial.dat", "mr_paralelo.dat")) {
                std::cout << "Os resultados sao IGUAIS." << std::endl;
            } else {
                std::cout << "Os resultados sao DIFERENTES." << std::endl;
            }
        } else {
            std::cout << "Arquivos de resultado inexistentes. Execute os algoritmos antes de comparar." << std::endl;
        }
    } else {
        std::cout << "Escolha invalida." << std::endl;
    }

    return 0;
}
