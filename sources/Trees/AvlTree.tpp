#ifndef AVL_TREE_TPP
#define AVL_TREE_TPP

#include <algorithm> // Для std::max (высота узла)
#include <utility>   // Для std::move

#include "../../headers/Trees/AvlTree.hpp"

/* Создание дерева с одним узлом */
template <class T> 
AvlTree<T>::AvlTree(const T& item) : BinarySearchTree<T>(item) {} // Базовый подобъект

/* Построение дерева с балансировкой после каждой вставки */
template <class T> 
AvlTree<T>::AvlTree(const ISequence<T>& items) {
    UniquePtr<Iterator<T>> iterator = items.GetIterator(); 

    while(iterator->HasNext()) {
        this->Insert(iterator->Next());
    }
}

/* Операции */
template <class T> 
int AvlTree<T>::GetHeight(const Node* node) const {
    return node == nullptr ? 0 : node->height;
}

/* Пересчет высоты по высотам потомков */
template <class T> 
void AvlTree<T>::UpdateHeight(Node& node) {
    node.height = 1 + std::max(GetHeight(node.left.get()), GetHeight(node.right.get()));
}

/* Баланс-фактор */
template <class T> 
int AvlTree<T>::GetBalance(const Node& node) const {
    return GetHeight(node.left.get()) - GetHeight(node.right.get());
}

/* Подъем правого потомка на место корня поддерева (левый поворот) */
template <class T> 
void AvlTree<T>::RotateLeft(UniquePtr<Node>& node) {
    UniquePtr<Node> newRoot = std::move(node->right);

    node->right = std::move(newRoot->left);
    UpdateHeight(*node);

    newRoot->left = std::move(node); 
    UpdateHeight(*newRoot);

    node = std::move(newRoot);
}

/* Подъем левого потомка на место корня поддерева (правый поворот) */
template <class T> 
void AvlTree<T>::RotateRight(UniquePtr<Node>& node) {
    UniquePtr<Node> newRoot = std::move(node->left);

    node->left = std::move(newRoot->right);
    UpdateHeight(*node);

    newRoot->right = std::move(node);
    UpdateHeight(*newRoot);

    node = std::move(newRoot);
}

/* Восстановление баланса */
template <class T> 
void AvlTree<T>::Rebalance(UniquePtr<Node>& node) {
    UpdateHeight(*node); 
    int balanceFactor = GetBalance(*node); 

    if(balanceFactor > 1) {
        
        /* Сначала выпрямляем изгиб левой ветки, если он есть */
        if(GetBalance(*node->left) < 0) RotateLeft(node->left);
        RotateRight(node);
    }else if(balanceFactor < -1) {

        /* Сначала выпрялем изгиб правой ветки, если он есть */
        if(GetBalance(*node->right) > 0) RotateRight(node->right);
        RotateLeft(node);
    }
}

/* Возвращает копию поддерева AVL */
template <class T>
UniquePtr<IBinaryTree<T>> AvlTree<T>::ExtractSubtree(const T& item) const {
    UniquePtr<AvlTree<T>> result(new AvlTree<T>());
    this->CopySubtreeTo(item, *result);
    return UniquePtr<IBinaryTree<T>>(result.release());
}

#endif /* AVL_TREE_TPP */
