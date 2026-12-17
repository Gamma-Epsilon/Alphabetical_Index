#ifndef I_BINARY_TREE_HPP
#define I_BINARY_TREE_HPP

#include "../Iterators/Iterator.hpp"
#include "../Pointers/UniquePtr.hpp"

enum class TraversalOrder {
    LeftRootRight, // ЛКП
    RootLeftRight, // КЛП
    LeftRightRoot, // ЛПК
    RootRightLeft, // КПЛ
    RightRootLeft, // ПКЛ
    RightLeftRoot, // ПЛК
    LevelOrder,    // Обход по уровням слева направо
};


template <class T> 
class IBinaryTree {
public:
    /* Общая часть узла (интерфейс) */
    struct INode {
        virtual ~INode() = default; 

        /* Получение значения */
        virtual const T& GetItem() const = 0; 

        /* Получение потомков */
        virtual const INode* GetLeft()  const = 0; 
        virtual const INode* GetRight() const = 0;
    };

    /* Деструктор */
    virtual ~IBinaryTree() = default; 

    /* Операции */
    virtual bool Insert(const T& item) = 0; // false, если элемент  уже есть
    virtual bool Remove(const T& item) = 0; // false, если элемента уже нет

    virtual const T* Find(const T& item) const = 0;
    virtual UniquePtr<IBinaryTree<T>> ExtractSubtree(const T& item) const = 0;

    virtual int GetCount() const = 0; 

    /* Итераторы для обхода */
    virtual UniquePtr<Iterator<T>> GetIterator(TraversalOrder order) const = 0; 

};


#endif /* I_BINARY_TREE_HPP */
