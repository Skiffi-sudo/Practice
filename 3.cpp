#include <iostream>
#include < и>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif

// ----------------------------- Константы -----------------------------

const int MAX_WORDS = 200;
const int MAX_LEN   = 64;

// ----------------------------- Утилиты для слов -----------------------------

void stripPunctuation(char* w) {
    int len = std::strlen(w);
    while (len > 0) {
        char c = w[len-1];
        if (c=='.' || c==',' || c=='!' || c=='?' ||
            c==':' || c==';' || c=='"' || c=='\'' ||
            c==')' || c=='(')
        {
            w[len-1] = '\0';
            --len;
        } else break;
    }
}

void normalizeWord(const char* src, char* dst) {
    std::strcpy(dst, src);
    const char* p = std::strstr(dst, "др");
    if (!p) p = std::strstr(dst, "ДР");
    if (p) {
        int pos = int(p - dst) + int(std::strlen("др"));
        dst[pos] = '\0';
    }
}

int findWord(char arr[][MAX_LEN], int size, const char* word) {
    for (int i = 0; i < size; ++i)
        if (std::strcmp(arr[i], word) == 0)
            return i;
    return -1;
}

// ----------------------------- Чтение слов из файла -----------------------------

int readWords(const char* filename, char words[][MAX_LEN]) {
    FILE* f = std::fopen(filename, "r");
    if (!f) {
        std::cout << "Не удалось открыть файл \"" << filename << "\".\n";
        return 0;
    }
    int count = 0;
    char buf[MAX_LEN];
    while (count < MAX_WORDS && std::fscanf(f, "%63s", buf) == 1) {
        stripPunctuation(buf);
        if (buf[0] != '\0') {
            std::strcpy(words[count], buf);
            ++count;
        }
    }
    std::fclose(f);
    return count;
}

// ----------------------------- Построение частот (find + lambda) -----------------------------

void buildFrequencies(char words[][MAX_LEN], int wordCount,
                      char unique[][MAX_LEN], int &uniqueCount,
                      int counts[]) {
    uniqueCount = 0;

    auto addWord = [&](const char* original) {
        char norm[MAX_LEN];
        normalizeWord(original, norm);
        int idx = findWord(unique, uniqueCount, norm); // алгоритм find
        if (idx == -1) {
            std::strcpy(unique[uniqueCount], norm);
            counts[uniqueCount] = 1;
            ++uniqueCount;
        } else {
            counts[idx]++;
        }
    };

    for (int i = 0; i < wordCount; ++i)
        addWord(words[i]);
}

// ----------------------------- Отбор слов с ядром "др" -----------------------------

int extractCoreWords(char unique[][MAX_LEN], int counts[], int uniqueCount,
                     char coreWords[][MAX_LEN], int coreCounts[]) {
    int coreN = 0;
    for (int i = 0; i < uniqueCount; ++i) {
        if (std::strstr(unique[i], "др") || std::strstr(unique[i], "ДР")) {
            std::strcpy(coreWords[coreN], unique[i]);
            coreCounts[coreN] = counts[i];
            ++coreN;
        }
    }
    return coreN;
}

// ----------------------------- main -----------------------------

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(&std::cout);

    const char* filename = "skorogovorka.txt";

    std::cout << "Программа читает скороговорку из файла \"" << filename << "\".\n";
    std::cout << "Каждое слово попадает в список (массив слов).\n";
    std::cout << "Затем с помощью алгоритма find и лямбда-выражения\n"
                 "формируются два \"вектора\": слово + количество повторений\n"
                 "без учёта окончания после ядра \"др\" (тунДРы, выДРЫ и т.п.).\n\n";

    char words[MAX_WORDS][MAX_LEN];
    int wordCount = readWords(filename, words);
    if (wordCount == 0) {
        std::cout << "Список слов пуст. Проверьте содержимое файла.\n";
        return 0;
    }

    std::cout << "Слова из скороговорки по порядку:\n";
    for (int i = 0; i < wordCount; ++i)
        std::cout << (i+1) << " - " << words[i] << "\n";

    char unique[MAX_WORDS][MAX_LEN];
    int counts[MAX_WORDS];
    int uniqueCount = 0;

    buildFrequencies(words, wordCount, unique, uniqueCount, counts);

    char coreWords[MAX_WORDS][MAX_LEN];
    int coreCounts[MAX_WORDS];
    int coreN = extractCoreWords(unique, counts, uniqueCount,
                                 coreWords, coreCounts);

    std::cout << "\nВектора с ядром скороговорки (ядро - \"др\"):\n";
    if (coreN == 0) {
        std::cout << "Слов с ядром \"др\" не найдено.\n";
    } else {
        for (int i = 0; i < coreN; ++i)
            std::cout << coreWords[i] << " -> " << coreCounts[i] << "\n";
    }

    return 0;
}