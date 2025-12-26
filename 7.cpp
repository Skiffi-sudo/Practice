#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#endif

// ----------------------------- Базовый класс существа -----------------------------

class Island; // объявление вперёд

class Creature {
protected:
    int x;
    int y;
    bool alive;
public:
    Creature(int xx, int yy) : x(xx), y(yy), alive(true) {}
    virtual ~Creature() {}

    int  getX() const { return x; }
    int  getY() const { return y; }
    void setPos(int nx, int ny) { x = nx; y = ny; }

    bool isAlive() const { return alive; }
    void kill() { alive = false; }

    virtual void makeMove(Island& isl) = 0;
    virtual char symbol() const = 0;
    virtual bool isRabbit() const = 0;
    virtual bool isWolf() const = 0;
};

// ----------------------------- Класс острова -----------------------------

class Island {
    int width;
    int height;
    std::vector<std::vector<Creature*>> cells;
    std::vector<Creature*> animals;

public:
    Island(int w, int h) : width(w), height(h),
        cells(h, std::vector<Creature*>(w, nullptr)) {}

    ~Island() {
        for (Creature* c : animals) delete c;
    }

    bool inBounds(int x, int y) const {
        return x >= 0 && x < width && y >= 0 && y < height;
    }

    Creature* getCell(int x, int y) const {
        if (!inBounds(x, y)) return nullptr;
        return cells[y][x];
    }

    void setCell(int x, int y, Creature* c) {
        if (inBounds(x, y)) cells[y][x] = c;
    }

    void moveCreatureSimple(Creature* c, int nx, int ny) {
        int ox = c->getX();
        int oy = c->getY();
        if (!inBounds(nx, ny)) return;
        if (cells[oy][ox] == c) cells[oy][ox] = nullptr;
        cells[ny][nx] = c;
        c->setPos(nx, ny);
    }

    void addCreature(Creature* c) {
        animals.push_back(c);
        cells[c->getY()][c->getX()] = c;
    }

    // случайный шаг на 1 клетку (4 направления)
    std::pair<int,int> randomStep(int x, int y) const {
        static const int dx[4] = {1, -1, 0, 0};
        static const int dy[4] = {0, 0, 1, -1};
        for (int attempt = 0; attempt < 10; ++attempt) {
            int dir = std::rand() % 4;
            int nx = x + dx[dir];
            int ny = y + dy[dir];
            if (inBounds(nx, ny)) return std::make_pair(nx, ny);
        }
        return std::make_pair(x, y);
    }

    void spawnRabbitNear(int x, int y);
    void spawnWolfNear(int x, int y);

    void removeDead() {
        for (std::size_t i = 0; i < animals.size(); ) {
            Creature* c = animals[i];
            if (!c->isAlive()) {
                int cx = c->getX();
                int cy = c->getY();
                if (inBounds(cx, cy) && cells[cy][cx] == c)
                    cells[cy][cx] = nullptr;
                delete c;
                animals[i] = animals.back();
                animals.pop_back();
            } else {
                ++i;
            }
        }
    }

    void step() {
        std::vector<Creature*> snapshot = animals;
        for (Creature* c : snapshot)
            if (c->isAlive())
                c->makeMove(*this);
        removeDead();
    }

    int countRabbits() const {
        int cnt = 0;
        for (Creature* c : animals)
            if (c->isRabbit()) ++cnt;
        return cnt;
    }

    int countWolves() const {
        int cnt = 0;
        for (Creature* c : animals)
            if (c->isWolf()) ++cnt;
        return cnt;
    }

    void print() const {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                Creature* c = cells[y][x];
                if (!c) std::cout << '.';
                else    std::cout << c->symbol();
            }
            std::cout << "\n";
        }
    }

    int getWidth() const  { return width; }
    int getHeight() const { return height; }
};

// ----------------------------- Классы Заяц и Волк -----------------------------

class Rabbit : public Creature {
    int stepsSinceReproduce;
public:
    Rabbit(int xx, int yy) : Creature(xx, yy), stepsSinceReproduce(0) {}

    char symbol() const override { return 'Z'; }
    bool isRabbit() const override { return true; }
    bool isWolf()   const override { return false; }

    void makeMove(Island& isl) override {
        if (!alive) return;
        auto coord = isl.randomStep(x, y);
        int nx = coord.first;
        int ny = coord.second;

        Creature* target = isl.getCell(nx, ny);
        if (!target) {
            isl.moveCreatureSimple(this, nx, ny);
        } else if (target->isWolf()) {
            kill();
            return;
        } // если заяц, просто остаёмся на месте

        stepsSinceReproduce++;
        if (stepsSinceReproduce >= 3) {
            stepsSinceReproduce = 0;
            isl.spawnRabbitNear(x, y);
        }
    }
};

class Wolf : public Creature {
    int stepsSinceEat;
public:
    Wolf(int xx, int yy) : Creature(xx, yy), stepsSinceEat(0) {}

    char symbol() const override { return 'W'; }
    bool isRabbit() const override { return false; }
    bool isWolf()   const override { return true; }

    void makeMove(Island& isl) override {
        if (!alive) return;
        auto coord = isl.randomStep(x, y);
        int nx = coord.first;
        int ny = coord.second;

        Creature* target = isl.getCell(nx, ny);
        if (target && target->isRabbit()) {
            target->kill();
            isl.moveCreatureSimple(this, nx, ny);
            stepsSinceEat = 0;
            isl.spawnWolfNear(x, y);
        } else if (!target) {
            isl.moveCreatureSimple(this, nx, ny);
            stepsSinceEat++;
            if (stepsSinceEat >= 9) {
                kill();
            }
        } else {
            stepsSinceEat++;
            if (stepsSinceEat >= 9) {
                kill();
            }
        }
    }
};

// ----------------------------- Размножение на соседней клетке -----------------------------

void Island::spawnRabbitNear(int x, int y) {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; ++k) {
        int nx = x + dx[k];
        int ny = y + dy[k];
        if (inBounds(nx, ny) && !cells[ny][nx]) {
            Rabbit* r = new Rabbit(nx, ny);
            addCreature(r);
            break;
        }
    }
}

void Island::spawnWolfNear(int x, int y) {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    for (int k = 0; k < 4; ++k) {
        int nx = x + dx[k];
        int ny = y + dy[k];
        if (inBounds(nx, ny) && !cells[ny][nx]) {
            Wolf* w = new Wolf(nx, ny);
            addCreature(w);
            break;
        }
    }
}

// ----------------------------- main -----------------------------

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(&std::cout);

    std::srand(static_cast<unsigned>(std::time(nullptr)));

    int w, h;
    std::cout << "Введите размеры острова (ширина высота): ";
    std::cin >> w >> h;

    if (w <= 0 || h <= 0) {
        std::cout << "Некорректные размеры.\n";
        return 0;
    }

    Island isl(w, h);

    int rabbits, wolves;
    std::cout << "Начальное количество зайцев: ";
    std::cin >> rabbits;
    std::cout << "Начальное количество волков: ";
    std::cin >> wolves;

    int maxCells = w * h;
    if (rabbits + wolves > maxCells) {
        std::cout << "Слишком много животных для такого острова.\n";
        return 0;
    }

    int steps;
    std::cout << "Количество ходов моделирования: ";
    std::cin >> steps;

    // случайно расставляем зайцев
    for (int i = 0; i < rabbits; ++i) {
        while (true) {
            int x = std::rand() % w;
            int y = std::rand() % h;
            if (!isl.getCell(x, y)) {
                isl.addCreature(new Rabbit(x, y));
                break;
            }
        }
    }
    // случайно расставляем волков
    for (int i = 0; i < wolves; ++i) {
        while (true) {
            int x = std::rand() % w;
            int y = std::rand() % h;
            if (!isl.getCell(x, y)) {
                isl.addCreature(new Wolf(x, y));
                break;
            }
        }
    }

    std::cout << "\nНачальное состояние острова:\n";
    isl.print();
    std::cout << "Зайцев: " << isl.countRabbits()
              << ", Волков: " << isl.countWolves() << "\n\n";

    for (int step = 1; step <= steps; ++step) {
        isl.step();
        std::cout << "Ход " << step << ":\n";
        isl.print();
        std::cout << "Зайцев: " << isl.countRabbits()
                  << ", Волков: " << isl.countWolves() << "\n\n";
        if (isl.countRabbits() == 0 || isl.countWolves() == 0) {
            std::cout << "Одна из популяций вымерла. Моделирование остановлено.\n";
            break;
        }
    }

    return 0;
}