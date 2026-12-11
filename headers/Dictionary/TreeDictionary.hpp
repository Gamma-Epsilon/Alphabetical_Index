#ifndef TREE_DICTIONARY_HPP
#define TREE_DICTIONARY_HPP

#include "IDictionary.hpp"

/* AVL-словарь и BST-словарь */
template <class K, class V, class Tree>
class TreeDictionary : public IDictionary<K, V> {
private:
    Tree data;

public:
    /* Создание объекта */
    TreeDictionary() = default;

    /* Копирование */
    TreeDictionary(const TreeDictionary& other) = default;
    TreeDictionary& operator=(const TreeDictionary& other) = default;

    /* Перемещение */
    TreeDictionary(TreeDictionary&& other) = default;
    TreeDictionary& operator=(TreeDictionary&& other) = default;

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

#include "../../sources/Dictionary/TreeDictionary.tpp"

#endif /* TREE_DICTIONARY_HPP */
