#include "../../headers/Benchmarks/TreeBenchmarks.hpp"
#include "../../headers/Exceptions.hpp"
#include "../../headers/Benchmarks/IndexBenchmarks.hpp"
#include "../../headers/Trees/AvlTree.hpp"
#include "../../headers/Trees/BinarySearchTree.hpp"

#include <chrono>
#include <random>
#include <stdexcept>
#include <utility>

/* Перемешивает ключи для массива */
static void ShuffleTreeKeys(DynamicArray<int>& keys, std::mt19937& generator) {
    for(int i = keys.GetLength() - 1; i > 0; --i) {
        std::uniform_int_distribution<int> swapIndex(0, i);
        std::swap(keys[i], keys[swapIndex(generator)]);
    }
}

/* Добавляет строку со статистикой одной операции */
static void AppendTreeBenchmarkResult(DynamicArray<TreeBenchmarkResult>& results, int nodeCount,
                                      TreeBenchmarkType treeType, TreeBenchmarkOperation operation,
                                      const DynamicArray<double>& times) {
    const BenchmarkStatistics statistics = CalculateStatistics(times);
    results.Append({nodeCount, treeType, operation, times.GetLength(),
                    statistics.meanMilliseconds, statistics.medianMilliseconds});
}

/* Измеряет построение, поиск и удаление для выбранного дерева */
template <class Tree>
static void MeasureTree(const DynamicArray<int>& insertionKeys, const DynamicArray<int>& searchAndRemoveKeys,
                        int measurementCount, TreeBenchmarkType treeType, DynamicArray<TreeBenchmarkResult>& results) {
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::duration<double, std::milli>;

    const int nodeCount = insertionKeys.GetLength();
    DynamicArray<double> buildTimes(measurementCount);
    DynamicArray<double> searchTimes(measurementCount);
    DynamicArray<double> removeTimes(measurementCount);

    for(int repeat = 0; repeat < measurementCount; ++repeat) {
        Tree tree;

        const auto buildStart = Clock::now();
        for(int i = 0; i < nodeCount; ++i) tree.Insert(insertionKeys[i]);
        const auto buildEnd = Clock::now();
        if(tree.GetCount() != nodeCount) throw std::runtime_error("RunTreeBenchmarks - Incorrect node count after insertion");

        const Tree& searchableTree = tree;
        int foundCount = 0;
        const auto searchStart = Clock::now();
        for(int i = 0; i < nodeCount; ++i) {
            foundCount += searchableTree.Find(searchAndRemoveKeys[i]) != nullptr;
        }
        const auto searchEnd = Clock::now();
        if(foundCount != nodeCount) throw std::runtime_error("RunTreeBenchmarks - Search did not find all keys");

        const auto removeStart = Clock::now();
        for(int i = 0; i < nodeCount; ++i) tree.Remove(searchAndRemoveKeys[i]);
        const auto removeEnd = Clock::now();
        if(tree.GetCount() != 0) throw std::runtime_error("RunTreeBenchmarks - Tree is not empty after removal");

        buildTimes[repeat] = Milliseconds(buildEnd - buildStart).count();
        searchTimes[repeat] = Milliseconds(searchEnd - searchStart).count();
        removeTimes[repeat] = Milliseconds(removeEnd - removeStart).count();
    }

    AppendTreeBenchmarkResult(results, nodeCount, treeType, TreeBenchmarkOperation::Build, buildTimes);
    AppendTreeBenchmarkResult(results, nodeCount, treeType, TreeBenchmarkOperation::Search, searchTimes);
    AppendTreeBenchmarkResult(results, nodeCount, treeType, TreeBenchmarkOperation::Remove, removeTimes);
}

/* Готовит общие ключи для BST и AVL и возвращает результаты замеров */
DynamicArray<TreeBenchmarkResult> RunTreeBenchmarks(const TreeBenchmarkSettings& settings) {
    if(settings.MeasurementCount < 1) throw SizeIsIncorrect("RunTreeBenchmarks - Measurement count must be at least 1");

    DynamicArray<TreeBenchmarkResult> results;
    std::mt19937 generator; // Начальное состояние генератора одинаково для каждого запуска
    for(int i = 0; i < settings.sizes.GetLength(); ++i) {
        const int nodeCount = settings.sizes[i];
        if(nodeCount < 0) throw SizeIsIncorrect("RunTreeBenchmarks - Tree size must be nonnegative");

        DynamicArray<int> insertionKeys(nodeCount);
        for(int key = 0; key < nodeCount; ++key) insertionKeys[key] = key;
        DynamicArray<int> searchAndRemoveKeys(insertionKeys);
        ShuffleTreeKeys(insertionKeys, generator);
        ShuffleTreeKeys(searchAndRemoveKeys, generator);

        MeasureTree<BinarySearchTree<int>>(insertionKeys, searchAndRemoveKeys, settings.MeasurementCount,
                                           TreeBenchmarkType::BST, results);
        MeasureTree<AvlTree<int>>(insertionKeys, searchAndRemoveKeys, settings.MeasurementCount,
                                  TreeBenchmarkType::AVL, results);
    }
    return results;
}
