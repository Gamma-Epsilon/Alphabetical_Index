#ifndef TREE_DICTIONARY_TPP
#define TREE_DICTIONARY_TPP

#include "../../headers/Dictionary/TreeDictionary.hpp"
#include "../../headers/Trees/IBinaryTree.hpp"
#include "../../headers/Exceptions.hpp"

/* Получение значения с возможностью изменения */
template <class K, class V, class Tree>
V& TreeDictionary<K, V, Tree>::Get(const K& key) {
    KeyValue<K, V>* entry = data.Find({key, V{}});
    if(entry == nullptr) throw KeyDoesNotExist("TreeDictionary::Get - key is absent");

    return entry->value;
}

/* Чтение значения */
template <class K, class V, class Tree>
const V& TreeDictionary<K, V, Tree>::Get(const K& key) const {
    const KeyValue<K, V>* entry = data.Find({key, V{}});
    if(entry == nullptr) throw KeyDoesNotExist("TreeDictionary::Get - key is absent");

    return entry->value;
}

/* Количество записей */
template <class K, class V, class Tree>
int TreeDictionary<K, V, Tree>::GetCount() const {
    return data.GetCount();
}

/* Проверка наличия ключа */
template <class K, class V, class Tree>
bool TreeDictionary<K, V, Tree>::ContainsKey(const K& key) const {
    return data.Find({key, V{}}) != nullptr;
}

/* Добавление записи */
template <class K, class V, class Tree>
void TreeDictionary<K, V, Tree>::Add(const K& key, const V& value) {
    if(!data.Insert({key, value})) throw KeyAlreadyExists("TreeDictionary::Add - key already exists");
}

/* Удаление записи */
template <class K, class V, class Tree>
void TreeDictionary<K, V, Tree>::Remove(const K& key) {
    if(!data.Remove({key, V{}})) throw KeyDoesNotExist("TreeDictionary::Remove - key is absent");
}

/* Обход записей по возрастанию ключей */
template <class K, class V, class Tree>
UniquePtr<Iterator<KeyValue<K, V>>> TreeDictionary<K, V, Tree>::GetIterator() const {
    return data.GetIterator(TraversalOrder::LeftRootRight);
}

#endif /* TREE_DICTIONARY_TPP */
