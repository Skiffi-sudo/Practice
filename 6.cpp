#include <iostream>
#include <chrono>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// ----------------------------- Константы -----------------------------

const int N = 100000;        // размер массива
const int PAR_DEPTH = 3;     // глубина распараллеливания для mergeSortThread
const int PAR_THRESHOLD = 2000; // порог размера фрагмента для запуска потока

// ----------------------------- Измерение времени -----------------------------

class timeChart {
public:
    void operator()(void (*f)(int*), int* mas, const char* msg) {
        auto start  = chrono::steady_clock::now();
        f(mas);
        auto finish = chrono::steady_clock::now();
        auto dur = chrono::duration_cast<chrono::microseconds>(finish - start).count();
        cout << msg << dur << " мкс\n";
    }
};

// ----------------------------- Инициализация массива -----------------------------

void init(int* mas) {
    for (int i = 0; i < N; ++i)
        mas[i] = N - i; 
}

// ----------------------------- Сортировка слиянием (один поток) -----------------------------

void mergeArrays(int* a, int l, int m, int r, int* tmp) {
    int i = l;
    int j = m;
    int k = l;
    while (i < m && j < r) {
        if (a[i] < a[j]) tmp[k++] = a[i++];
        else             tmp[k++] = a[j++];
    }
    while (i < m) tmp[k++] = a[i++];
    while (j < r) tmp[k++] = a[j++];
    for (int t = l; t < r; ++t) a[t] = tmp[t];
}

void mergeSort(int* a, int l, int r, int* tmp) {
    if (r - l <= 1) return;
    int m = (l + r) / 2;
    mergeSort(a, l, m, tmp);
    mergeSort(a, m, r, tmp);
    mergeArrays(a, l, m, r, tmp);
}

void mergeSortSingle(int* a) {
    int* tmp = new int[N];
    mergeSort(a, 0, N, tmp);
    delete[] tmp;
}

// ----------------------------- Сортировка слиянием (несколько потоков) -----------------------------

void mergeSortThread(int* a, int l, int r, int* tmp, int depth) {
    if (r - l <= 1) return;
    int m = (l + r) / 2;

    if (depth > 0 && (r - l) > PAR_THRESHOLD) {
        thread t1(mergeSortThread, a, l, m, tmp, depth - 1);
        mergeSortThread(a, m, r, tmp, depth - 1);
        t1.join();
    } else {
        mergeSort(a, l, m, tmp);
        mergeSort(a, m, r, tmp);
    }
    mergeArrays(a, l, m, r, tmp);
}

void mergeSortMulti(int* a) {
    int* tmp = new int[N];
    mergeSortThread(a, 0, N, tmp, PAR_DEPTH);
    delete[] tmp;
}

// ----------------------------- main -----------------------------

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    ios::sync_with_stdio(false);
    cin.tie(&cout);

    cout << "Сравнение однопоточной и многопоточной сортировки слиянием\n\n";

    timeChart timer;

    // 1. Инициализация в одном потоке
    int* mas = new int[N];
    timer(init, mas, "Инициализация (один поток): ");

    // 2. Инициализация через отдельный поток
    delete[] mas;
    mas = new int[N];
    auto startInit = chrono::steady_clock::now();
    thread t(init, mas);
    t.join();
    auto finishInit = chrono::steady_clock::now();
    cout << "Инициализация (std::thread): "
         << chrono::duration_cast<chrono::microseconds>(finishInit - startInit).count()
         << " мкс\n";

    // 3. Однопоточная сортировка слиянием
    auto startSort1 = chrono::steady_clock::now();
    mergeSortSingle(mas);
    auto finishSort1 = chrono::steady_clock::now();
    cout << "Сортировка слиянием (один поток): "
         << chrono::duration_cast<chrono::microseconds>(finishSort1 - startSort1).count()
         << " мкс\n";

    // 4. Многопоточная сортировка слиянием
    delete[] mas;
    mas = new int[N];
    init(mas);

    auto startSort2 = chrono::steady_clock::now();
    mergeSortMulti(mas);
    auto finishSort2 = chrono::steady_clock::now();
    cout << "Сортировка слиянием (несколько потоков): "
         << chrono::duration_cast<chrono::microseconds>(finishSort2 - startSort2).count()
         << " мкс\n";

    delete[] mas;
    return 0;
}