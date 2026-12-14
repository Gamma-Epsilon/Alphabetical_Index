#ifndef BUILD_INDEX_HPP
#define BUILD_INDEX_HPP

#include "TextPreparation.hpp"
#include "../BaseSequences/ISequence.hpp"
#include "../ComplexSequences/SortedArray.hpp"
#include "../ComplexSequences/SortedList.hpp"
#include "../Dictionary/HashDictionary.hpp"
#include "../Dictionary/TreeDictionary.hpp"
#include "../Trees/BinarySearchTree.hpp"
#include "../Trees/AvlTree.hpp"

using ArrayIndex = SortedArray<KeyValue<std::string, DynamicArray<int>>>;
using ListIndex  = SortedList<KeyValue<std::string, DynamicArray<int>>>;
using HashIndex  = HashDictionary<std::string, DynamicArray<int>>;
using BSTIndex   = TreeDictionary<std::string, DynamicArray<int>, BinarySearchTree<KeyValue<std::string, DynamicArray<int>>>>;
using AVLIndex   = TreeDictionary<std::string, DynamicArray<int>, AvlTree<KeyValue<std::string, DynamicArray<int>>>>;


struct ArrayIndexTag {};
struct ListIndexTag  {};
struct HashIndexTag  {};
struct BSTIndexTag   {};
struct AVLIndexTag   {};

/* Создание указателя на основе массива */
ArrayIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                      CaseMode mode, ArrayIndexTag);

/* Создание указателя на основе хеш-таблицы */
HashIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                     int bucketCount, CaseMode mode, HashIndexTag);

/* Создание указателя на основе BST-словаря */
BSTIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                    CaseMode mode, BSTIndexTag);

/* Создание указателя на основе AVL-словаря */
AVLIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                    CaseMode mode, AVLIndexTag);

/* Создание указателя на основе отсортированного списка */
ListIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                     CaseMode mode, ListIndexTag);

#endif /* BUILD_INDEX_HPP */
