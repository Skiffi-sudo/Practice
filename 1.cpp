#include <array>
#include <cmath>
#include <complex>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#  include <windows.h>
#endif

// ----------------------------- Domain модели -----------------------------

struct CubicCoefficients {
    double a{};
    double b{};
    double c{};
    double d{};
};

struct SolveResult {
    std::array<std::complex<double>, 3> roots{};
};

// ----------------------------- События -----------------------------

struct CoefficientsEntered { CubicCoefficients coeffs; };
struct SolveSucceeded      { CubicCoefficients coeffs; SolveResult result; };
struct SolveFailed         { CubicCoefficients coeffs; std::string message; };
struct ExitRequested       {};

// ----------------------------- EventBus (Observer/Event-driven) -----------------------------

class EventBus {
public:
    template <typename EventT>
    using Handler = std::function<void(const EventT&)>;

    template <typename EventT>
    void subscribe(Handler<EventT> handler) {
        auto& vec = handlers_[std::type_index(typeid(EventT))];
        vec.push_back([h = std::move(handler)](const void* evPtr) {
            h(*static_cast<const EventT*>(evPtr));
        });
    }

    template <typename EventT>
    void publish(const EventT& event) const {
        auto it = handlers_.find(std::type_index(typeid(EventT)));
        if (it == handlers_.end()) return;
        for (const auto& f : it->second) f(&event);
    }

private:
    using ErasedHandler = std::function<void(const void*)>;
    std::unordered_map<std::type_index, std::vector<ErasedHandler>> handlers_;
};

// ----------------------------- Утилиты -----------------------------

static bool isFinite(double x) { return std::isfinite(x) != 0; }

static std::complex<double> cleanSmallParts(std::complex<double> z, double eps = 1e-12) {
    double re = z.real();
    double im = z.imag();
    if (std::abs(re) < eps) re = 0.0;
    if (std::abs(im) < eps) im = 0.0;
    return {re, im};
}

// Кубический корень: если z почти действительное -> берём реальный cbrt
static std::complex<double> cbrtSmart(const std::complex<double>& z) {
    constexpr double eps = 1e-14;
    if (std::abs(z.imag()) < eps) {
        return {std::cbrt(z.real()), 0.0};
    }
    double r = std::abs(z);
    double theta = std::arg(z);
    double rootR = std::pow(r, 1.0 / 3.0);
    return std::polar(rootR, theta / 3.0);
}

static std::complex<double> evalCubic(const CubicCoefficients& k, const std::complex<double>& x) {
    return ((k.a * x + k.b) * x + k.c) * x + k.d;
}

static std::string formatComplex(std::complex<double> z, int precision = 12) {
    z = cleanSmallParts(z);
    constexpr double eps = 1e-12;

    std::ostringstream out;
    out.setf(std::ios::fixed);
    out << std::setprecision(precision);

    const double re = z.real();
    const double im = z.imag();

    if (std::abs(im) < eps) {
        out << re;
        return out.str();
    }
    if (std::abs(re) < eps) {
        if (std::abs(im - 1.0) < eps) return "i";
        if (std::abs(im + 1.0) < eps) return "-i";
        out << im << "i";
        return out.str();
    }

    // Общий случай: a ± bi
    out << re;
    if (im >= 0) out << " + ";
    else         out << " - ";
    out << std::abs(im) << "i";
    return out.str();
}

// ----------------------------- Solver (Кардано) -----------------------------

class CardanoSolver {
public:
    explicit CardanoSolver(EventBus& bus) : bus_(bus) {
        bus_.subscribe<CoefficientsEntered>(
            [this](const CoefficientsEntered& ev) { onCoefficients(ev); }
        );
    }

private:
    void onCoefficients(const CoefficientsEntered& ev) {
        const auto& k = ev.coeffs;

        if (!isFinite(k.a) || !isFinite(k.b) || !isFinite(k.c) || !isFinite(k.d)) {
            bus_.publish(SolveFailed{k, "Коэффициенты должны быть конечными числами."});
            return;
        }
        if (std::abs(k.a) < 1e-18) {
            bus_.publish(SolveFailed{k, "Это не кубическое уравнение: a = 0."});
            return;
        }

        SolveResult res = solveByCardano(k);
        bus_.publish(SolveSucceeded{k, res});
    }

    static SolveResult solveByCardano(const CubicCoefficients& k) {
        const double a = k.a, b = k.b, c = k.c, d = k.d;

        const double a2 = a * a;
        const double a3 = a2 * a;

        const double shift = b / (3.0 * a);
        const double p = (3.0 * a * c - b * b) / (3.0 * a2);
        const double q = (2.0 * b * b * b - 9.0 * a * b * c + 27.0 * a2 * d) / (27.0 * a3);

        const std::complex<double> P(p, 0.0);
        const std::complex<double> Q(q, 0.0);

        const std::complex<double> delta =
            (Q / 2.0) * (Q / 2.0) + (P / 3.0) * (P / 3.0) * (P / 3.0);

        const std::complex<double> sqrtDelta = std::sqrt(delta);
        constexpr double eps = 1e-14;

        std::complex<double> C = cbrtSmart(-Q / 2.0 + sqrtDelta);
        if (std::abs(C) < eps) C = cbrtSmart(-Q / 2.0 - sqrtDelta);

        std::complex<double> D;
        if (std::abs(C) < eps) {
            C = {0.0, 0.0};
            D = cbrtSmart(-Q);
        } else {
            D = -P / (3.0 * C);
        }

        // ω = exp(2πi/3)
        const std::complex<double> omega(-0.5, std::sqrt(3.0) / 2.0);
        const std::complex<double> omega2 = omega * omega;

        const std::complex<double> t0 = C + D;
        const std::complex<double> t1 = C * omega + D * omega2;
        const std::complex<double> t2 = C * omega2 + D * omega;

        SolveResult r;
        r.roots[0] = cleanSmallParts(t0 - shift);
        r.roots[1] = cleanSmallParts(t1 - shift);
        r.roots[2] = cleanSmallParts(t2 - shift);
        return r;
    }

    EventBus& bus_;
};

// ----------------------------- Output -----------------------------

class ConsoleOutput {
public:
    explicit ConsoleOutput(EventBus& bus) : bus_(bus) {
        bus_.subscribe<SolveSucceeded>(
            [this](const SolveSucceeded& ev) { onSolved(ev); }
        );
        bus_.subscribe<SolveFailed>(
            [this](const SolveFailed& ev) { onFailed(ev); }
        );
        bus_.subscribe<ExitRequested>(
            [this](const ExitRequested&) { onExit(); }
        );
    }

private:
    void onSolved(const SolveSucceeded& ev) {
        const auto& k = ev.coeffs;
        const auto& roots = ev.result.roots;

        std::cout << "\nУравнение: (" << k.a << ")x^3 + (" << k.b << ")x^2 + ("
                  << k.c << ")x + (" << k.d << ") = 0\n";

        std::cout << "Корни (Кардано):\n";
        for (size_t i = 0; i < roots.size(); ++i) {
            std::cout << "x" << (i + 1) << " = " << formatComplex(roots[i]) << "\n";
        }

        std::cout << "\nПроверка (|f(x)|):\n";
        std::cout.setf(std::ios::fixed);
        std::cout << std::setprecision(12);
        for (size_t i = 0; i < roots.size(); ++i) {
            auto fx = evalCubic(k, roots[i]);
            std::cout << "|f(x" << (i + 1) << ")| = " << std::abs(fx) << "\n";
        }
        std::cout << "\n";
    }

    void onFailed(const SolveFailed& ev) {
        (void)ev;
        std::cout << "\nОшибка: " << ev.message << "\n\n";
    }

    void onExit() {
        std::cout << "Выход.\n";
    }

    EventBus& bus_;
};

// ----------------------------- Input (консольный цикл) -----------------------------

class ConsoleInput {
public:
    explicit ConsoleInput(EventBus& bus) : bus_(bus) {}

    void runLoop() {
        printHelp();

        std::string line;
        while (true) {
            std::cout << "> " << std::flush;
            if (!std::getline(std::cin, line)) {
                bus_.publish(ExitRequested{});
                return;
            }

            while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ' || line.back() == '\t'))
                line.pop_back();
            size_t start = 0;
            while (start < line.size() && (line[start] == ' ' || line[start] == '\t'))
                ++start;
            if (start > 0) line.erase(0, start);

            if (line.empty()) continue;

            if (line == "q" || line == "quit" || line == "exit") {
                bus_.publish(ExitRequested{});
                return;
            }
            if (line == "help" || line == "h" || line == "?") {
                printHelp();
                continue;
            }

            CubicCoefficients k{};
            std::istringstream iss(line);
            if (!(iss >> k.a >> k.b >> k.c >> k.d)) {
                bus_.publish(SolveFailed{CubicCoefficients{}, "Ожидаю 4 числа (a b c d) или команду: help / q"});
                continue;
            }

            bus_.publish(CoefficientsEntered{k});
        }
    }

private:
    void printHelp() const {
        std::cout
            << "Введите коэффициенты a b c d для уравнения ax^3 + bx^2 + cx + d = 0\n"
            << "Пример: 1 -6 11 -6\n"
            << "Команды: help, q (quit/exit)\n";
    }

    EventBus& bus_;
};

// ----------------------------- main -----------------------------

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    std::ios::sync_with_stdio(false);
    std::cin.tie(&std::cout);

    EventBus bus;
    ConsoleOutput output(bus);
    CardanoSolver solver(bus);
    ConsoleInput input(bus);

    input.runLoop();
    return 0;
}