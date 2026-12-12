#ifndef DFS_TREE_ITERATOR_HPP
#define DFS_TREE_ITERATOR_HPP

#include "Iterator.hpp"
#include "../BaseSequences/DynamicArray.hpp"
#include "../Trees/BinarySearchTree.hpp"


/* DFS обход */
template <class T> 
class DFSTreeIterator : public Iterator<T> {   // O(n) - обход. O(h) - память для BST, O(logn) -  память для AVL (сколько записей хранят на стеке)
private: 
    using Node = typename BinarySearchTree<T>::Node;

    /* Действия при обходе узла */
    enum class Action {
        GoToLeftChild,           // Положить левого потомка в стек
        PrepareCurrentForReturn, // Записать текущий узел в nextNode и подготовить к выдаче
        GoToRightChild           // Положить правого потомка в стек
    };

    /* Узел и номер его следующего действия */
    struct Frame {
        const Node* node; 
        int nextStep;     // С какого действия начать после возврата к этому frame
    };

    /* Путь по дереву */
    DynamicArray<Frame> stack; 

    /* Порядок трех действий для ЛКП, КЛП, ЛПК, КПЛ, ПКЛ, ПЛК*/
    Action actions[3]; 

    /* Узел, значение которого вернет следующий Next */
    const Node* nextNode = nullptr;

    /* Подготовка следующего узла в порядке обхода */
    void GoDeeper();

public: 
    /* Конструктор */
    DFSTreeIterator(const BinarySearchTree<T>& source, TraversalOrder order);

    /* Операции */
    bool HasNext()  const override; 
    const T& Next() override; 
};


#include "../../sources/Iterators/DFSTreeIterator.tpp"


#endif /* DFS_TREE_ITERATOR_HPP */
