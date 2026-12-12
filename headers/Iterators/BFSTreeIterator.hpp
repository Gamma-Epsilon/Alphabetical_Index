#ifndef BFS_TREE_ITERATOR_HPP
#define BFS_TREE_ITERATOR_HPP

#include "Iterator.hpp"
#include "../BaseSequences/LinkedList.hpp"
#include "../Trees/BinarySearchTree.hpp"

/* 
В BFS первый узел очереди уже готов к выдаче. 
Next() забирает его, добавляет в конец сначала левого потомка, затем правого и возвращает значение. 
Узлы текущего уровня стоят в очереди перед узлами следующего, поэтому обход идёт по уровням слева направо 
*/


/* BFS обход */
template <class T>
class BFSTreeIterator : public Iterator<T> { // O(n) - обход. Память пропорциональна ширине дерева
private:
    using Node = typename BinarySearchTree<T>::Node;

    /* Очередь узлов, ожидающих выдачи */
    LinkedList<Node*> queue;

public:
    /* Конструктор */
    BFSTreeIterator(const BinarySearchTree<T>& source);

    /* Операции */
    bool HasNext()  const override;
    const T& Next() override;
};


#include "../../sources/Iterators/BFSTreeIterator.tpp"

#endif /* BFS_TREE_ITERATOR_HPP */
