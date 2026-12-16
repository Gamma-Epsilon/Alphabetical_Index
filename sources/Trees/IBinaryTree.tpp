#ifndef I_BINARY_TREE_TPP
#define I_BINARY_TREE_TPP

#include "../../headers/Trees/IBinaryTree.hpp"


/* Создание узла без потомков */
template <class T> 
template <class NodeType>   // Относится к вложенной структуре
IBinaryTree<T>::BaseNode<NodeType>::BaseNode(const T& item) : item(item) {}

/* Рекурсивное копирование узла и его потомков */
template <class T> 
template <class NodeType>   
IBinaryTree<T>::BaseNode<NodeType>::BaseNode(const BaseNode& other) 
    : item(other.item), 
    left(other.left ? new NodeType(*other.left) : nullptr), 
    right(other.right ? new NodeType(*other.right) : nullptr) {}


#endif /* I_BINARY_TREE_TPP */


/* 
AvlTree<int> tree;
tree.Insert(10);

T        = int 
NodeType = AvlTree<int>::Node 
item     = int 
left     = UniquePtr<AvlTree<int>::Node>
right    = UniquePtr<AvlTree<int>::Node>

*/