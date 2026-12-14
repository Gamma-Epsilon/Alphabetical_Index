#ifndef BUILD_INDEX_CPP
#define BUILD_INDEX_CPP

#include "../../headers/Index/BuildIndex.hpp"

/* Собирает ключи и их страницы в отсортированном указателе */
template <class Index>
static Index BuildSortedIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages, CaseMode mode) {
    Index sorted;
    auto iterator = wordPages.GetIterator();

    while(iterator->HasNext()) {
        const auto& entry = iterator->Next();
        KeyValue<std::string, DynamicArray<int>> word;
        word.key = NormalizeWord(entry.key, mode);

        if(word.key.empty()) continue;

        int index = sorted.Index(word);

        // Слово встретилось впервые. Добавляем сразу все его страницы
        if(index == -1) {
            word.value = entry.value;
            sorted.Add(word);
            continue;
        }

        // Слово уже есть. Дополняем список страниц в существующей записи
        DynamicArray<int>& pageNumbers = sorted[index].value;

        for(int j = 0; j < entry.value.GetLength(); ++j) {
            int pageNumber = entry.value[j];
    
            if(pageNumbers.GetLast() != pageNumber) pageNumbers.Append(pageNumber);
        }
    }

    return sorted;
}


/* Собирает страницы нормализованных слов в словарном указателе */
template <class Dictionary>
static void FillDictionaryIndex(Dictionary& dictionary,
                                const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages, CaseMode mode) {
    auto iterator = wordPages.GetIterator();

    while(iterator->HasNext()) {
        const auto& entry = iterator->Next();
        std::string word = NormalizeWord(entry.key, mode);
        if(word.empty()) continue;

        // Слово встретилось впервые. Добавляем сразу все его страницы
        if(!dictionary.ContainsKey(word)) {
            dictionary.Add(word, entry.value);
            continue;
        }

        // Слово уже есть. Дополняем список страниц по его ключу
        DynamicArray<int>& pageNumbers = dictionary.Get(word);

        for(int j = 0; j < entry.value.GetLength(); ++j) {
            int pageNumber = entry.value[j];
            
            if(pageNumbers.GetLast() != pageNumber) pageNumbers.Append(pageNumber);
        }
    }
}


/* Создание указателя на основе массива */
ArrayIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                      CaseMode mode, ArrayIndexTag) {
    return BuildSortedIndex<ArrayIndex>(wordPages, mode);
}

/* Создание указателя на основе отсортированного списка */
ListIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                     CaseMode mode, ListIndexTag) {
    return BuildSortedIndex<ListIndex>(wordPages, mode);
}

/* Создание указателя на основе хеш-таблицы */
HashIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                     int bucketCount, CaseMode mode, HashIndexTag) {
    HashIndex dictionary(bucketCount);
    FillDictionaryIndex(dictionary, wordPages, mode);
    return dictionary;
}

/* Создание указателя на основе BST-словаря */
BSTIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                    CaseMode mode, BSTIndexTag) {
    BSTIndex dictionary;
    FillDictionaryIndex(dictionary, wordPages, mode);
    return dictionary;
}

/* Создание указателя на основе AVL-словаря */
AVLIndex BuildIndex(const ISequence<KeyValue<std::string, DynamicArray<int>>>& wordPages,
                    CaseMode mode, AVLIndexTag) {
    AVLIndex dictionary;
    FillDictionaryIndex(dictionary, wordPages, mode);
    return dictionary;
}

#endif /* BUILD_INDEX_CPP */
