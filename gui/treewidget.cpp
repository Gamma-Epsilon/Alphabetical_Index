#include "treewidget.h"
#include <QComboBox>
#include <QFontMetrics>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPolygonF>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QVariant>
#include <cmath>
#include <limits>

/* Масштабирует дерево по размеру его панели */
class TreeGraphicsView : public QGraphicsView {
public:
    /* Создаёт белую область с отдельной сценой для дерева */
    explicit TreeGraphicsView(QWidget* parent) : QGraphicsView(parent) {
        setScene(new QGraphicsScene(this));
        setRenderHint(QPainter::Antialiasing);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setBackgroundBrush(Qt::white);
    }

    /* Вписывает дерево в панель без увеличения небольших деревьев */
    void fitTree() {
        resetTransform();
        fitInView(sceneRect(), Qt::KeepAspectRatio);
        if(transform().m11() > 1) resetTransform();
    }

protected:
    /* Обновляет масштаб при изменении размера панели */
    void resizeEvent(QResizeEvent* event) override {
        QGraphicsView::resizeEvent(event);
        fitTree();
    }
};

/* Подписи сохраняют значения исходных типов */
static QString treeValueText(int value) { return QString::number(value); }
static QString treeValueText(double value) { return QString::number(value, 'g', std::numeric_limits<double>::max_digits10); }
static QString treeValueText(const std::string& value) { return QString::fromStdString(value); }

TreeWidget::TreeWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("treeWidget"));
    QVBoxLayout* layout = new QVBoxLayout(this); // Основная компоновка раздела
    QHBoxLayout* choices = new QHBoxLayout; // Выбор структуры и типа значений
    treeType = new QComboBox(this);
    treeType->setObjectName(QStringLiteral("treeTypeComboBox"));
    treeType->addItems({QStringLiteral("BST"), QStringLiteral("AVL")});
    dataType = new QComboBox(this);
    dataType->setObjectName(QStringLiteral("treeDataTypeComboBox"));
    dataType->addItems({QStringLiteral("Целое число"), QStringLiteral("Дробное число"), QStringLiteral("Строка")});
    choices->addWidget(new QLabel(QStringLiteral("Вид"), this));
    choices->addWidget(treeType);
    choices->addWidget(new QLabel(QStringLiteral("Тип данных"), this));
    choices->addWidget(dataType);
    choices->addStretch();
    layout->addLayout(choices);

    QGridLayout* input = new QGridLayout; // Общие колонки для вставки и извлечения
    valueInput = new QLineEdit(this);
    valueInput->setObjectName(QStringLiteral("treeValueInput"));
    insertButton = new QPushButton(QStringLiteral("Вставить в дерево"), this);
    insertButton->setObjectName(QStringLiteral("treeInsertButton"));
    QPushButton* clearButton = new QPushButton(QStringLiteral("Очистить дерево"), this); // Начало нового примера
    clearButton->setObjectName(QStringLiteral("treeClearButton"));
    subtreeInput = new QLineEdit(this);
    subtreeInput->setObjectName(QStringLiteral("treeSubtreeRootInput"));
    subtreeInput->setPlaceholderText(QStringLiteral("Значение корня поддерева"));
    subtreeInput->setAccessibleName(subtreeInput->placeholderText());
    extractButton = new QPushButton(QStringLiteral("Извлечь поддерево"), this);
    extractButton->setObjectName(QStringLiteral("treeExtractSubtreeButton"));
    input->addWidget(valueInput, 0, 0);
    input->addWidget(insertButton, 0, 1);
    input->addWidget(clearButton, 0, 2);
    input->addWidget(subtreeInput, 1, 0);
    input->addWidget(extractButton, 1, 1);
    input->setColumnStretch(0, 1);
    layout->addLayout(input);

    QHBoxLayout* traversalControls = new QHBoxLayout; // Выбор обхода
    traversalControls->addWidget(new QLabel(QStringLiteral("Метод обхода"), this));
    traversalMethod = new QComboBox(this);
    traversalMethod->setObjectName(QStringLiteral("treeTraversalMethodComboBox"));
    traversalMethod->addItem(QStringLiteral("DFS"), false);
    traversalMethod->addItem(QStringLiteral("BFS"), true);
    traversalControls->addWidget(traversalMethod);
    traversalType = new QComboBox(this);
    traversalType->setObjectName(QStringLiteral("treeTraversalComboBox"));
    traversalType->addItem(QStringLiteral("ЛКП"), static_cast<int>(TraversalOrder::LeftRootRight));
    traversalType->addItem(QStringLiteral("ЛПК"), static_cast<int>(TraversalOrder::LeftRightRoot));
    traversalType->addItem(QStringLiteral("КЛП"), static_cast<int>(TraversalOrder::RootLeftRight));
    traversalType->addItem(QStringLiteral("КПЛ"), static_cast<int>(TraversalOrder::RootRightLeft));
    traversalType->addItem(QStringLiteral("ПКЛ"), static_cast<int>(TraversalOrder::RightRootLeft));
    traversalType->addItem(QStringLiteral("ПЛК"), static_cast<int>(TraversalOrder::RightLeftRoot));
    traversalControls->addWidget(traversalType);
    QPushButton* traversalButton = new QPushButton(QStringLiteral("Пройти дерево"), this); // Запуск выбранного обхода
    traversalButton->setObjectName(QStringLiteral("treeTraversalButton"));
    traversalControls->addWidget(traversalButton);
    traversalControls->addStretch();
    layout->addLayout(traversalControls);
    QLabel* resetHint = new QLabel(QStringLiteral("При смене дерева или типа данных дерево очищается."), this); // Правило смены параметров
    layout->addWidget(resetHint);
    status = new QLabel(this);
    status->setObjectName(QStringLiteral("treeStatus"));
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    layout->addWidget(status);

    QHBoxLayout* trees = new QHBoxLayout;
    QVBoxLayout* original = new QVBoxLayout;
    originalTitle = new QLabel(QStringLiteral("Исходное дерево"), this);
    original->addWidget(originalTitle);
    view = new TreeGraphicsView(this);
    view->setObjectName(QStringLiteral("treeGraphicsView"));
    original->addWidget(view, 1);
    trees->addLayout(original, 1);

    subtreePanel = new QWidget(this);
    subtreePanel->setObjectName(QStringLiteral("treeSubtreePanel"));
    QVBoxLayout* subtree = new QVBoxLayout(subtreePanel);
    subtree->setContentsMargins(0, 0, 0, 0);
    subtreeTitle = new QLabel(subtreePanel);
    subtreeTitle->setObjectName(QStringLiteral("treeSubtreeTitle"));
    subtreeTitle->setTextFormat(Qt::PlainText);
    subtreeTitle->setWordWrap(true);
    subtree->addWidget(subtreeTitle);
    subtreeView = new TreeGraphicsView(subtreePanel);
    subtreeView->setObjectName(QStringLiteral("treeSubtreeGraphicsView"));
    subtree->addWidget(subtreeView, 1);
    trees->addWidget(subtreePanel, 1);
    layout->addLayout(trees, 1);

    traversalScene = new QGraphicsScene(this);
    traversalView = new QGraphicsView(traversalScene, this);
    traversalView->setObjectName(QStringLiteral("treeTraversalView"));
    traversalView->setRenderHint(QPainter::Antialiasing);
    traversalView->setBackgroundBrush(Qt::white);
    traversalView->setFixedHeight(160);
    traversalView->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    layout->addWidget(traversalView);

    connect(treeType, &QComboBox::currentIndexChanged, this, &TreeWidget::resetTree);
    connect(dataType, &QComboBox::currentIndexChanged, this, &TreeWidget::resetTree);
    connect(clearButton, &QPushButton::clicked, this, &TreeWidget::resetTree);
    connect(insertButton, &QPushButton::clicked, this, &TreeWidget::insertInput);
    connect(valueInput, &QLineEdit::returnPressed, this, &TreeWidget::insertInput);
    connect(extractButton, &QPushButton::clicked, this, &TreeWidget::extractSubtreeInput);
    connect(subtreeInput, &QLineEdit::returnPressed, this, &TreeWidget::extractSubtreeInput);
    connect(traversalButton, &QPushButton::clicked, this, &TreeWidget::showTraversal);
    connect(traversalMethod, &QComboBox::currentIndexChanged, this, [this]() {
        const bool breadthFirst = traversalMethod->currentData().toBool();
        traversalType->setVisible(!breadthFirst);
        clearTraversal();
    });
    connect(traversalType, &QComboBox::currentIndexChanged, this, &TreeWidget::clearTraversal);
    resetTree();
}

/* Выбирает существующую реализацию дерева без смешивания типов */
void TreeWidget::resetTree() {
    const bool avl = treeType->currentIndex() == 1; // Нужна ли балансировка AVL
    if(dataType->currentIndex() == 0) {
        if(avl) tree.emplace<AvlTree<int>>();
        else tree.emplace<BinarySearchTree<int>>();
        valueInput->setPlaceholderText(QStringLiteral("Например: 30"));
    } else if(dataType->currentIndex() == 1) {
        if(avl) tree.emplace<AvlTree<double>>();
        else tree.emplace<BinarySearchTree<double>>();
        valueInput->setPlaceholderText(QStringLiteral("Например: 2,5 или 2.5"));
    } else {
        if(avl) tree.emplace<AvlTree<std::string>>();
        else tree.emplace<BinarySearchTree<std::string>>();
        valueInput->setPlaceholderText(QStringLiteral("Введите строку"));
    }
    nodes = DynamicArray<DisplayNode>{};
    subtreeRoot = QString{};
    subtreeView->scene()->clear();
    subtreePanel->hide();
    originalTitle->hide();
    extractButton->setEnabled(false);
    clearTraversal();
    valueInput->clear();
    subtreeInput->clear();
    status->clear();
    showTree();
}

/* Вставляет значение из поля ввода */
void TreeWidget::insertInput() {
    if(!insertButton->isEnabled()) return;
    applyTreeInput(*valueInput, [this](const auto& value) { insertValue(value); });
}

/* Извлекает поддерево по значению из отдельного поля */
void TreeWidget::extractSubtreeInput() {
    if(!extractButton->isEnabled()) return;
    applyTreeInput(*subtreeInput, [this](const auto& value) { extractSubtree(value); });
}

/* Проверяет ввод по выбранному типу и передаёт значение операции */
template <class Operation>
void TreeWidget::applyTreeInput(const QLineEdit& input, Operation operation) {
    const QString text = input.text().trimmed(); // Введённое значение
    if(text.isEmpty()) { status->setText(QStringLiteral("Введите значение.")); return; }
    try {
        bool valid = false; // Результат преобразования числа
        if(dataType->currentIndex() == 0) {
            const int value = text.toInt(&valid); // Целое число в диапазоне int
            if(!valid) { status->setText(QStringLiteral("Введите корректное целое число в диапазоне int.")); return; }
            operation(value);
        } else if(dataType->currentIndex() == 1) {
            QString number = text; // Десятичная запятая и точка поддерживаются одинаково
            number.replace(',', '.');
            const double value = number.toDouble(&valid); // Конечное дробное значение
            if(!valid || !std::isfinite(value)) { status->setText(QStringLiteral("Введите конечное дробное число.")); return; }
            operation(value);
        } else operation(text.toStdString());
    } catch(const std::exception& error) {
        status->setText(QString::fromUtf8(error.what()));
    }
}

/* Читает готовое дерево существующим обходом корень, левое поддерево, правое поддерево */
template <class T>
DynamicArray<TreeWidget::DisplayNode> TreeWidget::readTree(const IBinaryTree<T>& selected) {
    DynamicArray<T> values; // Значения в порядке обхода фактического дерева
    UniquePtr<Iterator<T>> iterator = selected.GetIterator(TraversalOrder::RootLeftRight); // Обход готового дерева
    while(iterator->HasNext()) values.Append(iterator->Next());
    DynamicArray<DisplayNode> displayNodes;
    int next = 0; // Следующее значение обхода
    readNodes<T>(displayNodes, values, next, nullptr, nullptr);
    return displayNodes;
}

/* Границы ключей определяют реальные ветви дерева по порядку обхода */
template <class T>
int TreeWidget::readNodes(DynamicArray<DisplayNode>& nodes, const DynamicArray<T>& values, int& next,
                          const T* lower, const T* upper) {
    if(next >= values.GetLength()) return -1;
    const T& value = values[next]; // Значение очередного узла
    if(lower != nullptr && !(*lower < value)) return -1;
    if(upper != nullptr && !(value < *upper)) return -1;
    const int position = nodes.GetLength(); // Индекс узла для отрисовки
    nodes.Append({treeValueText(value), -1, -1});
    ++next;
    const int left = readNodes(nodes, values, next, lower, &value); // Левое поддерево
    const int right = readNodes(nodes, values, next, &value, upper); // Правое поддерево
    nodes[position].left = left;
    nodes[position].right = right;
    return position;
}

/* Вставляет значение и показывает готовое дерево */
template <class T>
void TreeWidget::insertValue(const T& value) {
    BinarySearchTree<T>& selected = treeType->currentIndex() == 0
        ? std::get<BinarySearchTree<T>>(tree)
        : std::get<AvlTree<T>>(tree); // Выбранное дерево
    if(!selected.Insert(value)) { status->setText(QStringLiteral("Значение уже есть в дереве.")); return; }
    nodes = readTree<T>(selected);
    extractButton->setEnabled(true);
    clearTraversal();
    status->setText(QStringLiteral("Вставлено: %1").arg(treeValueText(value)));
    valueInput->clear();
    showTree();
}

/* Показывает копию поддерева и выделяет её корень в исходном дереве */
template <class T>
void TreeWidget::extractSubtree(const T& value) {
    const BinarySearchTree<T>& selected = treeType->currentIndex() == 0
        ? std::get<BinarySearchTree<T>>(tree)
        : std::get<AvlTree<T>>(tree);
    if(!selected.Find(value)) {
        status->setText(QStringLiteral("Узел с таким значением не найден."));
        return;
    }

    const auto copy = selected.ExtractSubtree(value);
    const auto displayNodes = readTree(*copy);
    subtreeRoot = displayNodes[0].value;
    subtreeTitle->setText(QStringLiteral("Извлечённое поддерево %1 · корень %2 · узлов %3")
        .arg(treeType->currentText(), subtreeRoot).arg(copy->GetCount()));
    drawTree(*subtreeView, displayNodes);
    originalTitle->show();
    subtreePanel->show();
    status->clear();
    showTree();
}

/* Убирает результат обхода после изменения дерева или метода */
void TreeWidget::clearTraversal() {
    traversalScene->clear();
    traversalView->hide();
}

/* Запускает обход для выбранного типа значений */
void TreeWidget::showTraversal() {
    try {
        if(dataType->currentIndex() == 0) drawTraversal<int>();
        else if(dataType->currentIndex() == 1) drawTraversal<double>();
        else drawTraversal<std::string>();
    } catch(const std::exception& error) {
        status->setText(QString::fromUtf8(error.what()));
    }
}

/* Показывает значения существующего итератора слева направо */
template <class T>
void TreeWidget::drawTraversal() {
    const BinarySearchTree<T>& selected = treeType->currentIndex() == 0
        ? std::get<BinarySearchTree<T>>(tree)
        : std::get<AvlTree<T>>(tree); // Выбранное дерево
    const TraversalOrder order = traversalMethod->currentData().toBool()
        ? TraversalOrder::LevelOrder
        : static_cast<TraversalOrder>(traversalType->currentData().toInt());
    UniquePtr<Iterator<T>> iterator = selected.GetIterator(order); // Существующий итератор дерева
    DynamicArray<QString> values; // Подписи в выбранном порядке обхода
    const QFontMetrics metrics(font()); // Размеры подписей
    double radius = 30; // Радиус окружностей
    while(iterator->HasNext()) {
        const QString value = treeValueText(iterator->Next()); // Подпись очередного элемента
        values.Append(value);
        radius = qMax(radius, (metrics.horizontalAdvance(value) + 20) / 2.0);
    }
    traversalScene->clear();
    if(values.GetLength() == 0) traversalScene->addSimpleText(QStringLiteral("Дерево пустое"));
    for(int i = 0; i < values.GetLength(); ++i) {
        const double x = radius + i * (2 * radius + 48); // Центр очередного кружка
        QGraphicsEllipseItem* circle = traversalScene->addEllipse(-radius, -radius, 2 * radius, 2 * radius,
            QPen(QColor(45, 65, 95), 2), QBrush(QColor(225, 237, 255))); // Кружок элемента
        circle->setPos(x, 0);
        circle->setData(0, values[i]);
        QGraphicsSimpleTextItem* text = traversalScene->addSimpleText(values[i], font()); // Подпись внутри кружка
        text->setPos(x - text->boundingRect().width() / 2, -text->boundingRect().height() / 2);
        if(i + 1 < values.GetLength()) {
            const double end = x + radius + 48; // Конец стрелки у следующего кружка
            const QColor color(90, 100, 115); // Цвет стрелки
            traversalScene->addLine(x + radius, 0, end - 8, 0, QPen(color, 2));
            QPolygonF arrow; // Наконечник стрелки вправо
            arrow << QPointF(end, 0) << QPointF(end - 8, -5) << QPointF(end - 8, 5);
            traversalScene->addPolygon(arrow, QPen(color), QBrush(color));
        }
    }
    traversalScene->setSceneRect(traversalScene->itemsBoundingRect().adjusted(-16, -16, 16, 16));
    traversalView->show();
    traversalView->horizontalScrollBar()->setValue(traversalView->horizontalScrollBar()->minimum());
}

/* Располагает левых потомков слева, правых справа с учётом реальной глубины */
void TreeWidget::placeNodes(const DynamicArray<DisplayNode>& nodes, int index, int depth,
                           int& column, double spacing, DynamicArray<QPointF>& positions) {
    if(index < 0) return;
    placeNodes(nodes, nodes[index].left, depth + 1, column, spacing, positions);
    positions[index] = QPointF(column * spacing, depth * spacing);
    ++column;
    placeNodes(nodes, nodes[index].right, depth + 1, column, spacing, positions);
}

/* Отрисовывает исходное дерево с текущим выделением */
void TreeWidget::showTree() {
    drawTree(*view, nodes, subtreeRoot);
}

/* Отрисовывает узлы и связи в указанной панели */
void TreeWidget::drawTree(TreeGraphicsView& target, const DynamicArray<DisplayNode>& nodes, const QString& highlighted) {
    QGraphicsScene* scene = target.scene();
    scene->clear();
    if(nodes.GetLength() == 0) {
        scene->addSimpleText(QStringLiteral("Дерево пустое"));
    } else {
        const QFontMetrics metrics(font()); // Размеры подписей узлов
        double radius = 30; // Общий радиус окружностей с учётом самого длинного значения
        for(int i = 0; i < nodes.GetLength(); ++i) radius = qMax(radius, (metrics.horizontalAdvance(nodes[i].value) + 20) / 2.0);
        DynamicArray<QPointF> positions(nodes.GetLength()); // Координаты центров узлов
        int column = 0; // Номер позиции при симметричном обходе
        placeNodes(nodes, 0, 0, column, radius * 2 + 32, positions);
        for(int i = 0; i < nodes.GetLength(); ++i) {
            const int children[] = {nodes[i].left, nodes[i].right}; // Фактические потомки
            for(int child : children) {
                if(child < 0) continue;
                QGraphicsLineItem* edge = scene->addLine(QLineF(positions[i], positions[child]), QPen(QColor(90, 100, 115), 2)); // Связь между центрами
                edge->setData(0, QVariantList{nodes[i].value, nodes[child].value});
            }
        }
        for(int i = 0; i < nodes.GetLength(); ++i) {
            const bool isHighlighted = !highlighted.isNull() && nodes[i].value == highlighted;
            const QPen border = isHighlighted ? QPen(QColor(163, 83, 11), 3) : QPen(QColor(45, 65, 95), 2);
            const QBrush fill = isHighlighted ? QBrush(QColor(255, 227, 155)) : QBrush(QColor(225, 237, 255));
            QGraphicsEllipseItem* circle = scene->addEllipse(-radius, -radius, 2 * radius, 2 * radius, border, fill);
            circle->setPos(positions[i]);
            circle->setZValue(1);
            circle->setData(0, nodes[i].value);
            circle->setData(1, i == 0);
            QGraphicsSimpleTextItem* text = scene->addSimpleText(nodes[i].value, font()); // Подпись внутри окружности
            text->setPos(positions[i] - QPointF(text->boundingRect().width() / 2, text->boundingRect().height() / 2));
            text->setZValue(2);
        }
    }
    scene->setSceneRect(scene->itemsBoundingRect().adjusted(-24, -24, 24, 24));
    target.fitTree();
}
