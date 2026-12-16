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
private:
    struct Node : IBinaryTree<T>::INode {
        UniquePtr<Node> left; 
        UniquePtr<Node> right;

        Node(const T& item);
        Node(const Node& other);
    };
    
    UniquePtr<Node> root; 
    int count = 0; 

    /* Вспомогательные рекурсивные операции */
    bool InsertNode(UniquePtr<Node>& node, const T& item);    // "Продолжить вставку с конкретной ветки"
    bool RemoveNode(UniquePtr<Node>& node, const T& item);    // И находит узел, и получает доступ к указателю, который нужно изменить
    UniquePtr<Node> ExtractMin(UniquePtr<Node>& node);        // Извлечение минимального узла

    Node* FindNode(const T& item) const; // Для изменяющегося дерева (в Dictionary)

    int CountNodes(const Node* node) const;
    void CopySubtreeTo(const T& item, BinarySearchTree<T>& result) const;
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
