#ifndef BST_DICTIONARY_HPP
#define BST_DICTIONARY_HPP

#include "IDictionary.hpp"
#include "../Trees/BinarySearchTree.hpp"

template <class K, class V>
class BSTDictionary : public IDictionary<K, V> {
private:
    BinarySearchTree<KeyValue<K, V>> data;

public:
    /* Создание объекта */
    BSTDictionary() = default;

    /* Копирование */
    BSTDictionary(const BSTDictionary<K, V>& other)                  = default;
    BSTDictionary<K, V>& operator=(const BSTDictionary<K, V>& other) = default;

    /* Перемещение */
    BSTDictionary(BSTDictionary<K, V>&& other)                  noexcept = default;
    BSTDictionary<K, V>& operator=(BSTDictionary<K, V>&& other) noexcept = default;

    /* Итератор */
    UniquePtr<Iterator<KeyValue<K, V>>> GetIterator() const override;

    /* Операции */
    V& Get(const K& key) override;
    const V& Get(const K& key) const override;

    int GetCount() const override;
    bool ContainsKey(const K& key) const override;

    void Add(const K& key, const V& value) override;
    void Remove(const K& key) override;
};

#include "../../sources/Dictionary/BSTDictionary.tpp"

#endif /* BST_DICTIONARY_HPP */