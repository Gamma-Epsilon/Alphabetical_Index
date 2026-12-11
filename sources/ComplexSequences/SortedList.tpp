#ifndef SORTED_LIST_TPP
#define SORTED_LIST_TPP

#include "../../headers/ComplexSequences/SortedList.hpp"


/* Создание списка из последовательности */
template <class T>
SortedList<T>::SortedList(const ISequence<T>& items) {
    UniquePtr<Iterator<T>> iterator = items.GetIterator();

    while(iterator->HasNext()) {
        Add(iterator->Next());
    }
}


/* Доступ к существующим элементам */
template <class T>
const T& SortedList<T>::operator[](int index) const {
    return data[index];
}

template <class T>
T& SortedList<T>::operator[](int index) {
    return data[index];
}


/* Операции */
template <class T>
int SortedList<T>::GetLength() const {
    return data.GetLength();
}

template <class T>
int SortedList<T>::Index(const T& item) const {
    UniquePtr<Iterator<T>> iterator = data.GetIterator();
    int index = 0;

    while(iterator->HasNext()) {
        const T& current = iterator->Next();

        if(!(current < item)) return current == item ? index : -1;
        ++index;
    }

    return -1;
}

/* Вставка перед первым элементом, который больше или равен item */
template <class T>
void SortedList<T>::Add(const T& item) {
    UniquePtr<Iterator<T>> iterator = data.GetIterator();
    int index = 0;

    while(iterator->HasNext()) {
        if(!(iterator->Next() < item)) break;
        ++index;
    }

    data.InsertAt(item, index);
}


/* Итератор */
template <class T>
UniquePtr<Iterator<T>> SortedList<T>::GetIterator() const {
    return data.GetIterator();
}

#endif /* SORTED_LIST_TPP */