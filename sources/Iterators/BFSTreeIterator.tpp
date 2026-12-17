#ifndef BFS_TREE_ITERATOR_TPP
#define BFS_TREE_ITERATOR_TPP

#include "../../headers/Iterators/BFSTreeIterator.hpp"
#include "../../headers/Exceptions.hpp"


/* Конструктор помещает корень непустого дерева в очередь */
template <class T>
BFSTreeIterator<T>::BFSTreeIterator(const typename IBinaryTree<T>::INode* root) {
    if(root) queue.Append(root);
}


/* Проверка наличия следующего узла */
template <class T>
bool BFSTreeIterator<T>::HasNext() const {
    return queue.GetLength() > 0;
}


/* Выдача следующего узла и добавление его потомков в очередь */
template <class T>
const T& BFSTreeIterator<T>::Next() {
    if(!HasNext()) throw IteratorDoesNotHaveNext("BFSTreeIterator - no next element");

    const typename IBinaryTree<T>::INode* node = queue.GetFirst();
    queue.RemoveAt(0);

    /* Добавляем потомков слева направо */
    if(node->GetLeft())  queue.Append(node->GetLeft());
    if(node->GetRight()) queue.Append(node->GetRight());
    return node->GetItem();
}

#endif /* BFS_TREE_ITERATOR_TPP */
