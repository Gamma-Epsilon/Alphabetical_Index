#ifndef CORRECTNESS_TESTS_HPP
#define CORRECTNESS_TESTS_HPP


#include "BaseSequences/DynamicArray.hpp"
#include "BaseSequences/LinkedList.hpp"

#include "Iterators/ArrayIterator.hpp"
#include "Iterators/ListIterator.hpp"
#include "Iterators/HashIterator.hpp"

#include "Pointers/UniquePtr.hpp"
#include "Pointers/SharedPtr.hpp"

#include "KeyValue.hpp"

#include "ComplexSequences/SortedArray.hpp"
#include "ComplexSequences/SortedList.hpp"

#include "Dictionary/HashDictionary.hpp"
#include "Dictionary/BSTDictionary.hpp"
#include "Dictionary/AVLDictionary.hpp"

#include "AlphabeticalIndex.hpp"

#include "Trees/BinarySearchTree.hpp"
#include "Trees/AvlTree.hpp"


/* Базовые структуры  */
void DynamicArrayTest(); 
void LinkedListTest(); 

/* Умные указатели */
void UniquePtrTest(); 
void SharedPtrTest(); 

/* Итераторы на структуры */
void ArrayIteratorTest(); 
void ListIteratorTest(); 
void HashIteratorTest();
void TreeIteratorTest();

/* Структура ключ-значение */
void KeyValueTest();

/* Отсортированный массив */
void SortedArrayTest();

/* Осортированный список */
void SortedListTest();

/* Hash-словарь */
void HashDictionaryTest();

/* BST-словарь */
void BSTDictionaryTest();

/* AVL-словарь */
void AVLDictionaryTest(); // None

/* Алфавитный указатель */
void AlphabeticalIndexTest();
void ArrayIndexTest();
void ListIndexTest();
void HashIndexTest();
void BSTIndexTest();
void AVLIndexTest();   // None

void NormalizeWordTest();

/* Тесты деревьев */
void BSTTest();
void AVLTest();        // None

/* Запуск всех тестов */
int RunAllCorrectnessTests();


#endif /* CORRECTNESS_TESTS_HPP */