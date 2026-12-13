#ifndef TREE_BENCHMARKS_HPP
#define TREE_BENCHMARKS_HPP

#include "../BaseSequences/DynamicArray.hpp"

enum class TreeBenchmarkType {
    BST,
    AVL
};

enum class TreeBenchmarkOperation {
    Build,
    Search,
    Remove
};

struct TreeBenchmarkSettings {
    DynamicArray<int> sizes; // Выбранные размеры деревьев
    int MeasurementCount;    // Число повторов для каждого размера и дерева
};

struct TreeBenchmarkResult {
    int nodeCount;
    TreeBenchmarkType treeType;
    TreeBenchmarkOperation operation;
    int MeasurementCount;
    double meanMilliseconds;   // Среднее время полного замера
    double medianMilliseconds; // Медианное время полного замера
};

/* Возвращает результаты замеров BST и AVL по выбранным размерам */
DynamicArray<TreeBenchmarkResult> RunTreeBenchmarks(const TreeBenchmarkSettings& settings);

#endif /* TREE_BENCHMARKS_HPP */
