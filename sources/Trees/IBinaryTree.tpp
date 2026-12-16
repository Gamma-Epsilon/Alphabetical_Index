#ifndef I_BINARY_TREE_TPP
#define I_BINARY_TREE_TPP

#include "../../headers/Trees/IBinaryTree.hpp"


template <class T> 
IBinaryTree<T>::INode::INode(const T& item) : item(item) {}

template <class T>
IBinaryTree<T>::INode::~INode() = default;


#endif /* I_BINARY_TREE_TPP */