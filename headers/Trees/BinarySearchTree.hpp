#ifndef BINARY_SEARCH_TREE_HPP
#define BINARY_SEARCH_TREE_HPP

#include "IBinaryTree.hpp"
#include "../Pointers/UniquePtr.hpp"
#include "../BaseSequences/ISequence.hpp"


/* Предварительное объявление */
template <class T>
class DFSTreeIterator;

template <class T>
class BFSTreeIterator;


template <class T> 
class BinarySearchTree : public IBinaryTree<T> {
protected: 
    /* Узел дерева */
    struct Node {
        T item; 
        UniquePtr<Node> left; 
        UniquePtr<Node> right; 
        int height = 1;  // Высота считается в узлах. Обновляется в AVL

        /* Конструктор */
        Node(const T& item); 

        /* Копирование */
        Node(const Node& other);
    };

    virtual void Rebalance(UniquePtr<Node>& node);  // Для AVL

    void CopySubtreeTo(const T& item, BinarySearchTree<T>& result) const;

private:
    friend class DFSTreeIterator<T>; // Для возможности воспользоваться Node
    friend class BFSTreeIterator<T>; // Для доступа к Node и корню
    
    UniquePtr<Node> root; 
    int count = 0; 

    /* Вспомогательные рекурсивные операции */
    bool InsertNode(UniquePtr<Node>& node, const T& item);    // "Продолжить вставку с конкретной ветки"
    bool RemoveNode(UniquePtr<Node>& node, const T& item);    // И находит узел, и получает доступ к указателю, который нужно изменить
    UniquePtr<Node> ExtractMin(UniquePtr<Node>& node);        // Извлечение минимального узла

    Node* FindNode(const T& item) const; // Для изменяющегося дерева (в Dictionary)

    int CountNodes(const Node* node) const;
public: 

    /* Конструктор */
    BinarySearchTree() = default;
    BinarySearchTree(const T& item); 
    BinarySearchTree(const ISequence<T>& items);

    /* Копирование */
    BinarySearchTree(const BinarySearchTree<T>& other);
    BinarySearchTree<T>& operator=(const BinarySearchTree<T>& other);

    /* Перемещение */
    BinarySearchTree(BinarySearchTree<T>&& other)               noexcept;
    BinarySearchTree<T>& operator=(BinarySearchTree<T>&& other) noexcept;

    /* Операции */
    bool Insert(const T& item) override;
    bool Remove(const T& item) override;
    
    int GetCount() const override;
    
    const T* Find(const T& item) const override;
    T*       Find(const T& item);

    /* Извлечение поддерева */
    UniquePtr<IBinaryTree<T>> ExtractSubtree(const T& item) const override;

    /* Итераторы для обхода */
    UniquePtr<Iterator<T>> GetIterator(TraversalOrder order) const override;
};


#include "../../sources/Trees/BinarySearchTree.tpp"

#endif /* BINARY_SEARCH_TREE_HPP */
