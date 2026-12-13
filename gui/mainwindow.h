#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include <variant>

#include "AlphabeticalIndex.hpp"
#include "Benchmarks/IndexBenchmarks.hpp"
#include "Benchmarks/TreeBenchmarks.hpp"

class BenchmarkChart;
class QCloseEvent;
class QThread;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSplitButtonClicked();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    template<class Index>
    struct CaseIndexes {
        Index depend;
        Index notDepend;
    };

    void showPages();
    void invalidatePagination();
    void buildIndexes();
    void onIndexTypeChanged();
    void invalidateIndexes();
    void showIndex();
    void findWord();
    void onCaseModeChanged();
    void updateActionAvailability();
    void setupBenchmarkUi();
    bool applyBenchmarkSettings();
    void showBenchmarkSection(BenchmarkSeries series);
    void startBenchmarks();
    void showBenchmarkResults();
    void showBenchmarkChart();
    void setupTreeBenchmarkUi();
    void startTreeBenchmarks();
    void showTreeBenchmarkResults();
    void showTreeBenchmarkChart();

    Ui::MainWindow *ui;
    PaginationResult paginationResult;
    std::variant<std::monostate, CaseIndexes<ArrayIndex>, CaseIndexes<HashIndex>,
                 CaseIndexes<ListIndex>, CaseIndexes<BSTIndex>, CaseIndexes<AVLIndex>> indexes;
    BenchmarkSettings guiBenchmarkSettings; // Общие параметры экспериментов из формы
    BenchmarkSeries activeBenchmarkSeries = BenchmarkSeries::All; // Открытый раздел экспериментов
    BenchmarkRunResults savedBenchmarkResults[static_cast<int>(BenchmarkSeries::Count)]; // Отдельные результаты разделов
    QString benchmarkMessages[static_cast<int>(BenchmarkSeries::Count)]; // Состояние последнего запуска каждого раздела
    BenchmarkChart* benchmarkChart = nullptr; // График результатов открытого раздела
    QThread* benchmarkThread = nullptr; // Рабочий поток текущего запуска
    std::string benchmarkError; // Ошибка рабочего потока для отображения после завершения
    DynamicArray<TreeBenchmarkResult> treeBenchmarkResults; // Последние завершённые замеры деревьев
    BenchmarkChart* treeBenchmarkChart = nullptr; // График замеров деревьев
    QThread* treeBenchmarkThread = nullptr; // Рабочий поток замеров деревьев
};
#endif // MAINWINDOW_H
