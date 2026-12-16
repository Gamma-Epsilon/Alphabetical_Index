#ifndef BFS_TREE_ITERATOR_TPP
#define BFS_TREE_ITERATOR_TPP

#include "../../headers/Iterators/BFSTreeIterator.hpp"
#include "../../headers/Exceptions.hpp"


/* Конструктор помещает корень непустого дерева в очередь */
template <class T, class Node>
BFSTreeIterator<T, Node>::BFSTreeIterator(const BinarySearchTree<T>& source) {
    if(source.root) queue.Append(source.root.get());
}


/* Проверка наличия следующего узла */
template <class T, class Node>
bool BFSTreeIterator<T, Node>::HasNext() const {
    return queue.GetLength() > 0;
}


/* Выдача следующего узла и добавление его потомков в очередь */
template <class T, class Node>
const T& BFSTreeIterator<T, Node>::Next() {
    if(!HasNext()) throw IteratorDoesNotHaveNext("BFSTreeIterator - no next element");

    const Node* node = queue.GetFirst();
    queue.RemoveAt(0);

    /* Добавляем потомков слева направо */
    if(node->left)  queue.Append(node->left.get());
    if(node->right) queue.Append(node->right.get());
    return node->item;
}

#endif /* BFS_TREE_ITERATOR_TPP */
