#ifndef BINARY_SEARCH_TREE_TPP
#define BINARY_SEARCH_TREE_TPP

#include <utility>

#include "../../headers/Trees/BinarySearchTree.hpp"
#include "../../headers/Iterators/DFSTreeIterator.hpp"
#include "../../headers/Iterators/BFSTreeIterator.hpp"
#include "../../headers/BaseSequences/DynamicArray.hpp"
#include "../../headers/Exceptions.hpp"


/* Конструкторы узла */
template <class T>
BinarySearchTree<T>::Node::Node(const T& item) : item(item), left(nullptr), right(nullptr) {}

template <class T> 
BinarySearchTree<T>::Node::Node(const Node& other) : item(other.item), left(other.left ? new Node(*other.left) : nullptr), right(other.right ? new Node(*other.right) : nullptr), height(other.height) {}
// *other.left - передаем ссылку на левый узел


/* Конструкторы дерева */
template <class T>
BinarySearchTree<T>::BinarySearchTree(const T& item) : root(new Node(item)), count(1) {}

template <class T> 
BinarySearchTree<T>::BinarySearchTree(const ISequence<T>& items) {
    UniquePtr<Iterator<T>> iterator = items.GetIterator(); 

    while(iterator->HasNext()) {
        Insert(iterator->Next());
    }
}


/* Копирование */
template <class T>
BinarySearchTree<T>::BinarySearchTree(const BinarySearchTree<T>& other) : root(other.root ? new Node(*other.root) : nullptr), count(other.count) {}

template <class T>
BinarySearchTree<T>& BinarySearchTree<T>::operator=(const BinarySearchTree<T>& other) {
    if(this != &other) {
        root.reset(other.root ? new Node(*other.root) : nullptr);
        count = other.count;
    }

    return *this;
}


/* Перемещение */
template <class T>
BinarySearchTree<T>::BinarySearchTree(BinarySearchTree<T>&& other) noexcept : root(std::move(other.root)), count(other.count) {
    other.count = 0;
}

template <class T>
BinarySearchTree<T>& BinarySearchTree<T>::operator=(BinarySearchTree<T>&& other) noexcept {
    if(this != &other) {
        root  = std::move(other.root);
        count = other.count;
        other.count = 0;
    }

    return *this;
}


/* Операции */
template <class T>
void BinarySearchTree<T>::Rebalance(UniquePtr<Node>&) {}

template <class T>
int BinarySearchTree<T>::GetCount() const {
    return count;
}

template <class T>
typename BinarySearchTree<T>::Node* BinarySearchTree<T>::FindNode(const T& item) const {
    Node* node = root.get();

    while(node != nullptr) {
        if(item < node->item) {
            node = node->left.get();
        } else if(node->item < item) {
            node = node->right.get();
        } else {
            return node;
        }
    }

    return nullptr;
}

/* Изменяемая и неизменяемая версии */
template <class T>
T* BinarySearchTree<T>::Find(const T& item) {
    Node* node = FindNode(item);
    return node == nullptr ? nullptr : &node->item;
}

template <class T>
const T* BinarySearchTree<T>::Find(const T& item) const {
    const Node* node = FindNode(item);
    return node == nullptr ? nullptr : &node->item;
}

template <class T>
bool BinarySearchTree<T>::Insert(const T& item) {
    if(!InsertNode(root, item)) return false;

    count++;
    return true;
}

template <class T>
bool BinarySearchTree<T>::Remove(const T& item) {
    if(!RemoveNode(root, item)) return false; 

    count--; 
    return true;
}


/* Операции с поддеревом (для рекурсии) */
template <class T> 
bool BinarySearchTree<T>::InsertNode(UniquePtr<Node>& node, const T& item) {
    if(!node) {
        node.reset(new Node(item));
        return true;
    }

    bool inserted;
    if(item < node->item)      inserted = InsertNode(node->left, item);
    else if(node->item < item) inserted = InsertNode(node->right, item);
    else return false;

    if(inserted) Rebalance(node); 
    return inserted;
}

template <class T> 
bool BinarySearchTree<T>::RemoveNode(UniquePtr<Node>& node, const T& item) {
    if(!node) return false; 
    if(item < node->item) {
        if(!RemoveNode(node->left, item))  return false;
    } else if(node->item < item) {
        if(!RemoveNode(node->right, item)) return false;
    } else {
        UniquePtr<Node> removed = std::move(node);

        if(!removed->left) {
            node = std::move(removed->right);
        } else if(!removed->right) {
            node = std::move(removed->left);
        } else {
            UniquePtr<Node> successor = ExtractMin(removed->right);

            successor->left  = std::move(removed->left);
            successor->right = std::move(removed->right);

            node = std::move(successor);
        }
    } // else

    if(node) Rebalance(node);
    return true;
}

template <class T>
UniquePtr<typename BinarySearchTree<T>::Node> BinarySearchTree<T>::ExtractMin(UniquePtr<Node>& node) {
    if(node->left) {
        UniquePtr<Node> minimum = ExtractMin(node->left);
        Rebalance(node);
        return minimum;
    }

    UniquePtr<Node> minimum = std::move(node);
    node = std::move(minimum->right);

    return minimum;
}

/* Выносим копирование в одно место */
template <class T>
void BinarySearchTree<T>::CopySubtreeTo(const T& item, BinarySearchTree<T>& result) const {
    const Node* node = FindNode(item); 
    if(node == nullptr) throw InvalidArgument("ExtractSubtree - root value not found");

    int subtreeCount = CountNodes(node); 

    result.root.reset(new Node(*node));
    result.count = subtreeCount;
}

/* Возвращаем копию поддерева BST */
template <class T> 
UniquePtr<IBinaryTree<T>> BinarySearchTree<T>::ExtractSubtree(const T& item) const {
    UniquePtr<BinarySearchTree<T>> result(new BinarySearchTree<T>());
    CopySubtreeTo(item, *result);
    return UniquePtr<IBinaryTree<T>>(result.release());
}

/* Считает узлы поддерева */
template <class T>
int BinarySearchTree<T>::CountNodes(const Node* node) const {
    if(node == nullptr) return 0;
    return 1 + CountNodes(node->left.get()) + CountNodes(node->right.get());
}

/* Выбирает итератор для заданного обхода */
template <class T> 
UniquePtr<Iterator<T>> BinarySearchTree<T>::GetIterator(TraversalOrder order) const {
    if(order == TraversalOrder::LevelOrder) return UniquePtr<Iterator<T>>(new BFSTreeIterator<T>(*this));
    return UniquePtr<Iterator<T>>(new DFSTreeIterator<T>(*this, order));
}


#endif /* BINARY_SEARCH_TREE_TPP */
