#ifndef BENCHMARKS_CPP
#define BENCHMARKS_CPP

#include <chrono>
#include <filesystem> // Для обхода папки с .txt
#include <fstream>    // Для чтения файлов  .txt
#include <random>
#include <string>

#include "../headers/Benchmarks.hpp"
#include "../headers/AlphabeticalIndex.hpp"


using WordPages = DynamicArray<KeyValue<std::string, DynamicArray<int>>>;

struct BenchmarkDataset {
    std::string fileName;
    int characterCount;
    PaginationResult pagination;
    DynamicArray<std::string> uniqueKeys;
};

/* Читает текст из файла, разбивает его на страницы и собирает уникальные ключи */
static BenchmarkDataset LoadBenchmarkDataset(const std::filesystem::path& filePath, int pageSize, PageUnit unit, CaseMode mode, BenchmarkDataset& dataset) {

}

/* Создаёт общий набор запросов из существующих и отсутствующих ключей */
static void MakeSearchQueries(const DynamicArray<std::string>& uniqueKeys, int queryCount, unsigned int seed, DynamicArray<std::string>& queries) {

}

/* Проверяет, что оба указателя возвращают одинаковые страницы для каждого запроса */
static void VerifySearchResults(const ArrayIndex& array, const HashIndex& dictionary, const DynamicArray<std::string>& queries) {

}

/* Измеряет время одного построения указателя на отсортированном массиве */
static void MeasureArrayBuild(const WordPages& wordPages, CaseMode mode, double& milliseconds) {

}

/* Измеряет время одного построения указателя на хеш-таблице */
static void MeasureHashBuild(const WordPages& wordPages, int bucketCount, CaseMode mode, double& milliseconds) {

}

/* Измеряет время поиска всех запросов в готовом указателе на массиве */
static void MeasureSearch(const ArrayIndex& array, const DynamicArray<std::string>& queries, double& milliseconds) {

}

/* Измеряет время поиска всех запросов в готовом указателе на хеш-таблице */
static void MeasureSearch(const HashIndex& dictionary, const DynamicArray<std::string>& queries, double& milliseconds) {

}

/* Запускает проверки и замеры для всех входных файлов */
void RunBenchmarks() {
    
}

/* Сохраняет результаты замеров в CSV */
void SaveBenchmarksCSV() {

}


#endif /* BENCHMARKS_CPP */