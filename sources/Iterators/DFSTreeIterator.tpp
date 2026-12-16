#ifndef DFS_TREE_ITERATOR_TPP
#define DFS_TREE_ITERATOR_TPP

#include "../../headers/Iterators/DFSTreeIterator.hpp"
#include "../../headers/Exceptions.hpp"


/* Конструктор */
template <class T, class Node>
DFSTreeIterator<T, Node>::DFSTreeIterator(const BinarySearchTree<T>& source, TraversalOrder order) {
    switch(order) {
        case TraversalOrder::LeftRootRight: // ЛКП
            actions[0] = Action::GoToLeftChild;
            actions[1] = Action::PrepareCurrentForReturn;
            actions[2] = Action::GoToRightChild;
            break; 

        case TraversalOrder::RootLeftRight: // КЛП
            actions[0] = Action::PrepareCurrentForReturn;
            actions[1] = Action::GoToLeftChild;
            actions[2] = Action::GoToRightChild;
            break; 
            
        case TraversalOrder::LeftRightRoot: // ЛПК
            actions[0] = Action::GoToLeftChild;
            actions[1] = Action::GoToRightChild;
            actions[2] = Action::PrepareCurrentForReturn;
            break;

        case TraversalOrder::RootRightLeft: // КПЛ
            actions[0] = Action::PrepareCurrentForReturn;
            actions[1] = Action::GoToRightChild;
            actions[2] = Action::GoToLeftChild;
            break;

        case TraversalOrder::RightRootLeft: // ПКЛ
            actions[0] = Action::GoToRightChild;
            actions[1] = Action::PrepareCurrentForReturn;
            actions[2] = Action::GoToLeftChild;
            break;

        case TraversalOrder::RightLeftRoot: // ПЛК
            actions[0] = Action::GoToRightChild;
            actions[1] = Action::GoToLeftChild;
            actions[2] = Action::PrepareCurrentForReturn;
            break;

        default: 
            throw InvalidArgument("DFSTreeIterator - invalid traversal order");
    }

    if(source.root) stack.Append(Frame{source.root.get(), 0});
    GoDeeper();
}


/* Подготовка следующего узла к выдаче */
template <class T, class Node>
void DFSTreeIterator<T, Node>::GoDeeper() {
    /* Ищет один узел, значение которого должен вернуть следующий Next */
    /* Стек позволяет продолжить обход с того же места после остановки фун-ии */

    /* 
    1. Начинаем с 5. У него шаг 0, поэтому спускаемся к 3. У 5 сразу записываем шаг 1, чтобы после возвращения подготовить значение 5.
    2. Готовим 3. Слева пусто, поэтому у 3 шаг меняется с 0 на 1. На шаге 1 записываем 3 в nextNode и сразу меняем его шаг на 2. Теперь итератор готов выдать 3.
    3. Первый Next() возвращает 3. Перед возвратом он успевает подготовить следующее значение. У 3 уже шаг 2, поэтому спускаемся вправо к 4, а у 3 записываем шаг 3. У 4 слева пусто, поэтому готовим его к выдаче и записываем ему шаг 2.
    4. Второй Next() возвращает 4. Пока он готовит следующее значение, выясняется, что у 4 справа пусто. Снимаем 4 со стека, затем снимаем 3, у которого уже шаг 3. Возвращаемся к 5. У него с первого спуска сохранён шаг 1, поэтому готовим 5 к выдаче и меняем шаг на 2.
    5. Третий Next() возвращает 5. Пока он готовит следующее значение, у 5 уже шаг 2, поэтому идём вправо к 7. Следующий Next() вернёт 7                
    */

    /* 
    nextStep: 
    0 — пойти налево.
    1 — подготовить значение самого узла к выдаче.
    2 — пойти направо.
    3 — снять запись узла со стека
    */

    while(stack.GetLength() > 0) {
        /* Находим родителя */
        int parentFrameIndex = stack.GetLength() - 1;
        Frame& frame         = stack[parentFrameIndex]; 

        if(frame.nextStep == 3) {
            stack.RemoveAt(parentFrameIndex);
            continue;
        }

        Action action = actions[frame.nextStep];

        /* Возврат текущего значения */
        if(action == Action::PrepareCurrentForReturn) {
            frame.nextStep++; 
            nextNode = frame.node; 
            return;
        }

        /* Переход к потомкам */
        const Node* child = (action == Action::GoToLeftChild ? frame.node->left.get() : frame.node->right.get());

        if(child != nullptr) stack.Append(Frame{child, 0});

        /* Здесь работаем именно с stack[last], тк после Append массив мог переместиться, а ссылка осталась прежней */
        /* Запоминаем следующий шаг родителя */
        stack[parentFrameIndex].nextStep++;

    } // while

    nextNode = nullptr;
}


/* Проверка наличия следующего узла */
template <class T, class Node>
bool DFSTreeIterator<T>::HasNext() const {
    return nextNode != nullptr; 
}


/* Выдача следующего узла */
template <class T, class Node>
const T& DFSTreeIterator<T, Node>::Next() {
    if(!HasNext()) throw IteratorDoesNotHaveNext("DFSTreeIterator - no next element");

    const T& item = nextNode->item;
    GoDeeper();
    return item;
}

#endif /* DFS_TREE_ITERATOR_TPP */