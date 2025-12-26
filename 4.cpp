#include <iostream>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

void clearLine() {
    int ch;
    while ((ch = std::cin.get()) != '\n' && ch != EOF) {}
}

void copyString(char* dst, const char* src, std::size_t dstSize) {
    if (!dst || dstSize == 0) return;
    std::size_t i = 0;
    if (src) {
        while (i + 1 < dstSize && src[i] != '\0') {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

class Ship {
    int    project;
    double displacement;
    char   name[64];
public:
    Ship() : project(0), displacement(0.0) { name[0] = '\0'; }

    Ship(int p, const char* n, double d) : project(p), displacement(d) {
        copyString(name, n, sizeof(name));
    }

    int    getProject() const      { return project; }
    double getDisplacement() const { return displacement; }
    const char* getName() const    { return name; }

    void setProject(int p)         { project = p; }
    void setDisplacement(double d) { displacement = d; }
    void setName(const char* n)    { copyString(name, n, sizeof(name)); }

    void print() const {
        std::cout << "Проект: " << project
                  << ", Название: " << name
                  << ", Водоизмещение: " << displacement << " т\n";
    }

    void inputFromConsole() {
        std::cout << "Номер проекта: ";
        std::cin >> project;
        clearLine();
        std::cout << "Название корабля: ";
        std::cin.getline(name, 63);
        std::cout << "Водоизмещение (т): ";
        std::cin >> displacement;
        clearLine();
    }
};

class ShipArray {
    Ship* data;
    int   size;
public:
    ShipArray() : data(NULL), size(0) {}
    ~ShipArray() { delete[] data; }

    int  getSize() const { return size; }

    void clear() {
        delete[] data;
        data = NULL;
        size = 0;
    }

    Ship* get(int index) {
        if (index < 0 || index >= size) return NULL;
        return &data[index];
    }

    const Ship* getConst(int index) const {
        if (index < 0 || index >= size) return NULL;
        return &data[index];
    }

    void append(const Ship& s) {
        Ship* newData = new Ship[size + 1];
        for (int i = 0; i < size; ++i) newData[i] = data[i];
        newData[size] = s;
        delete[] data;
        data = newData;
        ++size;
    }

    void printAll() const {
        if (size == 0) {
            std::cout << "Список кораблей пуст.\n";
            return;
        }
        for (int i = 0; i < size; ++i) {
            std::cout << (i + 1) << ". ";
            data[i].print();
        }
    }

    void editByIndex(int index) {
        Ship* s = get(index);
        if (!s) {
            std::cout << "Неверный номер.\n";
            return;
        }
        std::cout << "Текущая информация:\n";
        s->print();
        std::cout << "Введите новые данные:\n";
        s->inputFromConsole();
    }
};

class XmlStorage {
    char filename[64];
public:
    XmlStorage(const char* fname) {
        copyString(filename, fname, sizeof(filename));
    }

    bool load(ShipArray& arr) {
        FILE* f = std::fopen(filename, "r");
        if (!f) {
            std::cout << "XML-файл \"" << filename
                      << "\" не найден. Будет создан новый.\n";
            return false;
        }

        arr.clear();

        char line[256];
        bool inShip = false;
        int project = 0;
        double disp = 0.0;
        char name[64]; name[0] = '\0';

        while (std::fgets(line, sizeof(line), f)) {
            char* p;
            if (std::strstr(line, "<ship>")) {
                inShip = true;
                project = 0; disp = 0.0; name[0] = '\0';
                continue;
            }
            if (std::strstr(line, "</ship>")) {
                if (inShip) {
                    Ship s(project, name, disp);
                    arr.append(s);
                }
                inShip = false;
                continue;
            }
            if (!inShip) continue;

            if ((p = std::strstr(line, "<project>"))) {
                char* start = std::strchr(p, '>');
                char* end   = std::strrchr(p, '<');
                if (start && end && end > start) {
                    char buf[64];
                    int len = int(end - start - 1);
                    if (len > 63) len = 63;
                    std::memcpy(buf, start + 1, len);
                    buf[len] = '\0';
                    project = std::atoi(buf);
                }
            } else if ((p = std::strstr(line, "<name>"))) {
                char* start = std::strchr(p, '>');
                char* end   = std::strrchr(p, '<');
                if (start && end && end > start) {
                    int len = int(end - start - 1);
                    if (len > 63) len = 63;
                    std::memcpy(name, start + 1, len);
                    name[len] = '\0';
                }
            } else if ((p = std::strstr(line, "<displacement>"))) {
                char* start = std::strchr(p, '>');
                char* end   = std::strrchr(p, '<');
                if (start && end && end > start) {
                    char buf[64];
                    int len = int(end - start - 1);
                    if (len > 63) len = 63;
                    std::memcpy(buf, start + 1, len);
                    buf[len] = '\0';
                    disp = std::atof(buf);
                }
            }
        }

        std::fclose(f);
        return arr.getSize() > 0;
    }

    bool save(const ShipArray& arr) {
        FILE* f = std::fopen(filename, "w");
        if (!f) {
            std::cout << "Не удалось открыть файл для записи: " << filename << "\n";
            return false;
        }
        std::fprintf(f, "<ships>\n");
        for (int i = 0; i < arr.getSize(); ++i) {
            const Ship* s = arr.getConst(i);
            if (!s) continue;
            std::fprintf(f, "  <ship>\n");
            std::fprintf(f, "    <project>%d</project>\n", s->getProject());
            std::fprintf(f, "    <name>%s</name>\n",   s->getName());
            std::fprintf(f, "    <displacement>%.2f</displacement>\n",
                         s->getDisplacement());
            std::fprintf(f, "  </ship>\n");
        }
        std::fprintf(f, "</ships>\n");
        std::fclose(f);
        return true;
    }
};

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(&std::cout);

    const char* xmlFile = "ships.xml";
    ShipArray ships;
    XmlStorage storage(xmlFile);

    bool loaded = storage.load(ships);
    if (!loaded || ships.getSize() < 3) {
        ships.clear();
        ships.append(Ship(22220, "Арктика",        32747));
        ships.append(Ship(10521, "Советский Союз", 21000));
        ships.append(Ship(12700, "Александрит",      800));
        storage.save(ships);
        std::cout << "Создан новый XML-файл с начальными данными о 3 кораблях.\n";
    }

    bool running = true;
    while (running) {
        std::cout << "\nМеню:\n";
        std::cout << "1. Показать все корабли\n";
        std::cout << "2. Показать информацию о корабле по номеру\n";
        std::cout << "3. Добавить новый корабль\n";
        std::cout << "4. Редактировать корабль\n";
        std::cout << "5. Выход\n";
        std::cout << "Выбор: ";

        int choice;
        std::cin >> choice;
        clearLine();

        if (choice == 1) {
            ships.printAll();
        } else if (choice == 2) {
            std::cout << "Номер корабля (1.." << ships.getSize() << "): ";
            int idx; std::cin >> idx; clearLine();
            Ship* s = ships.get(idx - 1);
            if (s) s->print(); else std::cout << "Нет такого корабля.\n";
        } else if (choice == 3) {
            Ship s;
            std::cout << "Ввод данных нового корабля:\n";
            s.inputFromConsole();
            ships.append(s);
            std::cout << "Корабль добавлен.\n";
        } else if (choice == 4) {
            std::cout << "Номер корабля для редактирования (1.." << ships.getSize() << "): ";
            int idx; std::cin >> idx; clearLine();
            ships.editByIndex(idx - 1);
        } else if (choice == 5) {
            std::cout << "Сохранить изменения перед выходом? (1 - да, 0 - нет): ";
            int saveChoice;
            std::cin >> saveChoice;
            clearLine();
            if (saveChoice == 1) {
                if (storage.save(ships))
                    std::cout << "Данные сохранены в \"" << xmlFile << "\".\n";
                else
                    std::cout << "Ошибка при сохранении.\n";
            } else {
                std::cout << "Изменения не сохранены.\n";
            }
            running = false;
        } else {
            std::cout << "Неизвестный пункт меню.\n";
        }
    }

    return 0;
}