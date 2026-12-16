#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "BinarySearchTree.hpp"

template <class T>
class AvlTree : public IBinaryTree<T> {
private:
    struct Node : IBinaryTree<T>::INode {
        UniquePtr<Node> left; 
        UniquePtr<Node> right;

        int height = 1;

        Node(const T& item);
        Node(const Node& other);
    };

    /* Высота и баланс узла */
    int  GetHeight(const Node* node) const;
    void UpdateHeight(Node& node);
    int  GetBalance(const Node& node) const;

    /* Повороты поддерева */
    void RotateLeft(UniquePtr<Node>& node);
    void RotateRight(UniquePtr<Node>& node);

    /* Балансировка после изменения поддерева */
    void Rebalance(UniquePtr<Node>& node) override;

public:
    /* Конструкторы */
    AvlTree() = default;
    AvlTree(const T& item);
    AvlTree(const ISequence<T>& items);

    /* Копирование */
    AvlTree(const AvlTree<T>& other)               = default;
    AvlTree<T>& operator=(const AvlTree<T>& other) = default;

    /* Перемещение */
    AvlTree(AvlTree<T>&& other)               noexcept = default;
    AvlTree<T>& operator=(AvlTree<T>&& other) noexcept = default;

    /* Извлечение поддерева */
    UniquePtr<IBinaryTree<T>> ExtractSubtree(const T& item) const override;
};

#include "../../sources/Trees/AvlTree.tpp"

#endif /* AVL_TREE_HPP */