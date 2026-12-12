#ifndef TREE_WIDGET_H
#define TREE_WIDGET_H

#include <QWidget>
#include <QString>
#include <QPointF>
#include <variant>
#include <string>
#include "BaseSequences/DynamicArray.hpp"
#include "Trees/BinarySearchTree.hpp"
#include "Trees/AvlTree.hpp"

class QComboBox;
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QLineEdit;
class QPushButton;
class QResizeEvent;

class TreeWidget : public QWidget {
public:
    explicit TreeWidget(QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    struct DisplayNode {
        QString value; // Подпись узла
        int left = -1; // Индекс левого потомка
        int right = -1; // Индекс правого потомка
    };
    void resetTree();
    void insertInput();
    void showTree();
    void showTraversal();
    void clearTraversal();
    void fitTree();
    void placeNodes(const DynamicArray<DisplayNode>& nodes, int index, int depth,
                    int& column, double spacing, DynamicArray<QPointF>& positions);
    template <class T> void insertValue(const T& value);
    template <class T> void readTree(const BinarySearchTree<T>& selected);
    template <class T> void drawTraversal();
    template <class T> int readNodes(const DynamicArray<T>& values, int& next,
                                    const T* lower, const T* upper);

    std::variant<BinarySearchTree<int>, AvlTree<int>, BinarySearchTree<double>, AvlTree<double>,
                 BinarySearchTree<std::string>, AvlTree<std::string>> tree; // Одно выбранное дерево
    DynamicArray<DisplayNode> nodes; // Узлы готового дерева для отрисовки
    QComboBox* treeType; // BST или AVL
    QComboBox* dataType; // Тип значений
    QComboBox* traversalMethod; // DFS или BFS
    QComboBox* traversalType; // Порядок обхода DFS
    QLineEdit* valueInput; // Вставляемое значение
    QPushButton* insertButton; // Вставка в выбранное дерево
    QLabel* status; // Результат ввода или сообщение об ошибке
    QGraphicsScene* scene; // Узлы и связи готового дерева
    QGraphicsView* view; // Область отрисовки дерева
    QGraphicsScene* traversalScene; // Элементы обхода со стрелками
    QGraphicsView* traversalView; // Результат обхода под деревом
};

#endif /* TREE_WIDGET_H */
