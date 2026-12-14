#ifndef INDEX_BENCHMARKS_CPP
#define INDEX_BENCHMARKS_CPP

#include <array>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem> // Для обхода папки с .txt
#include <fstream>    // Для чтения файлов  .txt
#include <iomanip>
#include <limits>
#include <locale>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

#include "../../headers/Benchmarks/IndexBenchmarks.hpp"
#include "../../headers/Index/TextPreparation.hpp"
#include "../../headers/Exceptions.hpp"

static BenchmarkSettings   benchmarkSettings; // Настройки следующего запуска
static BenchmarkRunResults benchmarkResults;  // Результаты текущего запуска для будущей таблицы GUI
static bool settingsConfigured = false;       // Были ли явно заданы настройки

/* Читает текст, считает символы и разбивает текст на страницы */
BenchmarkDataset LoadBenchmarkDataset(const std::filesystem::path& filePath, int pageSize, PageUnit unit) {
    if(pageSize < 2) throw SizeIsIncorrect("Benchmarks::LoadBenchmarkDataset - Page size must be at least 2");

    std::ifstream file(filePath, std::ios::binary); // Исходный файл без преобразования переводов строк
    if(!file.is_open()) throw FileError("Benchmarks::LoadBenchmarkDataset - Cannot open file: " + filePath.string());
    
    std::ostringstream buffer; // Содержимое исходного файла
    buffer << file.rdbuf();
    if(file.bad() || buffer.bad()) throw FileError("Benchmarks::LoadBenchmarkDataset - Cannot read file: " + filePath.string());

    const std::string text = buffer.str(); // Полный текст для подсчёта символов и разбиения
    BenchmarkDataset dataset;             // Подготовленные данные одного текста
    std::istringstream words(text);        // Поток для подсчёта исходных слов
    std::string word;                      // Очередное слово до очистки пунктуации
    while(words >> word) ++dataset.wordCount;
    
    dataset.fileName       = filePath.filename().string();
    dataset.characterCount = CountChars(text);
    dataset.pagination     = SplitIntoPages(text, pageSize, unit);

    return dataset;
}

/* Создаёт три массива запросов для готового указателя */
SearchQueries MakeSearchQueries(const ArrayIndex& array, int queriesPerGroup, unsigned int seed) {
    if(queriesPerGroup < 1)                                   throw SizeIsIncorrect("Benchmarks::MakeSearchQueries - Queries per group must be at least 1");
    if(queriesPerGroup > std::numeric_limits<int>::max() / 2) throw SizeIsIncorrect("Benchmarks::MakeSearchQueries - Mixed queries exceed the maximum array size");
    if(array.GetLength() == 0)                                throw InvalidArgument("Benchmarks::MakeSearchQueries - Cannot generate existing queries for an empty index");

    SearchQueries queries; // Три массива запросов одного эксперимента
    queries.existedKeys.Reserve(queriesPerGroup);
    queries.missedKeys.Reserve(queriesPerGroup);
    queries.mixedKeys.Reserve(2 * queriesPerGroup);

    std::mt19937 generator(seed); // Генератор для воспроизводимого выбора и перемешивания
    std::uniform_int_distribution<int> keyIndex(0, array.GetLength() - 1); // Диапазон существующих ключей
    
    unsigned long long missedNumber = 0; // Номер кандидата в отсутствующие ключи
    KeyValue<std::string, DynamicArray<int>> entry; // Ключ для проверки отсутствия в массиве

    for(int i = 0; i < queriesPerGroup; ++i) {
        queries.existedKeys.Append(array[keyIndex(generator)].key);

        // Пропускаем кандидатов, которые уже присутствуют в указателе
        do {
            entry.key = "benchmark_missing_" + std::to_string(missedNumber);
            ++missedNumber;
        } while(array.Index(entry, SearchMode::Half) != -1);

        queries.missedKeys.Append(entry.key);
        queries.mixedKeys.Append(queries.existedKeys[i]);
        queries.mixedKeys.Append(queries.missedKeys[i]);
    }

    // Перемешиваем общий массив, сохраняя два исходных массива запросов
    for(int i = queries.mixedKeys.GetLength() - 1; i > 0; --i) {
        std::uniform_int_distribution<int> swapIndex(0, i); // Диапазон ещё не перемешанных позиций
        const int position = swapIndex(generator);         // Позиция для обмена с текущим элементом
        std::swap(queries.mixedKeys[i], queries.mixedKeys[position]);
    }

    return queries;
}

/* Проверяет совпадение результатов поиска в подготовленных указателях */
void VerifySearchResults(const ArrayIndex& array, const HashIndex& dictionary,
                         const DynamicArray<std::string>& queries,
                         const std::string& fileName, CaseMode mode, const ListIndex* list, const BSTIndex* bst,
                         const AVLIndex* avl) {

    for(int i = 0; i < queries.GetLength(); ++i) {

        const std::string& key = queries[i]; // Готовый ключ без повторной нормализации
        const KeyValue<std::string, DynamicArray<int>> entry{key, {}}; // Запрос для поиска в массиве
        const int halfPosition = array.Index(entry, SearchMode::Half);     // Результат деления пополам

        const int goldenPosition = array.Index(entry, SearchMode::Golden); // Результат золотого сечения
        const bool hashFound     = dictionary.ContainsKey(key); // Наличие ключа в хеш-таблице
        const int listPosition   = list ? list->Index(entry) : halfPosition;
        const bool bstFound      = bst ? bst->ContainsKey(key) : halfPosition >= 0;
        const bool avlFound      = avl ? avl->ContainsKey(key) : halfPosition >= 0; // Наличие ключа в словаре на AVL

        const std::string context = "Benchmarks::VerifySearchResults - File: " + fileName
            + "; case mode: " + (mode == CaseMode::Depend ? "Depend" : "NotDepend")
            + "; key: " + key; // Данные для сообщения о первом расхождении

        if((halfPosition >= 0) != (goldenPosition >= 0) || (halfPosition >= 0) != hashFound
           || (halfPosition >= 0) != (listPosition >= 0) || (halfPosition >= 0) != bstFound
           || (halfPosition >= 0) != avlFound) {
            throw SearchResultsMismatch(context + "; key presence differs between search methods");
        }

        // Если все методы сообщили об отсутствии ключа, сравнивать страницы не нужно
        if(!hashFound) continue;

        const DynamicArray<int>& halfPages   = array[halfPosition].value;     // Страницы, найденные методом Half
        const DynamicArray<int>& goldenPages = array[goldenPosition].value;   // Страницы, найденные методом Golden
        const DynamicArray<int>& hashPages   = dictionary.Get(key);           // Страницы из хеш-таблицы
        const DynamicArray<int>& listPages   = list ? (*list)[listPosition].value : halfPages;
        const DynamicArray<int>& bstPages    = bst ? bst->Get(key) : halfPages;
        const DynamicArray<int>& avlPages    = avl ? avl->Get(key) : halfPages; // Страницы из словаря на AVL

        if(halfPages.GetLength() != goldenPages.GetLength() || halfPages.GetLength() != hashPages.GetLength()
           || halfPages.GetLength() != listPages.GetLength() || halfPages.GetLength() != bstPages.GetLength()
           || halfPages.GetLength() != avlPages.GetLength()) {
            throw SearchResultsMismatch(context + "; page counts differ between search methods");
        }

        for(int j = 0; j < halfPages.GetLength(); ++j) {
            if(halfPages[j] != goldenPages[j] || halfPages[j] != hashPages[j]
               || halfPages[j] != listPages[j] || halfPages[j] != bstPages[j] || halfPages[j] != avlPages[j]) {
                throw SearchResultsMismatch(context + "; page numbers differ between search methods");
            }
        }
    }
}

/* Замеряет построение указателя, выбранного тегом */
template <class Tag>
static double MeasureTaggedBuild(const WordPages& wordPages, CaseMode mode, Tag tag) {
    const auto start = std::chrono::steady_clock::now();
    const auto index = BuildIndex(wordPages, mode, tag);
    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

/* Измеряет время одного построения указателя на отсортированном массиве */
double MeasureBuild(const WordPages& wordPages, CaseMode mode) {
    return MeasureTaggedBuild(wordPages, mode, ArrayIndexTag{});
}

/* Измеряет время одного построения указателя на хеш-таблице */
double MeasureBuild(const WordPages& wordPages, int bucketCount, CaseMode mode) {
    if(bucketCount < 1) throw SizeIsIncorrect("Benchmarks::MeasureBuild - Bucket count must be at least 1");

    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now(); // Начало замера
    const HashIndex dictionary = BuildIndex(wordPages, bucketCount, mode, HashIndexTag{}); // Новый указатель для одного замера
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();   // Конец замера

    return std::chrono::duration<double, std::milli>(end - start).count();
}

/* Измеряет время одного построения указателя на отсортированном списке */
double MeasureBuild(const WordPages& wordPages, CaseMode mode, ListIndexTag tag) {
    return MeasureTaggedBuild(wordPages, mode, tag);
}

/* Измеряет время одного построения указателя на BST-словаре */
double MeasureBuild(const WordPages& wordPages, CaseMode mode, BSTIndexTag tag) {
    return MeasureTaggedBuild(wordPages, mode, tag);
}

/* Измеряет время одного построения указателя на AVL-словаре */
double MeasureBuild(const WordPages& wordPages, CaseMode mode, AVLIndexTag tag) {
    return MeasureTaggedBuild(wordPages, mode, tag);
}

/* Замеряет поиск в отсортированном указателе по заранее подготовленным ключам */
template <class Index, class FindPosition>
static double MeasureSortedSearch(const Index& index, const DynamicArray<std::string>& queries, FindPosition findPosition) {
    DynamicArray<KeyValue<std::string, DynamicArray<int>>> entries(queries.GetLength());
    for(int i = 0; i < queries.GetLength(); ++i) {
        entries[i].key = queries[i];
    }

    volatile int foundPageCount = 0; // Результат поиска, volatile не позволяет оптимизатору удалить неиспользуемые вычисления
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now(); // Начало замера
    for(int i = 0; i < entries.GetLength(); ++i) {
        const int position = findPosition(index, entries[i]);
        if(position >= 0) foundPageCount = index[position].value.GetLength();
        else foundPageCount = 0;
    }
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now(); // Конец замера

    (void)foundPageCount;
    return std::chrono::duration<double, std::milli>(end - start).count();
}

/* Измеряет время поиска всех запросов в готовом указателе на массиве */
double MeasureSearch(const ArrayIndex& array, const DynamicArray<std::string>& queries, SearchMode mode) {
    if(mode != SearchMode::Half && mode != SearchMode::Golden) throw InvalidArgument("Benchmarks::MeasureSearch - Unknown array search mode");

    return MeasureSortedSearch(array, queries, [mode](const ArrayIndex& index, const auto& entry) {
        return index.Index(entry, mode);
    });
}

/* Измеряет время линейного поиска в готовом указателе на списке */
double MeasureSearch(const ListIndex& list, const DynamicArray<std::string>& queries) {
    return MeasureSortedSearch(list, queries, [](const ListIndex& index, const auto& entry) {
        return index.Index(entry);
    });
}

/* Замеряет поиск всех запросов в готовом словарном указателе */
template <class Dictionary>
static double MeasureDictionarySearch(const Dictionary& dictionary, const DynamicArray<std::string>& queries) {
    
    volatile int foundPageCount = 0; // Результат поиска, volatile не позволяет оптимизатору удалить неиспользуемые вычисления
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now(); // Начало замера
    for(int i = 0; i < queries.GetLength(); ++i) {
        if(dictionary.ContainsKey(queries[i])) foundPageCount = dictionary.Get(queries[i]).GetLength();
        else foundPageCount = 0;
    }
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now(); // Конец замера

    (void)foundPageCount;
    return std::chrono::duration<double, std::milli>(end - start).count();
}

/* Измеряет время поиска в готовом указателе на хеш-таблице */
double MeasureSearch(const HashIndex& dictionary, const DynamicArray<std::string>& queries) {
    return MeasureDictionarySearch(dictionary, queries);
}

/* Измеряет время поиска в готовом указателе на BST-словаре */
double MeasureSearch(const BSTIndex& bst, const DynamicArray<std::string>& queries) {
    return MeasureDictionarySearch(bst, queries);
}

/* Измеряет время поиска в готовом указателе на AVL-словаре */
double MeasureSearch(const AVLIndex& avl, const DynamicArray<std::string>& queries) {
    return MeasureDictionarySearch(avl, queries);
}

/* Вычисляет среднее и медиану, не изменяя исходные времена */
BenchmarkStatistics CalculateStatistics(const DynamicArray<double>& times) {
    const int count = times.GetLength(); // Число замеров одного эксперимента
    if(count == 0) throw SizeIsIncorrect("Benchmarks::CalculateStatistics - Times array must not be empty");

    BenchmarkStatistics statistics; // Среднее и медиана в миллисекундах
    for(int i = 0; i < count; ++i) {
        if(!std::isfinite(times[i]) || times[i] < 0) {
            throw InvalidArgument("Benchmarks::CalculateStatistics - Times must be finite and nonnegative");
        }
        statistics.meanMilliseconds += times[i] / count;
    }

    const SortedArray<double> sortedTimes(times); // Отсортированная копия времён для определения медианы
    const int middle = count / 2; // Индекс среднего элемента отсортированного массива
    if(count % 2 == 1) statistics.medianMilliseconds = sortedTimes[middle];
    else {
        statistics.medianMilliseconds = sortedTimes[middle - 1]
            + (sortedTimes[middle] - sortedTimes[middle - 1]) / 2;
    }

    return statistics;
}

/* Дописывает отдельные времена и итоговую строку одного эксперимента */
void SaveBenchmarksCSV(const std::filesystem::path& runDirectory,
                       const BenchmarkExperiment& experiment, const DynamicArray<double>& times) {
    if(runDirectory.empty() || experiment.fileName.empty() || experiment.structure.empty()) {
        throw InvalidArgument("Benchmarks::SaveBenchmarksCSV - Run directory, file name and structure must not be empty");
    }
    if(experiment.characterCount < 0 || experiment.wordCount < 0 || experiment.uniqueKeys < 0
       || experiment.pageSize < 2 || experiment.bucketCount < 0 || experiment.queryCount < 0) {
        throw SizeIsIncorrect("Benchmarks::SaveBenchmarksCSV - Invalid experiment sizes");
    }
    if(experiment.unit != PageUnit::Words && experiment.unit != PageUnit::Characters) {
        throw InvalidArgument("Benchmarks::SaveBenchmarksCSV - Unknown page unit");
    }
    if(experiment.mode != CaseMode::Depend && experiment.mode != CaseMode::NotDepend) {
        throw InvalidArgument("Benchmarks::SaveBenchmarksCSV - Unknown case mode");
    }
    if(experiment.operation != "Build" && experiment.operation != "Search") {
        throw InvalidArgument("Benchmarks::SaveBenchmarksCSV - Operation must be Build or Search");
    }
    const bool isSearch = experiment.operation == "Search"; // Нужен ли расчёт времени на один запрос
    if((isSearch && experiment.queryCount < 1) || (!isSearch && experiment.queryCount != 0)) {
        throw SizeIsIncorrect("Benchmarks::SaveBenchmarksCSV - Search requires queries, build requires query count 0");
    }

    std::filesystem::path csvName = std::filesystem::path(experiment.fileName).filename(); // Имя CSV без пути исходного текста
    if(csvName.empty() || csvName == "." || csvName == "..") {
        throw InvalidArgument("Benchmarks::SaveBenchmarksCSV - Invalid source file name");
    }
    csvName.replace_extension(".csv");

    const BenchmarkStatistics statistics = CalculateStatistics(times); // Итоги всех замеров эксперимента
    const int measurementCount = times.GetLength(); // Число пронумерованных папок
    const std::string header = "file_name,character_count,word_count,unique_keys,page_size,page_unit,structure,case_mode,bucket_count,operation,search_method,query_group,query_count,seed"; // Общие столбцы CSV
    std::ostringstream metadata; // Общая часть строки для отдельных времён и итогов
    metadata.imbue(std::locale::classic());
    metadata << std::quoted(experiment.fileName, '"', '"') << ','
             << experiment.characterCount << ',' << experiment.wordCount << ',' << experiment.uniqueKeys << ','
             << experiment.pageSize << ',' << (experiment.unit == PageUnit::Words ? "Words" : "Characters") << ','
             << std::quoted(experiment.structure, '"', '"') << ','
             << (experiment.mode == CaseMode::Depend ? "Depend" : "NotDepend") << ','
             << experiment.bucketCount << ',' << experiment.operation << ','
             << std::quoted(experiment.searchMethod, '"', '"') << ','
             << std::quoted(experiment.queryGroup, '"', '"') << ',' << experiment.queryCount << ',' << experiment.seed;

    // Сначала записываем отдельные времена, последним файлом дописываем итоговый CSV
    for(int measurement = 0; ; ++measurement) {
        const bool isSummary = measurement == measurementCount; // Последний проход записывает среднее и медиану
        std::filesystem::path directory = runDirectory; // Папка текущего CSV
        if(!isSummary) directory /= std::to_string(measurement + 1);

        std::error_code error; // Ошибка файловой системы без стандартного исключения
        std::filesystem::create_directories(directory, error);
        if(error) throw FileError("Benchmarks::SaveBenchmarksCSV - Cannot create directory: " + directory.string() + "; " + error.message());

        const std::filesystem::path filePath = directory / csvName; // Полный путь текущего CSV
        const bool writeHeader = !std::filesystem::exists(filePath, error)
            || std::filesystem::file_size(filePath, error) == 0; // Заголовок нужен только новому или пустому файлу
        if(error) throw FileError("Benchmarks::SaveBenchmarksCSV - Cannot inspect file: " + filePath.string() + "; " + error.message());

        std::ofstream file(filePath, std::ios::app | std::ios::binary); // Добавляем строку без преобразования переводов строк
        if(!file.is_open()) throw FileError("Benchmarks::SaveBenchmarksCSV - Cannot open file: " + filePath.string());
        file.imbue(std::locale::classic());
        file << std::setprecision(std::numeric_limits<double>::max_digits10);
        if(writeHeader) {
            file << header << (isSummary
                ? ",MeasurementCount,mean_ms,median_ms,mean_ns_per_query,median_ns_per_query\n"
                : ",measurement,time_ms,time_ns_per_query\n");
        }

        file << metadata.str() << ',';
        if(isSummary) {
            file << measurementCount << ',' << statistics.meanMilliseconds << ',' << statistics.medianMilliseconds << ',';
            if(isSearch) file << statistics.meanMilliseconds * 1000000 / experiment.queryCount;
            file << ',';
            if(isSearch) file << statistics.medianMilliseconds * 1000000 / experiment.queryCount;
        } else {
            file << measurement + 1 << ',' << times[measurement] << ',';
            if(isSearch) file << times[measurement] * 1000000 / experiment.queryCount;
        }
        file << '\n';
        file.close();
        if(!file) throw FileError("Benchmarks::SaveBenchmarksCSV - Cannot write file: " + filePath.string());
        if(isSummary) break;
    }
}

/* Проверяет и сохраняет настройки следующего запуска */
void SetBenchmarkSettings(const BenchmarkSettings& settings) {
    if(settings.series != BenchmarkSeries::All && settings.series != BenchmarkSeries::SortedArray
       && settings.series != BenchmarkSeries::HashDictionary && settings.series != BenchmarkSeries::SortedList
       && settings.series != BenchmarkSeries::BSTDictionary && settings.series != BenchmarkSeries::AVLDictionary) {
        throw InvalidArgument("Benchmarks::SetBenchmarkSettings - Unknown benchmark series");
    }
    if(settings.MeasurementCount < 1 || settings.queriesPerGroup < 1
       || settings.queriesPerGroup > std::numeric_limits<int>::max() / 2 || settings.pageSize < 2) {
        throw SizeIsIncorrect("Benchmarks::SetBenchmarkSettings - Invalid measurement count, query count or page size");
    }
    if(settings.unit != PageUnit::Words && settings.unit != PageUnit::Characters) {
        throw InvalidArgument("Benchmarks::SetBenchmarkSettings - Unknown page unit");
    }
    if(settings.dataDirectory.empty() || settings.outputDirectory.empty()) {
        throw InvalidArgument("Benchmarks::SetBenchmarkSettings - Data and output directories must not be empty");
    }
    for(int i = 0; i < settings.files.GetLength(); ++i) {
        const std::filesystem::path fileName = settings.files[i]; // Имя выбранного исходного файла
        if(fileName.empty() || fileName != fileName.filename() || fileName.extension() != ".txt") {
            throw InvalidArgument("Benchmarks::SetBenchmarkSettings - Expected a text file name without directories");
        }
        for(int j = 0; j < i; ++j) {
            if(settings.files[i] == settings.files[j]) {
                throw InvalidArgument("Benchmarks::SetBenchmarkSettings - Duplicate file name: " + settings.files[i]);
            }
        }
    }

    benchmarkSettings = settings;
    settingsConfigured = true;
}

/* Возвращает результаты и сообщения текущего запуска */
const BenchmarkRunResults& GetBenchmarkResults() {
    return benchmarkResults;
}

/* Запускает проверки и замеры для всех входных файлов */
void RunBenchmarks() {
    if(!settingsConfigured) throw InvalidArgument("Benchmarks::RunBenchmarks - Set benchmark settings before running");
    const BenchmarkSettings settings = benchmarkSettings; // Одна конфигурация для всех экспериментов запуска
    struct Operation {
        BenchmarkSeries series;
        const char* structure;
        const char* searchMethod = nullptr; // Пустой метод означает построение
        SearchMode searchMode = SearchMode::Half;
    };
    const Operation operations[] = {
        {BenchmarkSeries::SortedArray, "SortedArray"},
        {BenchmarkSeries::HashDictionary, "HashDictionary"},
        {BenchmarkSeries::SortedList, "SortedList"},
        {BenchmarkSeries::BSTDictionary, "BSTDictionary"},
        {BenchmarkSeries::AVLDictionary, "AVLDictionary"},
        {BenchmarkSeries::SortedArray, "SortedArray", "Half"},
        {BenchmarkSeries::SortedArray, "SortedArray", "Golden", SearchMode::Golden},
        {BenchmarkSeries::HashDictionary, "HashDictionary", "Hash"},
        {BenchmarkSeries::SortedList, "SortedList", "Linear"},
        {BenchmarkSeries::BSTDictionary, "BSTDictionary", "BST"},
        {BenchmarkSeries::AVLDictionary, "AVLDictionary", "AVL"}
    };
    DynamicArray<std::string> files = settings.files;       // Выбранные тексты или основная серия
    if(files.GetLength() == 0) {
        files.Append("10_3_sym.txt");
        files.Append("10_4_sym.txt");
        files.Append("10_5_sym.txt");
        files.Append("10_6_sym.txt");
        files.Append("5x10_6_sym.txt");
        files.Append("10_7_sym.txt");
    }

    const std::time_t now = std::time(nullptr); // Время начала запуска
    const std::tm* localTime = std::localtime(&now); // Местные дата и время

    if(localTime == nullptr) throw InvalidArgument("Benchmarks::RunBenchmarks - Cannot determine local date and time");

    std::ostringstream directoryName; // Имя папки в формате число-месяц_часы-минуты-секунды
    directoryName << std::put_time(localTime, "%d-%m_%H-%M-%S");
    const std::filesystem::path runDirectory = settings.outputDirectory / directoryName.str(); // Папка только этого запуска

    std::error_code error; // Ошибка файловой системы без стандартного исключения
    std::filesystem::create_directories(settings.outputDirectory, error);

    if(error) throw FileError("Benchmarks::RunBenchmarks - Cannot create output directory: " + error.message());

    const bool created = std::filesystem::create_directory(runDirectory, error); // Проверка, что папка запуска новая

    if(error) throw FileError("Benchmarks::RunBenchmarks - Cannot create run directory: " + error.message());
    if(!created) throw FileError("Benchmarks::RunBenchmarks - Run directory already exists, retry in the next second: " + runDirectory.string());

    benchmarkResults = BenchmarkRunResults{};
    benchmarkResults.directory = runDirectory;

    for(int fileIndex = 0; fileIndex < files.GetLength(); ++fileIndex) {
        const BenchmarkDataset dataset = LoadBenchmarkDataset(settings.dataDirectory / files[fileIndex], settings.pageSize, settings.unit); // Один раз загруженный и разбитый текст
        for(int caseIndex = 0; caseIndex < 2; ++caseIndex) {
           
            const CaseMode mode = caseIndex == 0 ? CaseMode::Depend : CaseMode::NotDepend; // Режим текущей серии
            const ArrayIndex array = BuildIndex(dataset.pagination.wordPages, mode, ArrayIndexTag{}); // Готовый массив вне замеров
            const int uniqueKeys = array.GetLength(); // Число уникальных ключей выбранного режима
            if(uniqueKeys == 0) {
                benchmarkResults.messages.Append("Файл: " + dataset.fileName + "; режим: "
                    + (mode == CaseMode::Depend ? "Depend" : "NotDepend")
                    + "; эксперименты пропущены: uniqueKeys == 0");
                continue;
            }

            const SearchQueries queries = MakeSearchQueries(array, settings.queriesPerGroup, settings.seed); // Общие запросы для всех методов
            const HashIndex dictionary = BuildIndex(dataset.pagination.wordPages, uniqueKeys, mode, HashIndexTag{}); // Готовая хеш-таблица вне замеров
            std::optional<ListIndex> list;
            if(settings.series == BenchmarkSeries::All || settings.series == BenchmarkSeries::SortedList) {
                list.emplace(BuildIndex(dataset.pagination.wordPages, mode, ListIndexTag{}));
            }
            std::optional<BSTIndex> bst;
            if(settings.series == BenchmarkSeries::All || settings.series == BenchmarkSeries::BSTDictionary) {
                bst.emplace(BuildIndex(dataset.pagination.wordPages, mode, BSTIndexTag{}));
            }
            std::optional<AVLIndex> avl; // Готовый TreeDictionary на AVL вне замеров
            if(settings.series == BenchmarkSeries::All || settings.series == BenchmarkSeries::AVLDictionary) {
                avl.emplace(BuildIndex(dataset.pagination.wordPages, mode, AVLIndexTag{}));
            }
            VerifySearchResults(array, dictionary, queries.mixedKeys, dataset.fileName, mode,
                                list ? &*list : nullptr, bst ? &*bst : nullptr, avl ? &*avl : nullptr);

            struct QueryGroup {
                const char* name;
                const DynamicArray<std::string>& keys;
            };
            const std::array<QueryGroup, 3> groups{{
                {"existedKeys", queries.existedKeys},
                {"missedKeys", queries.missedKeys},
                {"mixedKeys", queries.mixedKeys}
            }};

            for(const auto& operation : operations) {
                if(settings.series != BenchmarkSeries::All && settings.series != operation.series) continue;

                const bool isSearch = operation.searchMethod != nullptr;
                const bool isHash = operation.series == BenchmarkSeries::HashDictionary;
                const bool isList = operation.series == BenchmarkSeries::SortedList;
                const bool isBST = operation.series == BenchmarkSeries::BSTDictionary;
                const bool isAVL = operation.series == BenchmarkSeries::AVLDictionary; // Эксперимент словаря на AVL
                const std::size_t groupCount = isSearch ? groups.size() : 1;
                for(std::size_t groupIndex = 0; groupIndex < groupCount; ++groupIndex) {
                    const auto& group = groups[groupIndex];
                    BenchmarkResult result;
                    result.experiment.fileName = dataset.fileName;
                    result.experiment.characterCount = dataset.characterCount;
                    result.experiment.wordCount = dataset.wordCount;
                    result.experiment.uniqueKeys = uniqueKeys;
                    result.experiment.pageSize = settings.pageSize;
                    result.experiment.unit = settings.unit;
                    result.experiment.structure = operation.structure;
                    result.experiment.mode = mode;
                    result.experiment.bucketCount = isHash ? uniqueKeys : 0;
                    result.experiment.operation = isSearch ? "Search" : "Build";
                    result.experiment.seed = settings.seed;
                    if(isSearch) {
                        result.experiment.searchMethod = operation.searchMethod;
                        result.experiment.queryGroup = group.name;
                        result.experiment.queryCount = group.keys.GetLength();
                    }

                    result.times.Resize(settings.MeasurementCount);
                    for(int measurement = 0; measurement < settings.MeasurementCount; ++measurement) {
                        if(isSearch) {
                            if(isHash) result.times[measurement] = MeasureSearch(dictionary, group.keys);
                            else if(isList) result.times[measurement] = MeasureSearch(*list, group.keys);
                            else if(isBST) result.times[measurement] = MeasureSearch(*bst, group.keys);
                            else if(isAVL) result.times[measurement] = MeasureSearch(*avl, group.keys);
                            else result.times[measurement] = MeasureSearch(array, group.keys, operation.searchMode);
                        } else {
                            if(isHash) result.times[measurement] = MeasureBuild(dataset.pagination.wordPages, uniqueKeys, mode);
                            else if(isList) result.times[measurement] = MeasureBuild(dataset.pagination.wordPages, mode, ListIndexTag{});
                            else if(isBST) result.times[measurement] = MeasureBuild(dataset.pagination.wordPages, mode, BSTIndexTag{});
                            else if(isAVL) result.times[measurement] = MeasureBuild(dataset.pagination.wordPages, mode, AVLIndexTag{});
                            else result.times[measurement] = MeasureBuild(dataset.pagination.wordPages, mode);
                        }
                    }

                    result.statistics = CalculateStatistics(result.times);
                    SaveBenchmarksCSV(runDirectory, result.experiment, result.times);
                    benchmarkResults.experiments.Append(result);
                }
            }
        }
    }
}


#endif /* INDEX_BENCHMARKS_CPP */
