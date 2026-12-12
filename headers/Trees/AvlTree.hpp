#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "BinarySearchTree.hpp"

template <class T>
class AvlTree : public BinarySearchTree<T> {
private:
    using Node = typename BinarySearchTree<T>::Node;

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
    explicit AvlTree(const T& item);
    explicit AvlTree(const ISequence<T>& items);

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