#ifndef TREE_MAP_WHERE_REDUCE_TPP
#define TREE_MAP_WHERE_REDUCE_TPP

#include "../../headers/Trees/TreeMapWhereReduce.hpp"

template <template <class> class Tree, class T, class Transform>
Tree<T> Map(const Tree<T>& source, Transform transform) {
    Tree<T> result; 
    UniquePtr<Iterator<T>> iterator = source.GetIterator(TraversalOrder::RootLeftRight); // КЛП для сохранения порядка. При, например, ЛКП может выстроиться в цепочку

    while(iterator->HasNext()) {
        result.Insert(transform(iterator->Next()));
    }

    return result;
}

template <template <class> class Tree, class T, class Predicate>
Tree<T> Where(const Tree<T>& source, Predicate predicate) {
    Tree<T> result; 
    UniquePtr<Iterator<T>> iterator = source.GetIterator(TraversalOrder::RootLeftRight); // КЛП для сохранения порядка

    while(iterator->HasNext()) {
        const T& item = iterator->Next();
        if(predicate(item)) result.Insert(item);
    }

    return result;
}

template <class T, class Operation>
T Reduce(const IBinaryTree<T>& source, T initial, Operation operation) {
    UniquePtr<Iterator<T>> iterator = source.GetIterator(TraversalOrder::LeftRootRight); // ЛПК важен в случае, если операция зависит от порядка 

    while(iterator->HasNext()) {
        initial = operation(iterator->Next(), initial);
    }

    return initial;
}

#endif /* TREE_MAP_WHERE_REDUCE_TPP */