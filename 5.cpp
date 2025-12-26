#include <iostream>
#include <cmath>
#include <cstddef>

#ifdef _WIN32
#include <windows.h>
#endif

// ----------------------------- Класс точки -----------------------------

class Point {
public:
    double x;
    double y;

    Point(double xx = 0.0, double yy = 0.0) : x(xx), y(yy) {}
};

// ----------------------------- Шаблон класса Figure -----------------------------

template <typename T>
class Figure {
    T* param;              // массив вершин
    std::size_t length;    // количество вершин
    const char* name;      // название фигуры

    double lineLength(std::size_t i) const; // длина стороны
public:
    Figure(const char* n = "Фигура");
    ~Figure();

    void createFigure(T* pnt, std::size_t count);
    double calcPerimeter() const;
    double calcSquare() const;
    void printInfo() const;
};

// --------------------- Реализация методов шаблона Figure ---------------------

template <typename T>
Figure<T>::Figure(const char* n) : param(nullptr), length(0), name(n) {}

template <typename T>
Figure<T>::~Figure() {
    delete[] param;
}

template <typename T>
void Figure<T>::createFigure(T* pnt, std::size_t count) {
    delete[] param;
    length = count;
    if (length == 0) {
        param = nullptr;
        return;
    }
    param = new T[length];
    for (std::size_t i = 0; i < length; ++i)
        param[i] = pnt[i];
}

template <typename T>
double Figure<T>::lineLength(std::size_t i) const {
    if (!param || length < 2) return 0.0;
    std::size_t j = (i + 1) % length;
    const T& a = param[i];
    const T& b = param[j];
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return std::sqrt(dx*dx + dy*dy);
}

template <typename T>
double Figure<T>::calcPerimeter() const {
    if (!param || length < 2) return 0.0;
    double p = 0.0;
    for (std::size_t i = 0; i < length; ++i)
        p += lineLength(i);
    return p;
}

template <typename T>
double Figure<T>::calcSquare() const {
    if (!param || length < 3) return 0.0;
    double sum1 = 0.0, sum2 = 0.0;
    for (std::size_t i = 0; i < length; ++i) {
        const T& p1 = param[i];
        const T& p2 = param[(i + 1) % length];
        sum1 += p1.x * p2.y;
        sum2 += p1.y * p2.x;
    }
    return std::fabs(sum1 - sum2) / 2.0;
}

template <typename T>
void Figure<T>::printInfo() const {
    std::cout << "Фигура: "   << name            << "\n";
    std::cout << "Периметр: " << calcPerimeter() << "\n";
    std::cout << "Площадь: "  << calcSquare()    << "\n";
    std::cout << "------------------------\n";
}

// ----------------------------- main -----------------------------

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(&std::cout);

    std::cout << "Программа вычисляет периметр и площадь многоугольника\n";
    std::cout << "по координатам его вершин.\n\n";

    std::cout << "Выберите тип фигуры:\n";
    std::cout << "1 - Треугольник (3 вершины)\n";
    std::cout << "2 - Четырёхугольник (4 вершины)\n";
    std::cout << "3 - Произвольный n-угольник (n >= 3)\n";
    std::cout << "Ваш выбор: ";

    int choice;
    std::cin >> choice;

    std::size_t n = 0;
    const char* figName = "Многоугольник";

    if (choice == 1) {
        n = 3;
        figName = "Треугольник";
    } else if (choice == 2) {
        n = 4;
        figName = "Четырёхугольник";
    } else {
        std::cout << "Введите количество вершин (n >= 3): ";
        std::cin >> n;
        if (n < 3) {
            std::cout << "Недопустимое количество вершин.\n";
            return 0;
        }
        figName = "Многоугольник";
    }

    Point* pts = new Point[n];

    std::cout << "\nВводите вершины по порядку обхода контура.\n";
    for (std::size_t i = 0; i < n; ++i) {
        std::cout << "Вершина " << (i + 1) << " (x y): ";
        std::cin >> pts[i].x >> pts[i].y;
    }

    Figure<Point> fig(figName);
    fig.createFigure(pts, n);
    delete[] pts;

    std::cout << "\nРезультат:\n";
    fig.printInfo();

    return 0;
}