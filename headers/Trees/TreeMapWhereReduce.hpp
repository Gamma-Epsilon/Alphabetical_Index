#ifndef TREE_MAP_WHERE_REDUCE_HPP
#define TREE_MAP_WHERE_REDUCE_HPP

#include "IBinaryTree.hpp"

/* Доп. операции, использующие интерфейс деревьев */

template <template <class> class Tree, class T, class Transform>
Tree<T> Map(const Tree<T>& source, Transform transform);

template <template <class> class Tree, class T, class Predicate>
Tree<T> Where(const Tree<T>& source, Predicate predicate);

template <class T, class Operation>
T Reduce(const IBinaryTree<T>& source, T initial, Operation operation);

#include "../../sources/Trees/TreeMapWhereReduce.tpp"

#endif /* TREE_MAP_WHERE_REDUCE_HPP */