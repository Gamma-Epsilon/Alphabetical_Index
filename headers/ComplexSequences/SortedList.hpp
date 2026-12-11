#ifndef SORTED_LIST_HPP
#define SORTED_LIST_HPP

#include "ISortedSequence.hpp"
#include "../BaseSequences/LinkedList.hpp"

template <class T>
class SortedList : public ISortedSequence<T> {
private:
    LinkedList<T> data;

public:
    /* Конструкторы */
    SortedList() = default;
    explicit SortedList(const ISequence<T>& items);

    /* Копирование */
    SortedList(const SortedList<T>& other) = default;
    SortedList<T>& operator=(const SortedList<T>& other) = default;

    /* Перемещение */
    SortedList(SortedList<T>&& other) noexcept = default;
    SortedList<T>& operator=(SortedList<T>&& other) noexcept = default;

    /* Доступ к существующим элементам */
    const T& operator[](int index) const override;
    T& operator[](int index) override;

    /* Операции */
    int GetLength() const override;
    int Index(const T& item) const override;
    void Add(const T& item) override;

    /* Итератор */
    UniquePtr<Iterator<T>> GetIterator() const;
};

#include "../../sources/ComplexSequences/SortedList.tpp"

#endif /* SORTED_LIST_HPP */