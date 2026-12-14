#include <QCheckBox>
#include <QCloseEvent>
#include <QCollator>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHeaderView>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QProgressBar>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QThread>
#include <QTextStream>
#include <QUrl>
#include <QVariant>

#include <limits>
#include <memory>
#include <new>
#include <sstream>
#include <utility>

#include "mainwindow.h"
#include "benchmarkchart.h"
#include "treewidget.h"
#include "ui_mainwindow.h"

/* Форматирует номера страниц для таблицы и результата поиска */
static QString formatPageNumbers(const DynamicArray<int>& numbers)
{
    QStringList formatted;
    for(int i = 0; i < numbers.GetLength(); ++i) {
        formatted.append(QString::number(numbers[i]));
    }
    return formatted.join(QStringLiteral(", "));
}

/* Создаёт элементы окна, настраивает ввод и подключает обработчики */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->treesLayout->addWidget(new TreeWidget(ui->treesPage));
    statusBar()->hide();
    connect(ui->screens, &QStackedWidget::currentChanged, this, [this]() {
        const QWidget* page = ui->screens->currentWidget();
        ui->backButton->setVisible(page != ui->startPage);
        ui->openBenchmarksButton->setVisible(page == ui->indexPage || page == ui->treesPage);
        statusBar()->setVisible(page == ui->indexPage);
    });
    connect(ui->openIndexButton, &QPushButton::clicked, this, [this]() {
        ui->screens->setCurrentWidget(ui->indexPage);
    });
    connect(ui->openTreesButton, &QPushButton::clicked, this, [this]() {
        ui->screens->setCurrentWidget(ui->treesPage);
    });
    connect(ui->openBenchmarksButton, &QPushButton::clicked, this, [this]() {
        const QWidget* page = ui->screens->currentWidget();
        if(page == ui->treesPage) ui->benchmarkPages->setCurrentWidget(ui->treeBenchmarksPage);
        else if(page == ui->indexPage) ui->benchmarkPages->setCurrentWidget(ui->indexBenchmarksPage);
        else return;
        ui->screens->setCurrentWidget(ui->benchmarksPage);
    });
    connect(ui->backButton, &QPushButton::clicked, this, [this]() {
        if(ui->screens->currentWidget() == ui->benchmarksPage) {
            const bool treeBenchmarks = ui->benchmarkPages->currentWidget() == ui->treeBenchmarksPage;
            ui->screens->setCurrentWidget(treeBenchmarks ? ui->treesPage : ui->indexPage);
            return;
        }
        ui->screens->setCurrentWidget(ui->startPage);
    });
    ui->bucketCountInput->setValidator(new QIntValidator(1, std::numeric_limits<int>::max(), ui->bucketCountInput));
    connect(ui->splitButton, &QPushButton::clicked, this, &MainWindow::onSplitButtonClicked);
    connect(ui->inputText, &QPlainTextEdit::textChanged, this, &MainWindow::invalidatePagination);
    connect(ui->selectTextFileButton, &QPushButton::clicked, this, [this]() {
        const QString filePath = QFileDialog::getOpenFileName(this, QStringLiteral("Выбрать текстовый файл"),
            QString{}, QStringLiteral("Текстовые файлы (*.txt)")); // Путь выбранного файла
        if(filePath.isEmpty()) return;
        QFile file(filePath); // Текстовый файл для чтения
        if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::warning(this, QStringLiteral("Ошибка чтения файла"), file.errorString());
            return;
        }
        QTextStream stream(&file); // Чтение текста в UTF-8 с поддержкой BOM
        stream.setEncoding(QStringConverter::Utf8);
        const QString text = stream.readAll(); // Полное содержимое файла
        if(stream.status() != QTextStream::Ok || file.error() != QFileDevice::NoError) {
            QMessageBox::warning(this, QStringLiteral("Ошибка чтения файла"), QStringLiteral("Не удалось прочитать текстовый файл."));
            return;
        }
        ui->inputText->setPlainText(text);
    });
    connect(ui->pageSizeSpinBox, &QSpinBox::valueChanged, this, &MainWindow::invalidatePagination);
    connect(ui->pageUnitComboBox, &QComboBox::currentIndexChanged, this, &MainWindow::invalidatePagination);
    connect(ui->buildIndexesButton, &QPushButton::clicked, this, &MainWindow::buildIndexes);
    connect(ui->indexTypeComboBox, &QComboBox::currentIndexChanged, this, &MainWindow::onIndexTypeChanged);
    connect(ui->bucketCountInput, &QLineEdit::textChanged, this, &MainWindow::invalidateIndexes);
    connect(ui->showIndexButton, &QPushButton::clicked, this, &MainWindow::showIndex);
    connect(ui->findWordButton, &QPushButton::clicked, this, &MainWindow::findWord);
    connect(ui->searchWordInput, &QLineEdit::textChanged, ui->searchOutput, &QPlainTextEdit::clear);
    connect(ui->caseSensitiveCheckBox, &QCheckBox::toggled, this, &MainWindow::onCaseModeChanged);
    ui->indexTable->horizontalHeader()->setStretchLastSection(true);
    setupBenchmarkUi();
    setupTreeBenchmarkUi();
    onIndexTypeChanged();
}

/* Освобождает объект интерфейса окна */
MainWindow::~MainWindow()
{
    if(benchmarkThread != nullptr) benchmarkThread->wait();
    if(treeBenchmarkThread != nullptr) treeBenchmarkThread->wait();
    delete ui;
}

/* Оставляет окно открытым до завершения текущего запуска */
void MainWindow::closeEvent(QCloseEvent* event)
{
    if(benchmarkThread != nullptr) {
        ui->benchmarkPages->setCurrentWidget(ui->indexBenchmarksPage);
        ui->benchmarkStatus->setText(QStringLiteral("Дождитесь завершения экспериментов и сохранения CSV."));
        event->ignore();
        return;
    }
    if(treeBenchmarkThread != nullptr) {
        ui->benchmarkPages->setCurrentWidget(ui->treeBenchmarksPage);
        ui->treeBenchmarkStatus->setText(QStringLiteral("Дождитесь завершения замеров деревьев."));
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

/* Настраивает параметры, навигацию, таблицу и график бенчмарков */
void MainWindow::setupBenchmarkUi()
{
    QDir projectDirectory(QCoreApplication::applicationDirPath()); // Папка проекта при запуске из каталога сборки
    while(!projectDirectory.exists(QStringLiteral("benchmark-data")) && projectDirectory.cdUp()) {}
    if(!projectDirectory.exists(QStringLiteral("benchmark-data"))) projectDirectory = QDir::current();
    ui->benchmarkDataDirectory->setText(projectDirectory.filePath(QStringLiteral("benchmark-data")));
    ui->benchmarkOutputDirectory->setText(projectDirectory.filePath(QStringLiteral("results")));
    ui->benchmarkSeed->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{1,10}")), ui->benchmarkSeed));

    const QStringList files = {"10_3_sym.txt", "10_4_sym.txt", "10_5_sym.txt", "10_6_sym.txt", "5x10_6_sym.txt", "10_7_sym.txt"}; // Основные тексты
    for(const QString& fileName : files) {
        QListWidgetItem* item = new QListWidgetItem(fileName, ui->benchmarkFiles); // Файл с возможностью выбора
        item->setCheckState(Qt::Checked);
    }

    ui->benchmarkSettingsButton->setCheckable(true);
    ui->benchmarkArrayButton->setCheckable(true);
    ui->benchmarkHashButton->setCheckable(true);
    ui->benchmarkListButton->setCheckable(true);
    ui->benchmarkBSTButton->setCheckable(true);
    ui->benchmarkAVLButton->setCheckable(true);
    ui->benchmarkAllButton->setCheckable(true);
    ui->benchmarkSettingsButton->setChecked(true);
    connect(ui->benchmarkSettingsButton, &QPushButton::clicked, this, [this]() {
        ui->benchmarkSections->setCurrentWidget(ui->benchmarkSettingsPage);
        ui->benchmarkSettingsButton->setChecked(true);
        ui->benchmarkArrayButton->setChecked(false);
        ui->benchmarkHashButton->setChecked(false);
        ui->benchmarkListButton->setChecked(false);
        ui->benchmarkBSTButton->setChecked(false);
        ui->benchmarkAVLButton->setChecked(false);
        ui->benchmarkAllButton->setChecked(false);
    });
    connect(ui->benchmarkArrayButton, &QPushButton::clicked, this, [this]() { showBenchmarkSection(BenchmarkSeries::SortedArray); });
    connect(ui->benchmarkHashButton, &QPushButton::clicked, this, [this]() { showBenchmarkSection(BenchmarkSeries::HashDictionary); });
    connect(ui->benchmarkListButton, &QPushButton::clicked, this, [this]() { showBenchmarkSection(BenchmarkSeries::SortedList); });
    connect(ui->benchmarkBSTButton, &QPushButton::clicked, this, [this]() { showBenchmarkSection(BenchmarkSeries::BSTDictionary); });
    connect(ui->benchmarkAVLButton, &QPushButton::clicked, this, [this]() { showBenchmarkSection(BenchmarkSeries::AVLDictionary); });
    connect(ui->benchmarkAllButton, &QPushButton::clicked, this, [this]() { showBenchmarkSection(BenchmarkSeries::All); });
    connect(ui->saveBenchmarkSettingsButton, &QPushButton::clicked, this, [this]() { applyBenchmarkSettings(); });
    connect(ui->runBenchmarkButton, &QPushButton::clicked, this, &MainWindow::startBenchmarks);
    connect(ui->benchmarkDataBrowse, &QPushButton::clicked, this, [this]() {
        const QString directory = QFileDialog::getExistingDirectory(this, QStringLiteral("Папка исходных текстов"), ui->benchmarkDataDirectory->text()); // Выбранная папка текстов
        if(!directory.isEmpty()) ui->benchmarkDataDirectory->setText(directory);
    });
    connect(ui->benchmarkOutputBrowse, &QPushButton::clicked, this, [this]() {
        const QString directory = QFileDialog::getExistingDirectory(this, QStringLiteral("Папка результатов"), ui->benchmarkOutputDirectory->text()); // Выбранная папка результатов
        if(!directory.isEmpty()) ui->benchmarkOutputDirectory->setText(directory);
    });
    connect(ui->openBenchmarkFolderButton, &QPushButton::clicked, this, [this]() {
        const int section = static_cast<int>(activeBenchmarkSeries); // Индекс открытого раздела
        const QString directory = QString::fromStdString(savedBenchmarkResults[section].directory.u8string()); // Папка CSV открытого раздела
        if(!directory.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(directory));
    });

    ui->benchmarkResultsTable->setColumnCount(19);
    ui->benchmarkResultsTable->setHorizontalHeaderLabels({
        QStringLiteral("Текст"), QStringLiteral("Структура"), QStringLiteral("Операция"), QStringLiteral("Метод"),
        QStringLiteral("Среднее, мс"), QStringLiteral("Медиана, мс"), QStringLiteral("Группа запросов"), QStringLiteral("Регистр"),
        QStringLiteral("Запросов"), QStringLiteral("Замеров"), QStringLiteral("Среднее, нс/запрос"), QStringLiteral("Медиана, нс/запрос"),
        QStringLiteral("Символов"), QStringLiteral("Слов"), QStringLiteral("Ключей"), QStringLiteral("Единица"),
        QStringLiteral("Размер страницы"), QStringLiteral("Корзин"), QStringLiteral("Seed")
    });
    ui->benchmarkResultsTable->horizontalHeader()->setDefaultSectionSize(130);

    benchmarkChart = new BenchmarkChart(ui->benchmarkGraphTab);
    ui->benchmarkChartLayout->addWidget(benchmarkChart, 1);
    // Меняет вид графика с сохранением результатов и выбранных фильтров
    connect(ui->benchmarkChartView, &QComboBox::currentIndexChanged, this, [this](int index) {
        benchmarkChart->setView(index == 1 ? BenchmarkChart::View::GroupedBars : BenchmarkChart::View::Line);
    });
    connect(ui->benchmarkChartOperation, &QComboBox::currentIndexChanged, this, &MainWindow::showBenchmarkChart);
    connect(ui->benchmarkChartCaseMode, &QComboBox::currentIndexChanged, this, &MainWindow::showBenchmarkChart);
    connect(ui->benchmarkChartQueryGroup, &QComboBox::currentIndexChanged, this, &MainWindow::showBenchmarkChart);
    showBenchmarkChart();
}

/* Проверяет введённые параметры и передаёт их модулю бенчмарков */
bool MainWindow::applyBenchmarkSettings()
{
    try {
        BenchmarkSettings settings; // Параметры из формы GUI
        settings.series = activeBenchmarkSeries;
        settings.MeasurementCount = ui->benchmarkMeasurementCount->value();
        settings.queriesPerGroup = ui->benchmarkQueriesPerGroup->value();
        settings.pageSize = ui->benchmarkPageSize->value();
        settings.unit = ui->benchmarkPageUnit->currentIndex() == 0 ? PageUnit::Words : PageUnit::Characters;
        bool validSeed = false; // Корректность целочисленного значения seed
        const qulonglong seed = ui->benchmarkSeed->text().toULongLong(&validSeed); // Seed до проверки диапазона unsigned int
        if(!validSeed || !ui->benchmarkSeed->hasAcceptableInput() || seed > std::numeric_limits<unsigned int>::max()) {
            throw InvalidArgument("MainWindow::applyBenchmarkSettings - Seed должен быть целым числом от 0 до 4294967295");
        }
        settings.seed = static_cast<unsigned int>(seed);
        if(ui->benchmarkDataDirectory->text().trimmed().isEmpty() || ui->benchmarkOutputDirectory->text().trimmed().isEmpty()) {
            throw InvalidArgument("MainWindow::applyBenchmarkSettings - Укажите папки текстов и результатов");
        }
        const QString dataDirectory = QDir(ui->benchmarkDataDirectory->text()).absolutePath(); // Абсолютный путь исходных текстов
        const QString outputDirectory = QDir(ui->benchmarkOutputDirectory->text()).absolutePath(); // Абсолютный путь результатов
        if(!QDir(dataDirectory).exists()) throw InvalidArgument("MainWindow::applyBenchmarkSettings - Папка исходных текстов не существует");
        settings.dataDirectory = std::filesystem::u8path(dataDirectory.toUtf8().constData());
        settings.outputDirectory = std::filesystem::u8path(outputDirectory.toUtf8().constData());
        for(int i = 0; i < ui->benchmarkFiles->count(); ++i) {
            const QListWidgetItem* item = ui->benchmarkFiles->item(i); // Текущий файл списка
            if(item->checkState() == Qt::Checked) settings.files.Append(item->text().toStdString());
        }
        if(settings.files.GetLength() == 0) throw InvalidArgument("MainWindow::applyBenchmarkSettings - Выберите хотя бы один текст");
        SetBenchmarkSettings(settings);
        guiBenchmarkSettings = settings;
        ui->benchmarkSettingsStatus->setText(QStringLiteral("Параметры сохранены. Выбрано текстов: %1. Смешанных запросов: %2.")
            .arg(settings.files.GetLength()).arg(settings.queriesPerGroup * 2));
        return true;
    } catch(const std::exception& error) {
        ui->benchmarkSettingsStatus->setText(QString::fromUtf8(error.what()));
        ui->benchmarkSettingsButton->click();
        return false;
    }
}

/* Открывает раздел выбранной серии, сохраняя результаты остальных разделов */
void MainWindow::showBenchmarkSection(BenchmarkSeries series)
{
    activeBenchmarkSeries = series;
    ui->benchmarkSettingsButton->setChecked(false);
    ui->benchmarkArrayButton->setChecked(series == BenchmarkSeries::SortedArray);
    ui->benchmarkHashButton->setChecked(series == BenchmarkSeries::HashDictionary);
    ui->benchmarkListButton->setChecked(series == BenchmarkSeries::SortedList);
    ui->benchmarkBSTButton->setChecked(series == BenchmarkSeries::BSTDictionary);
    ui->benchmarkAVLButton->setChecked(series == BenchmarkSeries::AVLDictionary);
    ui->benchmarkAllButton->setChecked(series == BenchmarkSeries::All);
    ui->benchmarkSections->setCurrentWidget(ui->benchmarkExperimentPage);
    if(series == BenchmarkSeries::SortedArray) {
        ui->benchmarkExperimentTitle->setText(QStringLiteral("Эксперименты SortedArray"));
        ui->benchmarkExperimentDescription->setText(QStringLiteral("Построение и поиск Half / Golden по трём группам запросов. Оба режима регистра: 14 экспериментов на текст."));
    } else if(series == BenchmarkSeries::HashDictionary) {
        ui->benchmarkExperimentTitle->setText(QStringLiteral("Эксперименты HashDictionary"));
        ui->benchmarkExperimentDescription->setText(QStringLiteral("Построение и поиск по трём группам запросов. Число корзин равно числу уникальных ключей. Оба режима регистра: 8 экспериментов на текст."));
    } else if(series == BenchmarkSeries::SortedList) {
        ui->benchmarkExperimentTitle->setText(QStringLiteral("Эксперименты SortedList"));
        ui->benchmarkExperimentDescription->setText(QStringLiteral("Построение и линейный поиск по трём группам запросов. Оба режима регистра: 8 экспериментов на текст."));
    } else if(series == BenchmarkSeries::BSTDictionary) {
        ui->benchmarkExperimentTitle->setText(QStringLiteral("Словарь на BST — TreeDictionary"));
        ui->benchmarkExperimentDescription->setText(QStringLiteral("Построение и поиск в BST по трём группам запросов. Оба режима регистра: 8 экспериментов на текст."));
    } else if(series == BenchmarkSeries::AVLDictionary) {
        ui->benchmarkExperimentTitle->setText(QStringLiteral("Словарь на AVL — TreeDictionary"));
        ui->benchmarkExperimentDescription->setText(QStringLiteral("Построение и поиск в AVL по трём группам запросов. Оба режима регистра: 8 экспериментов на текст."));
    } else {
        ui->benchmarkExperimentTitle->setText(QStringLiteral("Все структуры сразу"));
        ui->benchmarkExperimentDescription->setText(QStringLiteral("SortedArray, HashDictionary, SortedList и TreeDictionary на BST и AVL в обоих режимах регистра: 46 экспериментов на текст, 276 для всех шести текстов."));
    }
    showBenchmarkResults();
}

/* Запускает бенчмарки в рабочем потоке, не блокируя события окна */
void MainWindow::startBenchmarks()
{
    if(benchmarkThread != nullptr || treeBenchmarkThread != nullptr || !applyBenchmarkSettings()) return;
    const int section = static_cast<int>(activeBenchmarkSeries); // Раздел, в котором запущена серия
    const std::filesystem::path previousDirectory = GetBenchmarkResults().directory; // Папка предыдущего запуска модуля
    benchmarkError.clear();
    ui->benchmarkNavigation->setEnabled(false);
    ui->backButton->setEnabled(false);
    ui->runBenchmarkButton->setEnabled(false);
    ui->runTreeBenchmarkButton->setEnabled(false);
    ui->openBenchmarkFolderButton->setEnabled(false);
    ui->benchmarkProgress->show();
    ui->benchmarkResultsTable->setRowCount(0);
    ui->benchmarkNotes->hide();
    ui->benchmarkStatus->setText(QStringLiteral("Выполняются подготовка, проверки и замеры. CSV сохраняются после каждого эксперимента."));
    ui->benchmarkCsvPath->setText(QStringLiteral("Папка нового запуска появится после завершения"));

    benchmarkThread = QThread::create([this]() {
        try { RunBenchmarks(); }
        catch(const std::exception& error) { benchmarkError = error.what(); }
        catch(...) { benchmarkError = "Неизвестная ошибка при выполнении бенчмарков"; }
    });
    benchmarkThread->setParent(this);
    connect(benchmarkThread, &QThread::finished, this, [this, section, previousDirectory]() {
        const BenchmarkRunResults& results = GetBenchmarkResults(); // Доступ только после завершения рабочего потока
        const bool newRun = results.directory != previousDirectory; // Успела ли создаться новая папка запуска
        if(newRun) savedBenchmarkResults[section] = results;
        if(benchmarkError.empty()) {
            benchmarkMessages[section] = QStringLiteral("Завершено. Сохранено экспериментов: %1. Сообщений о пропусках: %2.")
                .arg(results.experiments.GetLength()).arg(results.messages.GetLength());
        } else {
            benchmarkMessages[section] = QStringLiteral("Ошибка: %1").arg(QString::fromStdString(benchmarkError));
            if(newRun) benchmarkMessages[section] += QStringLiteral(" Сохранено экспериментов: %1.").arg(results.experiments.GetLength());
            else if(savedBenchmarkResults[section].experiments.GetLength() > 0) benchmarkMessages[section] += QStringLiteral(" Показаны результаты предыдущего запуска.");
        }
        benchmarkThread = nullptr;
        ui->benchmarkNavigation->setEnabled(true);
        ui->backButton->setEnabled(true);
        ui->runBenchmarkButton->setEnabled(true);
        ui->runTreeBenchmarkButton->setEnabled(true);
        ui->benchmarkProgress->hide();
        showBenchmarkResults();
    });
    connect(benchmarkThread, &QThread::finished, benchmarkThread, &QObject::deleteLater);
    showBenchmarkChart();
    benchmarkThread->start();
}

/* Показывает таблицу и график сохранённых результатов открытого раздела */
void MainWindow::showBenchmarkResults()
{
    const int section = static_cast<int>(activeBenchmarkSeries); // Индекс открытого раздела
    const BenchmarkRunResults& results = savedBenchmarkResults[section]; // Результаты последнего запуска этого раздела
    ui->benchmarkStatus->setText(benchmarkMessages[section].isEmpty() ? QStringLiteral("Эксперименты ещё не запускались") : benchmarkMessages[section]);
    ui->benchmarkCsvPath->setText(results.directory.empty() ? QStringLiteral("Папка CSV появится после запуска")
        : QStringLiteral("CSV: %1").arg(QString::fromStdString(results.directory.u8string())));
    ui->openBenchmarkFolderButton->setEnabled(!results.directory.empty());
    ui->benchmarkResultsTable->setSortingEnabled(false);
    ui->benchmarkResultsTable->setRowCount(results.experiments.GetLength());
    for(int row = 0; row < results.experiments.GetLength(); ++row) {
        const BenchmarkResult& result = results.experiments[row]; // Текущий завершённый эксперимент
        const BenchmarkExperiment& experiment = result.experiment; // Параметры строки таблицы
        const bool isSearch = experiment.operation == "Search"; // Нужны ли значения времени на запрос
        const QList<QVariant> values = {
            QString::fromStdString(experiment.fileName), QString::fromStdString(experiment.structure),
            isSearch ? QStringLiteral("Поиск") : QStringLiteral("Построение"), QString::fromStdString(experiment.searchMethod),
            result.statistics.meanMilliseconds, result.statistics.medianMilliseconds,
            experiment.queryGroup.empty() ? QString() : (experiment.queryGroup == "existedKeys" ? QStringLiteral("Существующие")
                : (experiment.queryGroup == "missedKeys" ? QStringLiteral("Отсутствующие") : QStringLiteral("Смешанные"))),
            experiment.mode == CaseMode::Depend ? QStringLiteral("С учётом") : QStringLiteral("Без учёта"),
            experiment.queryCount, result.times.GetLength(),
            isSearch ? QVariant(result.statistics.meanMilliseconds * 1000000 / experiment.queryCount) : QVariant(),
            isSearch ? QVariant(result.statistics.medianMilliseconds * 1000000 / experiment.queryCount) : QVariant(),
            experiment.characterCount, experiment.wordCount, experiment.uniqueKeys,
            experiment.unit == PageUnit::Words ? QStringLiteral("Слова") : QStringLiteral("Символы"), experiment.pageSize,
            experiment.bucketCount, experiment.seed
        }; // Значения столбцов с сохранением числовых типов
        for(int column = 0; column < values.size(); ++column) {
            QTableWidgetItem* item = new QTableWidgetItem; // Ячейка таблицы результатов
            item->setData(Qt::DisplayRole, values[column]);
            ui->benchmarkResultsTable->setItem(row, column, item);
        }
    }
    ui->benchmarkResultsTable->resizeColumnsToContents();
    ui->benchmarkResultsTable->setSortingEnabled(true);
    QStringList messages; // Причины пропуска отдельных текстов и режимов
    for(int i = 0; i < results.messages.GetLength(); ++i) messages.append(QString::fromStdString(results.messages[i]));
    ui->benchmarkNotes->setPlainText(messages.join('\n'));
    ui->benchmarkNotes->setVisible(!messages.isEmpty());
    showBenchmarkChart();
}

/* Обновляет график по сохранённым замерам и переключателям открытого раздела */
void MainWindow::showBenchmarkChart()
{
    const bool search = ui->benchmarkChartOperation->currentIndex() == 1;
    ui->benchmarkChartQueryGroup->setVisible(search);
    if(benchmarkThread != nullptr) {
        benchmarkChart->showEmptyMessage(QStringLiteral("Выполняются замеры…"));
        return;
    }

    const CaseMode mode = ui->benchmarkChartCaseMode->currentIndex() == 0 ? CaseMode::Depend : CaseMode::NotDepend;
    const int group = ui->benchmarkChartQueryGroup->currentIndex();
    const char* queryGroup = group == 1 ? "missedKeys" : (group == 2 ? "mixedKeys" : "existedKeys");
    const int section = static_cast<int>(activeBenchmarkSeries);
    benchmarkChart->setResults(savedBenchmarkResults[section], search, mode, queryGroup);
}

/* Возвращает название операции для таблицы и переключателя графика */
static QString treeBenchmarkOperationLabel(TreeBenchmarkOperation operation)
{
    switch(operation) {
        case TreeBenchmarkOperation::Build: return QStringLiteral("Построение");
        case TreeBenchmarkOperation::Search: return QStringLiteral("Поиск");
        case TreeBenchmarkOperation::Remove: return QStringLiteral("Удаление");
    }
    return {};
}

/* Настраивает таблицу, график и запуск замеров деревьев */
void MainWindow::setupTreeBenchmarkUi()
{
    ui->treeBenchmarkResultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    treeBenchmarkChart = new BenchmarkChart(ui->treeBenchmarkGraphTab);
    treeBenchmarkChart->setObjectName(QStringLiteral("treeBenchmarkChart"));
    treeBenchmarkChart->setAccessibleName(QStringLiteral("График времени работы BST и AVL"));
    ui->treeBenchmarkChartLayout->addWidget(treeBenchmarkChart, 1);
    for(auto operation : {TreeBenchmarkOperation::Build, TreeBenchmarkOperation::Search, TreeBenchmarkOperation::Remove}) {
        ui->treeBenchmarkChartOperation->addItem(treeBenchmarkOperationLabel(operation), static_cast<int>(operation));
    }

    connect(ui->runTreeBenchmarkButton, &QPushButton::clicked, this, &MainWindow::startTreeBenchmarks);
    connect(ui->treeBenchmarkChartOperation, &QComboBox::currentIndexChanged, this, &MainWindow::showTreeBenchmarkChart);
    showTreeBenchmarkChart();
}

/* Запускает замеры деревьев в рабочем потоке и передаёт результат в GUI */
void MainWindow::startTreeBenchmarks()
{
    if(benchmarkThread != nullptr || treeBenchmarkThread != nullptr) return;

    TreeBenchmarkSettings settings;
    if(ui->treeBenchmarkSize10000->isChecked()) settings.sizes.Append(10'000);
    if(ui->treeBenchmarkSize100000->isChecked()) settings.sizes.Append(100'000);
    if(ui->treeBenchmarkSize1000000->isChecked()) settings.sizes.Append(1'000'000);
    if(settings.sizes.GetLength() == 0) {
        ui->treeBenchmarkStatus->setText(QStringLiteral("Выберите хотя бы один размер дерева."));
        return;
    }
    settings.MeasurementCount = ui->treeBenchmarkMeasurementCount->value();

    struct TreeBenchmarkRun {
        DynamicArray<TreeBenchmarkResult> results;
        QString error;
    };
    const auto run = std::make_shared<TreeBenchmarkRun>();
    ui->treeBenchmarkSettings->setEnabled(false);
    ui->runBenchmarkButton->setEnabled(false);
    ui->backButton->setEnabled(false);
    ui->treeBenchmarkStatus->setText(QStringLiteral("Выполняются замеры BST и AVL…"));

    treeBenchmarkThread = QThread::create([settings, run]() {
        try { run->results = RunTreeBenchmarks(settings); }
        catch(const std::exception& error) { run->error = QString::fromUtf8(error.what()); }
        catch(...) { run->error = QStringLiteral("Неизвестная ошибка при выполнении замеров деревьев."); }
    });
    treeBenchmarkThread->setParent(this);
    connect(treeBenchmarkThread, &QThread::finished, this, [this, run]() {
        treeBenchmarkThread = nullptr;
        ui->treeBenchmarkSettings->setEnabled(true);
        ui->runBenchmarkButton->setEnabled(true);
        ui->backButton->setEnabled(true);

        if(!run->error.isEmpty()) {
            ui->treeBenchmarkStatus->setText(QStringLiteral("Ошибка замеров. %1").arg(run->error));
            return;
        }
        treeBenchmarkResults = std::move(run->results);
        showTreeBenchmarkResults();
        ui->treeBenchmarkStatus->setText(QStringLiteral("Замеры завершены."));
    });
    connect(treeBenchmarkThread, &QThread::finished, treeBenchmarkThread, &QObject::deleteLater);
    treeBenchmarkThread->start();
}

/* Заполняет таблицу и обновляет график по завершённым замерам деревьев */
void MainWindow::showTreeBenchmarkResults()
{
    QTableWidget* table = ui->treeBenchmarkResultsTable;
    table->setSortingEnabled(false);
    table->setRowCount(treeBenchmarkResults.GetLength());
    for(int row = 0; row < treeBenchmarkResults.GetLength(); ++row) {
        const auto& result = treeBenchmarkResults[row];
        const QList<QVariant> values = {
            result.nodeCount,
            result.treeType == TreeBenchmarkType::BST ? QStringLiteral("BST") : QStringLiteral("AVL"),
            treeBenchmarkOperationLabel(result.operation), result.MeasurementCount,
            result.meanMilliseconds, result.medianMilliseconds
        };
        for(int column = 0; column < values.size(); ++column) {
            QTableWidgetItem* item = new QTableWidgetItem;
            item->setData(Qt::DisplayRole, values[column]);
            table->setItem(row, column, item);
        }
    }
    table->setSortingEnabled(true);
    showTreeBenchmarkChart();
}

/* Показывает две серии для выбранной операции */
void MainWindow::showTreeBenchmarkChart()
{
    const auto operation = static_cast<TreeBenchmarkOperation>(ui->treeBenchmarkChartOperation->currentData().toInt());
    treeBenchmarkChart->setTreeResults(treeBenchmarkResults, operation);
}

/* Разбивает введённый текст по выбранным настройкам, сохраняет и показывает страницы */
void MainWindow::onSplitButtonClicked()
{
    QString text = ui->inputText->toPlainText();

    if(text.trimmed().isEmpty()) {
        ui->pagesOutput->setPlainText(QStringLiteral("Введите текст."));
        return;
    }

    const int pageSize = ui->pageSizeSpinBox->value();
    const PageUnit unit = ui->pageUnitComboBox->currentIndex() == 0 ? PageUnit::Words : PageUnit::Characters;
    paginationResult = SplitIntoPages(text.toStdString(), pageSize, unit);
    updateActionAvailability();
    showPages();
}

/* Сбрасывает страницы и указатели при изменении текста или параметров разбиения */
void MainWindow::invalidatePagination()
{
    paginationResult = PaginationResult{};
    invalidateIndexes();
    ui->pagesOutput->clear();
}

/* Строит два указателя выбранной структуры для разных режимов учёта регистра */
void MainWindow::buildIndexes()
{
    if(paginationResult.pages.GetLength() == 0) {
        statusBar()->showMessage(QStringLiteral("Сначала разбейте текст на страницы."), 4000);
        return;
    }

    const DynamicArray<KeyValue<std::string, DynamicArray<int>>>& wordPages = paginationResult.wordPages; // Записи исходного текста
    const int indexType = ui->indexTypeComboBox->currentIndex();
    try {
        if(indexType == 0) {
            indexes = CaseIndexes<ArrayIndex>{
                BuildIndex(wordPages, CaseMode::Depend, ArrayIndexTag{}),
                BuildIndex(wordPages, CaseMode::NotDepend, ArrayIndexTag{})
            };
        } else if(indexType == 1) {
            indexes = CaseIndexes<ListIndex>{
                BuildIndex(wordPages, CaseMode::Depend, ListIndexTag{}),
                BuildIndex(wordPages, CaseMode::NotDepend, ListIndexTag{})
            };
        } else if(indexType == 3) {
            indexes = CaseIndexes<BSTIndex>{
                BuildIndex(wordPages, CaseMode::Depend, BSTIndexTag{}),
                BuildIndex(wordPages, CaseMode::NotDepend, BSTIndexTag{})
            };
        } else if(indexType == 4) {
            indexes = CaseIndexes<AVLIndex>{
                BuildIndex(wordPages, CaseMode::Depend, AVLIndexTag{}),
                BuildIndex(wordPages, CaseMode::NotDepend, AVLIndexTag{})
            };
        } else {
            if(!ui->bucketCountInput->hasAcceptableInput()) {
                statusBar()->showMessage(QStringLiteral("Введите положительное целое число корзин."), 4000);
                return;
            }

            const QLocale locale = ui->bucketCountInput->validator()->locale();
            const int bucketCount = locale.toInt(ui->bucketCountInput->text());
            indexes = CaseIndexes<HashIndex>{
                BuildIndex(wordPages, bucketCount, CaseMode::Depend, HashIndexTag{}),
                BuildIndex(wordPages, bucketCount, CaseMode::NotDepend, HashIndexTag{})
            };
        }
    } catch(const std::bad_alloc&) {
        statusBar()->showMessage(QStringLiteral("Недостаточно памяти для построения указателей."), 5000);
        return;
    }

    updateActionAvailability();
    statusBar()->showMessage(QStringLiteral("Построены указатели с учётом регистра и без него."));
}

/* Обновляет поле числа корзин и сбрасывает указатели при смене структуры */
void MainWindow::onIndexTypeChanged()
{
    const bool hashSelected = ui->indexTypeComboBox->currentIndex() == 2;
    ui->bucketCountLabel->setVisible(hashSelected);
    ui->bucketCountInput->setVisible(hashSelected);
    invalidateIndexes();
}

/* Сбрасывает оба указателя, таблицу и результат поиска */
void MainWindow::invalidateIndexes()
{
    if(!std::holds_alternative<std::monostate>(indexes)) {
        indexes = std::monostate{};
        ui->indexTable->setRowCount(0);
        ui->searchOutput->clear();
        statusBar()->clearMessage();
    }

    updateActionAvailability();
}

/* Обновляет доступность команд с учётом текста, страниц, указателей и числа корзин */
void MainWindow::updateActionAvailability()
{
    const bool hasText = !ui->inputText->toPlainText().trimmed().isEmpty();
    const bool hasPages = paginationResult.pages.GetLength() > 0;
    const bool hasIndexes = !std::holds_alternative<std::monostate>(indexes);
    const bool hashSelected = ui->indexTypeComboBox->currentIndex() == 2;
    const bool canBuild = hasPages && (!hashSelected || ui->bucketCountInput->hasAcceptableInput());

    ui->splitButton->setEnabled(hasText);
    ui->buildIndexesButton->setEnabled(canBuild);
    ui->showIndexButton->setEnabled(hasIndexes);
    ui->findWordButton->setEnabled(hasIndexes);
}

/* Выводит слова и номера страниц из указателя выбранного режима */
void MainWindow::showIndex()
{
    struct Row {
        QString word; // Слово для отображения в таблице
        const DynamicArray<int>* pages = nullptr; // Невладеющий указатель на страницы исходного указателя
        const QCollator* collator = nullptr; // Общее правило сравнения строк

        bool operator<(const Row& other) const {
            const int order = collator->compare(word, other.word); // Сравнение без учёта регистра
            return order == 0 ? word < other.word : order < 0;
        }

        bool operator==(const Row& other) const {
            return word == other.word;
        }
    };

    QCollator collator; // Правило алфавитного сравнения для всех строк
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    const bool caseSensitive = ui->caseSensitiveCheckBox->isChecked(); // Выбранный режим регистра
    SortedArray<Row> rows; // Строки автоматически упорядочиваются при добавлении
    UniquePtr<Iterator<KeyValue<std::string, DynamicArray<int>>>> iterator; // Общий обход списка и словарей
    if(const CaseIndexes<ArrayIndex>* arrayIndexes = std::get_if<CaseIndexes<ArrayIndex>>(&indexes)) {
        const ArrayIndex& index = caseSensitive ? arrayIndexes->depend : arrayIndexes->notDepend; // Исходный указатель на массиве
        for(int i = 0; i < index.GetLength(); ++i) {
            const KeyValue<std::string, DynamicArray<int>>& entry = index[i]; // Текущая запись указателя
            rows.Add({QString::fromStdString(entry.key), &entry.value, &collator});
        }
    } else if(const CaseIndexes<HashIndex>* hashIndexes = std::get_if<CaseIndexes<HashIndex>>(&indexes)) {
        iterator = (caseSensitive ? hashIndexes->depend : hashIndexes->notDepend).GetIterator();
    } else if(const CaseIndexes<ListIndex>* listIndexes = std::get_if<CaseIndexes<ListIndex>>(&indexes)) {
        iterator = (caseSensitive ? listIndexes->depend : listIndexes->notDepend).GetIterator();
    } else if(const CaseIndexes<BSTIndex>* bstIndexes = std::get_if<CaseIndexes<BSTIndex>>(&indexes)) {
        iterator = (caseSensitive ? bstIndexes->depend : bstIndexes->notDepend).GetIterator();
    } else if(const CaseIndexes<AVLIndex>* avlIndexes = std::get_if<CaseIndexes<AVLIndex>>(&indexes)) {
        iterator = (caseSensitive ? avlIndexes->depend : avlIndexes->notDepend).GetIterator();
    } else {
        statusBar()->showMessage(QStringLiteral("Сначала постройте указатели."), 4000);
        return;
    }

    while(iterator && iterator->HasNext()) {
        const KeyValue<std::string, DynamicArray<int>>& entry = iterator->Next(); // Текущая запись списка или словаря
        rows.Add({QString::fromStdString(entry.key), &entry.value, &collator});
    }

    const int rowCount = rows.GetLength(); // Число отображаемых слов
    ui->indexTable->setRowCount(rowCount);
    for(int i = 0; i < rowCount; ++i) {
        ui->indexTable->setItem(i, 0, new QTableWidgetItem(rows[i].word));
        ui->indexTable->setItem(i, 1, new QTableWidgetItem(formatPageNumbers(*rows[i].pages)));
    }

    statusBar()->showMessage(QStringLiteral("Слов в указателе: %1").arg(rowCount), 4000);
}

/* Нормализует запрос и ищет страницы слова в готовом указателе выбранного режима */
void MainWindow::findWord()
{
    if(std::holds_alternative<std::monostate>(indexes)) {
        statusBar()->showMessage(QStringLiteral("Сначала постройте указатели."), 4000);
        return;
    }

    std::istringstream input(ui->searchWordInput->text().toStdString());
    std::string word;
    std::string extra;
    if(!(input >> word) || (input >> extra)) {
        ui->searchOutput->setPlainText(QStringLiteral("Введите одно слово."));
        return;
    }

    const bool caseSensitive = ui->caseSensitiveCheckBox->isChecked();
    const CaseMode mode = caseSensitive ? CaseMode::Depend : CaseMode::NotDepend;
    const std::string key = NormalizeWord(word, mode);
    if(key.empty()) {
        ui->searchOutput->setPlainText(QStringLiteral("Введите одно слово."));
        return;
    }

    const KeyValue<std::string, DynamicArray<int>> entry{key, {}}; // Запрос для последовательностей
    const DynamicArray<int>* pages = nullptr; // Страницы найденного слова
    const IDictionary<std::string, DynamicArray<int>>* dictionary = nullptr; // Выбранный словарь, включая оба TreeDictionary
    if(const CaseIndexes<ArrayIndex>* arrayIndexes = std::get_if<CaseIndexes<ArrayIndex>>(&indexes)) {
        const ArrayIndex& index = caseSensitive ? arrayIndexes->depend : arrayIndexes->notDepend; // Указатель на массиве
        const int position = index.Index(entry); // Позиция найденного слова
        if(position >= 0) pages = &index[position].value;
    } else if(const CaseIndexes<HashIndex>* hashIndexes = std::get_if<CaseIndexes<HashIndex>>(&indexes)) {
        dictionary = &(caseSensitive ? hashIndexes->depend : hashIndexes->notDepend);
    } else if(const CaseIndexes<ListIndex>* listIndexes = std::get_if<CaseIndexes<ListIndex>>(&indexes)) {
        const ListIndex& index = caseSensitive ? listIndexes->depend : listIndexes->notDepend; // Указатель на списке
        const int position = index.Index(entry); // Позиция найденного слова
        if(position >= 0) pages = &index[position].value;
    } else if(const CaseIndexes<BSTIndex>* bstIndexes = std::get_if<CaseIndexes<BSTIndex>>(&indexes)) {
        dictionary = &(caseSensitive ? bstIndexes->depend : bstIndexes->notDepend);
    } else if(const CaseIndexes<AVLIndex>* avlIndexes = std::get_if<CaseIndexes<AVLIndex>>(&indexes)) {
        dictionary = &(caseSensitive ? avlIndexes->depend : avlIndexes->notDepend);
    }
    if(dictionary != nullptr && dictionary->ContainsKey(key)) pages = &dictionary->Get(key);

    if(pages == nullptr) {
        ui->searchOutput->setPlainText(QStringLiteral("Слово не найдено"));
        return;
    }

    ui->searchOutput->setPlainText(QStringLiteral("Страницы: %1").arg(formatPageNumbers(*pages)));
}

/* Сбрасывает результат поиска и обновляет открытую таблицу при смене режима регистра */
void MainWindow::onCaseModeChanged()
{
    ui->searchOutput->clear();
    if(ui->indexTable->rowCount() > 0) showIndex();
}

/* Выводит сохранённые страницы в порядке их номеров */
void MainWindow::showPages()
{
    const auto& pages = paginationResult.pages;
    if(pages.GetLength() == 0) {
        ui->pagesOutput->setPlainText(QStringLiteral("Сначала разбейте текст на страницы."));
        return;
    }

    QString output;
    for(int i = 0; i < pages.GetLength(); ++i) {
        if(i > 0) output += '\n';
        output += QStringLiteral("Страница %1:").arg(i + 1);

        for(int j = 0; j < pages[i].GetLength(); ++j) {
            output += ' ';
            output += QString::fromStdString(pages[i][j]);
        }
    }

    ui->pagesOutput->setPlainText(output);
}

