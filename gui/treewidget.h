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
class TreeGraphicsView;

class TreeWidget : public QWidget {
public:
    explicit TreeWidget(QWidget* parent = nullptr);

private:
    struct DisplayNode {
        QString value; // Подпись узла
        int left = -1; // Индекс левого потомка
        int right = -1; // Индекс правого потомка
    };
    void resetTree();
    void insertInput();
    void extractSubtreeInput();
    void showTree();
    void showTraversal();
    void clearTraversal();
    void drawTree(TreeGraphicsView& target, const DynamicArray<DisplayNode>& nodes, const QString& highlighted = {});
    void placeNodes(const DynamicArray<DisplayNode>& nodes, int index, int depth,
                    int& column, double spacing, DynamicArray<QPointF>& positions);
    template <class Operation> void applyTreeInput(const QLineEdit& input, Operation operation);
    template <class T> void insertValue(const T& value);
    template <class T> void extractSubtree(const T& value);
    template <class T> DynamicArray<DisplayNode> readTree(const IBinaryTree<T>& selected);
    template <class T> void drawTraversal();
    template <class T> int readNodes(DynamicArray<DisplayNode>& nodes, const DynamicArray<T>& values, int& next,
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
    QLineEdit* subtreeInput; // Значение корня поддерева
    QPushButton* extractButton; // Извлечение поддерева
    QLabel* status; // Результат ввода или сообщение об ошибке
    QString subtreeRoot; // Подсвеченный узел исходного дерева
    QLabel* originalTitle; // Заголовок левой панели
    TreeGraphicsView* view; // Область отрисовки исходного дерева
    QWidget* subtreePanel; // Правая панель с результатом извлечения
    QLabel* subtreeTitle; // Тип, корень и число узлов поддерева
    TreeGraphicsView* subtreeView; // Область отрисовки извлечённого поддерева
    QGraphicsScene* traversalScene; // Элементы обхода со стрелками
    QGraphicsView* traversalView; // Результат обхода под деревом
};

#endif /* TREE_WIDGET_H */
