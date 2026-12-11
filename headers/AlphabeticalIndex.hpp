#ifndef ALPHABETICAL_INDEX_HPP
#define ALPHABETICAL_INDEX_HPP 

#include <cstddef>
#include <string> 

#include "BaseSequences/DynamicArray.hpp"
#include "BaseSequences/ISequence.hpp"

#include "ComplexSequences/SortedArray.hpp"
#include "ComplexSequences/SortedList.hpp"

#include "Dictionary/TreeDictionary.hpp"
#include "Trees/BinarySearchTree.hpp"
#include "Trees/AvlTree.hpp"
#include "Dictionary/HashDictionary.hpp"

#include "KeyValue.hpp"
#include "Exceptions.hpp"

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

/* Для возможности разбиения по кол-ву символов или слов */
enum class PageUnit {
    Words, 
    Characters
};

/* Для возможности поиска с учетом и без учета регистра */
enum class CaseMode {
    Depend, 
    NotDepend
};

/* Возвращаемое значение SplitIntoPages */
struct PaginationResult {
    DynamicArray<DynamicArray<std::string>> pages;                     // Страницы
    DynamicArray<KeyValue<std::string, DynamicArray<int>>> wordPages; // Слова на каких страницах
};

/* pageSize - стандартная вместимость страницы в словах или символах */

/* Лимит символов на странице в зависимости от правил */
int GetPageLimit(int pageNumber, int pageSize);

/* Приведение слова к нижнему регистру и удаление символов по краям */
std::string NormalizeWord(const std::string& word, CaseMode mode = CaseMode::NotDepend);

/* Приведение слов к нижнему регистру */
std::string Lower(const std::string& word);

/* Разбиение по страницам */
PaginationResult SplitIntoPages(const std::string& text, int pageSize, PageUnit unit);

/* Подсчет размера слова */
int CountChars(const std::string& word);

/* Получение символа слова */
std::string GetSymbol(const std::string& word, size_t& bytePosition);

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

#endif /* ALPHABETICAL_INDEX_HPP */
