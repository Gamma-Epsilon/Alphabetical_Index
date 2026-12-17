#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "IBinaryTree.hpp"
#include "../Pointers/UniquePtr.hpp"
#include "../BaseSequences/ISequence.hpp"

template <class T>
class AvlTree : public IBinaryTree<T> {
private:
    struct Node : IBinaryTree<T>::INode {
        T item;

        UniquePtr<Node> left;
        UniquePtr<Node> right;

        int height = 1;

        /* Конструктор */
        Node(const T& item);

        /* Копирование */
        Node(const Node& other);

        /* Получение значения */
        const T& GetItem() const override;

        /* Получение потомков */
        const Node* GetLeft()  const override;
        const Node* GetRight() const override;
    };

    UniquePtr<Node> root;
    int count = 0;

    /* Вспомогательные рекурсивные операции */
    bool InsertNode(UniquePtr<Node>& node, const T& item);
    bool RemoveNode(UniquePtr<Node>& node, const T& item);
    UniquePtr<Node> ExtractMin(UniquePtr<Node>& node);

    Node* FindNode(const T& item) const;

    /* Операции с поддеревом */
    int  CountNodes(const Node* node) const;

    /* Высота и баланс узла */
    int  GetHeight(const Node* node) const;
    void UpdateHeight(Node& node);
    int  GetBalance(const Node& node) const;

    /* Повороты поддерева */
    void RotateLeft(UniquePtr<Node>& node);
    void RotateRight(UniquePtr<Node>& node);

    /* Балансировка после изменения поддерева */
    void Rebalance(UniquePtr<Node>& node);

public:
    /* Конструкторы */
    AvlTree() = default;
    AvlTree(const T& item);
    AvlTree(const ISequence<T>& items);

    /* Копирование */
    AvlTree(const AvlTree<T>& other);
    AvlTree<T>& operator=(const AvlTree<T>& other);

    /* Перемещение */
    AvlTree(AvlTree<T>&& other) noexcept;
    AvlTree<T>& operator=(AvlTree<T>&& other) noexcept;

    /* Операции */
    bool Insert(const T& item) override;
    bool Remove(const T& item) override;

    int GetCount() const override;

    const T* Find(const T& item) const override;
    T* Find(const T& item);

    /* Извлечение поддерева */
    UniquePtr<IBinaryTree<T>> ExtractSubtree(const T& item) const override;

    /* Итераторы для обхода */
    UniquePtr<Iterator<T>> GetIterator(TraversalOrder order) const override;
};

#include "../../sources/Trees/AvlTree.tpp"

#endif /* AVL_TREE_HPP */