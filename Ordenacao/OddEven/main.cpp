// TRABALHO PARA A P2 - PARALELIZAÇÃO DE ALGORITMOS
// GIOVANNI DE OLIVEIRA MADRIGNANI, RENAN WENDERROSCKY HOTTZ
// CENTRO FEDERAL DE EDUCAÇÃO TECNOLÓGICA CELSO SUCKOW DA FONSECA
// PROGRAMAÇÃO PARALELA E CONCORRENTE - PROF. BRUNO FREITAS
// NOVA FRIBURGO, 26 DE JANEIRO DE 2025

// ALGORITMO 02 - ODD-EVEN SORT

#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <pthread.h>
#include <cstring>

#define SIZE 50000

using namespace std;

vector<int> array(SIZE);
pthread_barrier_t barrier;
bool global_sorted = false;
pthread_mutex_t global_sorted_mutex = PTHREAD_MUTEX_INITIALIZER;

void generateRandomArray() {
    for (int i = 0; i < SIZE; ++i) {
        array[i] = rand() % 100;
    }
}

bool loadArrayFromFile(const string& fileName) {
    ifstream file(fileName.c_str(), ios::in | ios::binary);
    if (file.is_open()) {
        for (int i = 0; i < SIZE; ++i) {
            file.read(reinterpret_cast<char*>(&array[i]), sizeof(int));
        }
        file.close();
        return true;
    }
    return false;
}

void saveArrayToFile(const vector<int>& v, const string& fileName) {
    ofstream file(fileName.c_str(), ios::out | ios::binary);
    if (file.is_open()) {
        for (int i = 0; i < SIZE; ++i) {
            file.write(reinterpret_cast<const char*>(&v[i]), sizeof(int));
        }
        file.close();
    }
}

void oddEvenSortSerial(vector<int>& arr) {
    bool sorted = false;
    while (!sorted) {
        sorted = true;

        for (int i = 1; i < SIZE - 1; i += 2) {
            if (arr[i] > arr[i + 1]) {
                swap(arr[i], arr[i + 1]);
                sorted = false;
            }
        }

        for (int i = 0; i < SIZE - 1; i += 2) {
            if (arr[i] > arr[i + 1]) {
                swap(arr[i], arr[i + 1]);
                sorted = false;
            }
        }
    }
}

struct ThreadData {
    int start;
    int step;
};

void* oddEvenSortParallel(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    bool local_sorted;

    while (true) {
        local_sorted = true;

        for (int phase = 0; phase < 2; ++phase) {
            pthread_mutex_lock(&global_sorted_mutex);
            for (int i = data->start + phase; i < SIZE - 1; i += data->step) {
                if (array[i] > array[i + 1]) {
                    swap(array[i], array[i + 1]);
                    local_sorted = false;
                }
            }
            pthread_mutex_unlock(&global_sorted_mutex);
            pthread_barrier_wait(&barrier);
        }

        pthread_barrier_wait(&barrier);
        if (!local_sorted) {
            pthread_mutex_lock(&global_sorted_mutex);
            global_sorted = false;
            pthread_mutex_unlock(&global_sorted_mutex);
        }
        pthread_barrier_wait(&barrier);
        if (global_sorted) break;
        pthread_barrier_wait(&barrier);
        if (data->start == 0) {
            pthread_mutex_lock(&global_sorted_mutex);
            global_sorted = true;
            pthread_mutex_unlock(&global_sorted_mutex);
        }
        pthread_barrier_wait(&barrier);
    }

    return NULL;
}

bool compareFiles(const string& file1, const string& file2) {
    vector<int> arr1(SIZE), arr2(SIZE);
    std::ifstream f1(file1.c_str(), std::ios::binary);
    std::ifstream f2(file2.c_str(), std::ios::binary);

    if (!f1.is_open() || !f2.is_open()) {
        std::cerr << "Erro ao abrir os arquivos para comparacao." << std::endl;
        return false;
    }

    f1.read(reinterpret_cast<char*>(arr1.data()), SIZE * sizeof(int));
    f2.read(reinterpret_cast<char*>(arr2.data()), SIZE * sizeof(int));
    f1.close();
    f2.close();

    for (int i = 0; i < SIZE; ++i) {
        if (arr1[i] != arr2[i]) {
            return false;
        }
    }

    return true;
}

int main() {
    srand(time(0));
    std::cout << "ALGORITMO 02 - ODD-EVEN SORT\n";
    std::cout << "CASO NECESSARIO, ALTERAR O TAMANHO DO VETOR NA CONSTANTE.\n";
    std::cout << "SE O TAMANHO DO VETOR FOR ALTERADO, ANTES EXCLUA ARQUIVOS COM OS DADOS DO VETOR.\n\n";
    cout << "Escolha o modo de execucao: " << endl;
    cout << "1 - Ordenacao serial" << endl;
    cout << "2 - Ordenacao paralela com 2 threads" << endl;
    cout << "3 - Ordenacao paralela com 4 threads" << endl;
    cout << "4 - Comparar vetor resultado serial com vetor resultado paralelo" << endl;
    int choice;
    cin >> choice;
    clock_t start_time, end_time;
    double duration;

    if (choice != 4) {
        if (!loadArrayFromFile("array.dat")) {
            cout << "\nArquivo array.dat nao encontrado. Vetor aleatorio sera criado para processamento." << endl;
            generateRandomArray();
            saveArrayToFile(array, "array.dat");
        } else {
            cout << "\nArquivo array.dat encontrado. Esse vetor sera usado para processamento." << endl;
        }
    }

    if (choice == 1) {
        cout << "\nRODANDO EM MODO SERIAL..." << endl;
        start_time = clock();
        oddEvenSortSerial(array);
        end_time = clock();
        duration = double(end_time - start_time) / CLOCKS_PER_SEC;
        cout << "TEMPO DE EXECUCAO SERIAL: " << duration << " SEGUNDOS" << endl;;
        saveArrayToFile(array, "result_serial.dat");
    } else if (choice == 2 || choice == 3) {
        int num_threads = (choice == 2) ? 2 : 4;
        cout << "\nRODANDO EM MODO PARALELO COM " << num_threads << " THREADS..." << endl;
        pthread_barrier_init(&barrier, NULL, num_threads);
        pthread_t threads[num_threads];
        ThreadData thread_data[num_threads];
        for (int i = 0; i < num_threads; ++i) {
            thread_data[i].start = i % 2;
            thread_data[i].step = 2;
            pthread_create(&threads[i], NULL, oddEvenSortParallel, &thread_data[i]);
        }
        start_time = clock();
        for (int i = 0; i < num_threads; ++i) {
            pthread_join(threads[i], NULL);
        }
        end_time = clock();
        pthread_barrier_destroy(&barrier);
        duration = double(end_time - start_time) / CLOCKS_PER_SEC;
        cout << "TEMPO DE EXECUCAO PARALELA: " << duration << " SEGUNDOS." << endl;
        saveArrayToFile(array, "result_parallel.dat");
    } else if (choice == 4) {
        if (compareFiles("result_serial.dat", "result_parallel.dat")) {
            cout << "\nOs resultados sao IGUAIS." << endl;
        } else {
            cout << "\nOs resultados sao DIFERENTES." << endl;
        }
        return 0;
    } else {
        cout << "Opcao invalida." << endl;
        return 1;
    }

    cout << "\n" << endl;
    return 0;
}
