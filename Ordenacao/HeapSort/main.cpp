// TRABALHO PARA A P2 - PARALELIZAÇÃO DE ALGORITMOS
// GIOVANNI DE OLIVEIRA MADRIGNANI, RENAN WENDERROSCKY HOTTZ
// CENTRO FEDERAL DE EDUCAÇÃO TECNOLÓGICA CELSO SUCKOW DA FONSECA
// PROGRAMAÇÃO PARALELA E CONCORRENTE - PROF. BRUNO FREITAS
// NOVA FRIBURGO, 26 DE JANEIRO DE 2025

// ALGORITMO 03 - ORDENAÇÃO POR HEAPSORT


#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <pthread.h>
#include <cstring>

#define SIZE 99000
#define THREADS 4

using namespace std;

vector<int> array(SIZE);
pthread_mutex_t lock;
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

void heapify(int* arr, int size, int root) {
    int largest = root;
    int left = 2 * root + 1;
    int right = 2 * root + 2;

    if (left < size && arr[left] > arr[largest]) {
        largest = left;
    }
    if (right < size && arr[right] > arr[largest]) {
        largest = right;
    }
    if (largest != root) {
        swap(arr[root], arr[largest]);
        heapify(arr, size, largest);
    }
}

void heapsortSerial(int* arr) {
    for (int i = SIZE / 2 - 1; i >= 0; i--) {
        heapify(arr, SIZE, i);
    }
    for (int i = SIZE - 1; i > 0; i--) {
        swap(arr[0], arr[i]);
        heapify(arr, i, 0);
    }
}

struct ThreadData {
    int start;
    int end;
};

void* parallelHeapify(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    int start = data->start;
    int end = data->end;
    for (int i = start; i >= end; i--) {
        heapify(&array[0], SIZE, i);
    }
    pthread_exit(NULL);
}

void heapsortParallel() {
    pthread_t threads[THREADS];
    ThreadData thread_data[THREADS];
    int step = SIZE / THREADS;

    for (int i = 0; i < THREADS; i++) {
        thread_data[i].start = (SIZE / 2 - 1) - i * step;
        thread_data[i].end = max(0, thread_data[i].start - step + 1);
        pthread_create(&threads[i], NULL, parallelHeapify, (void*)&thread_data[i]);
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    for (int i = SIZE - 1; i > 0; i--) {
        swap(array[0], array[i]);
        heapify(&array[0], i, 0);
    }
}

bool compareFiles(const string& file1, const string& file2) {
    vector<int> arr1(SIZE), arr2(SIZE);
    ifstream f1(file1.c_str(), ios::binary);
    ifstream f2(file2.c_str(), ios::binary);

    if (!f1.is_open() || !f2.is_open()) {
        cerr << "Erro ao abrir os arquivos para comparacao." << endl;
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
    cout << "ALGORITMO 03 - HEAPSORT\n";
    cout << "CASO NECESSARIO, ALTERAR O TAMANHO DO VETOR NA CONSTANTE.\n";
    cout << "CASO NECESSARIO, ALTERAR O NUMERO DE THREADS NA CONSTANTE.\n";
    cout << "SE O TAMANHO DO VETOR FOR ALTERADO, ANTES EXCLUA ARQUIVOS COM OS DADOS DO VETOR.\n\n";

    pthread_mutex_init(&lock, NULL);
    pthread_barrier_init(&barrier, NULL, THREADS);

    if (!loadArrayFromFile("array.dat")) {
        cout << "Arquivo array.dat nao encontrado. Vetor aleatorio sera criado para processamento." << endl;
        generateRandomArray();
        saveArrayToFile(array, "array.dat");
    } else {
        cout << "Arquivo array.dat encontrado. Vetor sera usado para processamento." << endl;
    }

    int choice;
    cout << "\nEscolha o modo de execucao:\n";
    cout << "1 - Ordenacao serial\n";
    cout << "2 - Ordenacao paralela\n";
    cout << "3 - Comparar vetor resultado serial com vetor resultado paralelo\n";
    cin >> choice;

    clock_t start_time, end_time;
    double duration;

    if (choice == 1) {
        cout << "\nRODANDO EM MODO SERIAL...";
        int serial_array[SIZE];
        copy(array.begin(), array.end(), serial_array);
        start_time = clock();
        heapsortSerial(serial_array);
        end_time = clock();
        duration = double(end_time - start_time) / CLOCKS_PER_SEC;
        cout << "\nTEMPO DE EXECUCAO SERIAL: " << duration << " SEGUNDOS.";
        for (int i = 0; i < SIZE; ++i) {
            array[i] = serial_array[i];
        }
        saveArrayToFile(array, "result_serial.dat");
    } else if (choice == 2) {
        cout << "\nRODANDO EM MODO PARALELO...";
        start_time = clock();
        heapsortParallel();
        end_time = clock();
        duration = double(end_time - start_time) / CLOCKS_PER_SEC;
        cout << "\nTEMPO DE EXECUCAO PARALELO: " << duration << " SEGUNDOS.";
        saveArrayToFile(array, "result_parallel.dat");
    } else if (choice == 3) {
        if (compareFiles("result_serial.dat", "result_parallel.dat")) {
            cout << "Os resultados sao IGUAIS.\n";
        } else {
            cout << "Os resultados sao DIFERENTES.\n";
        }
    } else {
        cout << "Opcao invalida.\n";
    }

    pthread_mutex_destroy(&lock);
    pthread_barrier_destroy(&barrier);
    cout << "\n\n";
    return 0;
}
