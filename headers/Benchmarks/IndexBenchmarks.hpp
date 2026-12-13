#ifndef INDEX_BENCHMARKS_HPP
#define INDEX_BENCHMARKS_HPP

#include <filesystem>
#include <string>

#include "../AlphabeticalIndex.hpp"

using WordPages = DynamicArray<KeyValue<std::string, DynamicArray<int>>>;

struct BenchmarkDataset {
    std::string fileName;         // Имя исходного файла
    int characterCount = 0;      // Число символов в тексте
    int wordCount = 0;           // Число исходных слов до очистки пунктуации
    PaginationResult pagination; // Страницы и слова с номерами страниц
};

/* Читает текст, считает символы и разбивает текст на страницы */
BenchmarkDataset LoadBenchmarkDataset(const std::filesystem::path& filePath, int pageSize, PageUnit unit);

struct SearchQueries {
    DynamicArray<std::string> existedKeys; // Запросы с существующими ключами
    DynamicArray<std::string> missedKeys;  // Запросы с отсутствующими ключами
    DynamicArray<std::string> mixedKeys;   // Оба массива запросов после перемешивания
};

/* Создаёт три массива запросов для готового указателя */
SearchQueries MakeSearchQueries(const ArrayIndex& array, int queriesPerGroup, unsigned int seed);

/* Проверяет совпадение результатов поиска в подготовленных указателях */
void VerifySearchResults(const ArrayIndex& array, const HashIndex& dictionary,
                         const DynamicArray<std::string>& queries,
                         const std::string& fileName, CaseMode mode,
                         const ListIndex* list = nullptr, const BSTIndex* bst = nullptr,
                         const AVLIndex* avl = nullptr);

/* Измеряет время одного построения указателя на отсортированном массиве */
double MeasureBuild(const WordPages& wordPages, CaseMode mode);

/* Измеряет время одного построения указателя на хеш-таблице */
double MeasureBuild(const WordPages& wordPages, int bucketCount, CaseMode mode);

/* Измеряет время одного построения указателя на отсортированном списке */
double MeasureBuild(const WordPages& wordPages, CaseMode mode, ListIndexTag);

/* Измеряет время одного построения указателя на BST-словаре */
double MeasureBuild(const WordPages& wordPages, CaseMode mode, BSTIndexTag);

/* Измеряет время одного построения указателя на AVL-словаре */
double MeasureBuild(const WordPages& wordPages, CaseMode mode, AVLIndexTag);

/* Измеряет время поиска всех запросов в готовом указателе на массиве */
double MeasureSearch(const ArrayIndex& array, const DynamicArray<std::string>& queries, SearchMode mode);

/* Измеряет время поиска всех запросов в готовом указателе на хеш-таблице */
double MeasureSearch(const HashIndex& dictionary, const DynamicArray<std::string>& queries);

/* Измеряет время линейного поиска в готовом указателе на списке */
double MeasureSearch(const ListIndex& list, const DynamicArray<std::string>& queries);

/* Измеряет время поиска всех запросов в готовом указателе на BST-словаре */
double MeasureSearch(const BSTIndex& bst, const DynamicArray<std::string>& queries);

/* Измеряет время поиска всех запросов в готовом указателе на AVL-словаре */
double MeasureSearch(const AVLIndex& avl, const DynamicArray<std::string>& queries);

struct BenchmarkStatistics {
    double meanMilliseconds = 0;   // Среднее время в миллисекундах
    double medianMilliseconds = 0; // Медиана времени в миллисекундах
};

/* Вычисляет среднее и медиану, не изменяя исходные времена */
BenchmarkStatistics CalculateStatistics(const DynamicArray<double>& times);

struct BenchmarkExperiment {
    std::string fileName;       // Имя исходного текстового файла
    int characterCount = 0;     // Число символов в тексте
    int wordCount = 0;          // Число слов в тексте
    int uniqueKeys = 0;         // Число уникальных ключей выбранного режима
    int pageSize = 2;           // Стандартный размер страницы
    PageUnit unit = PageUnit::Words; // Единица разбиения текста
    std::string structure;      // SortedArray, HashDictionary, SortedList, BSTDictionary или AVLDictionary
    CaseMode mode = CaseMode::NotDepend; // Режим учёта регистра
    int bucketCount = 0;        // Число корзин хеш-таблицы
    std::string operation;      // Build или Search
    std::string searchMethod;   // Half, Golden, Hash, Linear, BST или AVL, для построения пустая строка
    std::string queryGroup;     // existedKeys, missedKeys или mixedKeys, для построения пустая строка
    int queryCount = 0;         // Число запросов, для построения равно 0
    unsigned int seed = 0;      // Начальное значение генератора запросов
};

/* Дописывает отдельные времена и итоговую строку одного эксперимента */
void SaveBenchmarksCSV(const std::filesystem::path& runDirectory,
                       const BenchmarkExperiment& experiment, const DynamicArray<double>& times);

enum class BenchmarkSeries {
    All,
    SortedArray,
    HashDictionary,
    SortedList,
    BSTDictionary,
    AVLDictionary,
    Count
};

struct BenchmarkSettings {
    BenchmarkSeries series = BenchmarkSeries::All; // Основная серия или эксперименты одной структуры
    int MeasurementCount = 1;    // Число повторов каждого эксперимента
    int queriesPerGroup = 5000;  // Число существующих и отсутствующих запросов
    unsigned int seed = 42;      // Начальное значение генератора запросов
    int pageSize = 100;          // Стандартный размер страницы
    PageUnit unit = PageUnit::Words; // Единица разбиения текста
    std::filesystem::path dataDirectory = "benchmark-data"; // Папка исходных текстов
    std::filesystem::path outputDirectory = "results";      // Папка отдельных запусков
    DynamicArray<std::string> files; // Выбранные имена файлов, пустой массив означает шесть основных
};

struct BenchmarkResult {
    BenchmarkExperiment experiment;  // Описание завершённого эксперимента
    DynamicArray<double> times;      // Отдельные времена в порядке замеров
    BenchmarkStatistics statistics;  // Среднее время и медиана
};

struct BenchmarkRunResults {
    std::filesystem::path directory;           // Папка текущего запуска
    DynamicArray<BenchmarkResult> experiments; // Завершённые и сохранённые эксперименты
    DynamicArray<std::string> messages;        // Сообщения о пропущенных экспериментах
};

/* Проверяет и сохраняет настройки следующего запуска */
void SetBenchmarkSettings(const BenchmarkSettings& settings);

/* Возвращает результаты и сообщения текущего запуска */
const BenchmarkRunResults& GetBenchmarkResults();

/* Запуск всех бенчмарков */                       
void RunBenchmarks(); 


#endif /* INDEX_BENCHMARKS_HPP */
