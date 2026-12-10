#ifndef TREE_ITERATOR_HPP
#define TREE_ITERATOR_HPP

#include "Iterator.hpp"
#include "../BaseSequences/DynamicArray.hpp"
#include "../Trees/BinarySearchTree.hpp"


template <class T> 
class TreeIterator : public Iterator<T> {   // O(n) - обход. O(h) - память для BST, O(logn) -  память для AVL (сколько записей хранят на стеке)
private: 


public: 
    /* Конструктор */
    TreeIterator(const BinarySearchTree<T>& source, TraversalOrder order);

    /* Операции */
    bool HasNext()  const override; 
    const T& Next() override; 
};


#include "../../sources/Iterators/TreeIterator.tpp"


#endif /* TREE_ITERATOR_HPP */