#ifndef I_BINARY_TREE_HPP
#define I_BINARY_TREE_HPP

#include "../Iterators/Iterator.hpp"
#include "../Pointers/UniquePtr.hpp"

template <class T> 
class IBinaryTree : {
public:

    virtual ~IBinaryTree() = default; 

    /* Операции */
    virtual bool Insert(const T& item) = 0;   // false, если элемент уже есть
    virtual bool Remove(const T& item) = 0;   // false, если элемента уже нет

    virtual const T* Find(const T& item) const = 0;

    virtual int GetCount() const = 0; 

    /* Итератор */
    virtual UniquePtr<Iterator<T>> GetIterator() const = 0;
    
};

#endif /* I_BINARY_TREE_HPP */
