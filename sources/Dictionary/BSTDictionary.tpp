#ifndef BST_DICTIONARY_TPP
#define BST_DICTIONARY_TPP

#include "../../headers/Dictionary/BSTDictionary.hpp"
#include "../../headers/Exceptions.hpp"

/* Операции */
template <class K, class V>
int BSTDictionary<K, V>::GetCount() const {
    return data.GetCount();
}

template <class K, class V>
V& BSTDictionary<K, V>::Get(const K& key) {
    KeyValue<K, V>* entry = data.Find({key, V{}});  // V{} - дополнительно нулевое значение, чтобы вызов был корректным. T = KeyValue => {key, V{}} - это структура KeyValue
    if(entry == nullptr) throw KeyDoesNotExist("BSTDictionary::Get - key is absent");

    return entry->value;
}

template <class K, class V>
const V& BSTDictionary<K, V>::Get(const K& key) const {
    const KeyValue<K, V>* entry = data.Find({key, V{}});
    if(entry == nullptr) throw KeyDoesNotExist("BSTDictionary::Get - key is absent");

    return entry->value;
}

template <class K, class V>
bool BSTDictionary<K, V>::ContainsKey(const K& key) const {
    return data.Find({key, V{}}) != nullptr;
}

template <class K, class V>
void BSTDictionary<K, V>::Add(const K& key, const V& value) {
    if(!data.Insert({key, value})) throw KeyAlreadyExists("BSTDictionary::Add - key already exists");
}

template <class K, class V>
void BSTDictionary<K, V>::Remove(const K& key) {
    if(!data.Remove({key, V{}})) throw KeyDoesNotExist("BSTDictionary::Remove - key is absent");
}


/* Обход записей по возрастанию ключей */
template <class K, class V>
UniquePtr<Iterator<KeyValue<K, V>>> BSTDictionary<K, V>::GetIterator() const {
    return data.GetIterator(TraversalOrder::LeftRootRight);
}


#endif /* BST_DICTIONARY_TPP */