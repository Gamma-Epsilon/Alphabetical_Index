#ifndef BFS_TREE_ITERATOR_HPP
#define BFS_TREE_ITERATOR_HPP

#include "Iterator.hpp"
#include "../BaseSequences/LinkedList.hpp"
#include "../Trees/IBinaryTree.hpp"

/* 
В BFS первый узел очереди уже готов к выдаче. 
Next() забирает его, добавляет в конец сначала левого потомка, затем правого и возвращает значение. 
Узлы текущего уровня стоят в очереди перед узлами следующего, поэтому обход идёт по уровням слева направо 
*/


/* BFS обход */
template <class T>
class BFSTreeIterator : public Iterator<T> { // O(n) - обход. Память пропорциональна ширине дерева
private:
    /* Очередь узлов, ожидающих выдачи */
    LinkedList<const typename IBinaryTree<T>::INode*> queue;

public:
    /* Конструктор */
    BFSTreeIterator(const typename IBinaryTree<T>::INode* root);

    /* Операции */
    bool HasNext()  const override;
    const T& Next() override;
};


#include "../../sources/Iterators/BFSTreeIterator.tpp"

#endif /* BFS_TREE_ITERATOR_HPP */
