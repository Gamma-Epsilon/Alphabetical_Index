#ifndef BENCHMARKCHART_H
#define BENCHMARKCHART_H

#include <QFontMetrics>
#include <QLocale>
#include <QPainter>
#include <QPolygonF>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

#include "Benchmarks/IndexBenchmarks.hpp"
#include "Benchmarks/TreeBenchmarks.hpp"

class BenchmarkChart : public QWidget
{
public:
    enum class View { Line, GroupedBars };

    /* Настраивает область графика для размещения во вкладке */
    explicit BenchmarkChart(QWidget* parent) : QWidget(parent)
    {
        setMinimumHeight(230);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setAccessibleName(QStringLiteral("График времени работы указателей"));
    }

    /* Меняет способ отображения тех же замеров */
    void setView(View selectedView)
    {
        view = selectedView;
        update();
    }

    /* Отбирает измеренные значения для выбранной операции, регистра и группы запросов */
    void setResults(const BenchmarkRunResults& results, bool search, CaseMode mode, const char* queryGroup)
    {
        horizontalAxisTitle = QStringLiteral("Число символов в тексте (логарифмическая шкала)");
        verticalTitle = search ? QStringLiteral("Медианное время на запрос, нс")
                               : QStringLiteral("Медианное время построения, мс");
        if(search) {
            series = {
                {"Half", QStringLiteral("Деление пополам"), QColor(37, 99, 215), Qt::SolidLine},
                {"Golden", QStringLiteral("Золотое сечение"), QColor(158, 74, 175), Qt::DashLine},
                {"Hash", QStringLiteral("Поиск в хеш-таблице"), QColor(0, 130, 105), Qt::DotLine},
                {"Linear", QStringLiteral("Линейный поиск в списке"), QColor(185, 83, 24), Qt::DashDotLine},
                {"BST", QStringLiteral("Поиск в BST"), QColor(178, 49, 71), Qt::DashDotDotLine},
                {"AVL", QStringLiteral("Поиск в AVL"), QColor(0, 137, 180), Qt::SolidLine}
            };
        } else {
            series = {
                {"SortedArray", QStringLiteral("Отсортированный массив"), QColor(37, 99, 215), Qt::SolidLine},
                {"HashDictionary", QStringLiteral("Хеш-таблица"), QColor(0, 130, 105), Qt::DashLine},
                {"SortedList", QStringLiteral("Отсортированный список"), QColor(185, 83, 24), Qt::DashDotLine},
                {"BSTDictionary", QStringLiteral("Словарь на BST"), QColor(178, 49, 71), Qt::DashDotDotLine},
                {"AVLDictionary", QStringLiteral("Словарь на AVL"), QColor(0, 137, 180), Qt::DotLine}
            };
        }

        samples.clear();
        for(int i = 0; i < results.experiments.GetLength(); ++i) {
            const auto& result = results.experiments[i];
            const auto& experiment = result.experiment;
            if(experiment.mode != mode || experiment.characterCount <= 0) continue;
            if(experiment.operation != (search ? "Search" : "Build")) continue;
            if(search && (experiment.queryGroup != queryGroup || experiment.queryCount <= 0)) continue;

            const auto& key = search ? experiment.searchMethod : experiment.structure;
            const auto line = std::find_if(series.cbegin(), series.cend(), [&](const Series& entry) {
                return key == entry.key;
            });
            if(line == series.cend()) continue;

            const auto index = static_cast<std::size_t>(line - series.cbegin());
            const QString fileName = QString::fromStdString(experiment.fileName);
            auto sample = std::find_if(samples.begin(), samples.end(), [&](const Sample& entry) {
                return entry.fileName == fileName;
            });
            if(sample == samples.end()) {
                samples.push_back({fileName, experiment.characterCount, std::vector<std::optional<double>>(series.size())});
                sample = samples.end() - 1;
            }

            const double median = result.statistics.medianMilliseconds;
            sample->times[index] = search ? median * 1'000'000.0 / experiment.queryCount : median;
        }

        finishResults(results.experiments.GetLength() == 0);
    }

    /* Показывает медианное время выбранной операции BST и AVL по числу узлов */
    void setTreeResults(const DynamicArray<TreeBenchmarkResult>& results, TreeBenchmarkOperation operation)
    {
        horizontalAxisTitle = QStringLiteral("Число узлов (логарифмическая шкала)");
        verticalTitle = QStringLiteral("Медианное время полного замера, мс");
        series = {
            {"BST", QStringLiteral("BST"), QColor(37, 99, 215), Qt::SolidLine},
            {"AVL", QStringLiteral("AVL"), QColor(178, 49, 71), Qt::DashLine}
        };

        samples.clear();
        for(int i = 0; i < results.GetLength(); ++i) {
            const auto& result = results[i];
            if(result.operation != operation || result.nodeCount <= 0) continue;

            auto sample = std::find_if(samples.begin(), samples.end(), [&](const Sample& entry) {
                return entry.size == result.nodeCount;
            });
            if(sample == samples.end()) {
                samples.push_back({{}, result.nodeCount, std::vector<std::optional<double>>(series.size())});
                sample = samples.end() - 1;
            }
            const std::size_t index = result.treeType == TreeBenchmarkType::BST ? 0 : 1;
            sample->times[index] = result.medianMilliseconds;
        }
        finishResults(results.GetLength() == 0);
    }

    /* Очищает график и показывает состояние текущего запуска */
    void showEmptyMessage(const QString& message)
    {
        samples.clear();
        visibleSeries.clear();
        emptyMessage = message;
        update();
    }

protected:
    /* Рисует выбранный вид графика со шкалами и легендой внизу */
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), palette().base());
        const QColor textColor = palette().color(QPalette::Text);
        painter.setPen(textColor);
        const int padding = 12;
        const QRect content = rect().adjusted(padding, padding, -padding, -padding);
        if(samples.empty()) {
            painter.drawText(content, Qt::AlignCenter | Qt::TextWordWrap, emptyMessage);
            return;
        }

        const QFontMetrics metrics = painter.fontMetrics();
        const int labelHeight = metrics.height();
        painter.drawText(content, Qt::AlignTop | Qt::AlignLeft, verticalTitle);
        const int legendTop = drawLegend(painter, content, labelHeight);

        double longestTime = 0.0;
        for(const auto& sample : samples) {
            for(const auto index : visibleSeries) {
                if(sample.times[index]) longestTime = std::max(longestTime, *sample.times[index]);
            }
        }
        const double upperTime = longestTime > 0.0 ? longestTime * 1.08 : 1.0;

        const QLocale locale;
        std::array<QString, 5> yLabels;
        int yLabelWidth = 0;
        for(std::size_t i = 0; i < yLabels.size(); ++i) {
            yLabels[i] = locale.toString(upperTime * i / (yLabels.size() - 1), 'g', 3);
            yLabelWidth = std::max(yLabelWidth, metrics.horizontalAdvance(yLabels[i]));
        }

        const int xLabelMargin = view == View::Line
            ? metrics.horizontalAdvance(locale.toString(samples.back().size)) / 2 + 6 : 0;
        const QRectF plot(QPointF(content.left() + std::max(yLabelWidth + 9, xLabelMargin), content.top() + labelHeight + 14),
                          QPointF(content.right() - xLabelMargin, legendTop - 2 * labelHeight - 14));
        if(plot.width() <= 0 || plot.height() <= 0) return;

        QColor gridColor = palette().color(QPalette::Mid);
        gridColor.setAlpha(110);
        for(std::size_t i = 0; i < yLabels.size(); ++i) {
            const double y = plot.bottom() - plot.height() * i / (yLabels.size() - 1);
            painter.setPen(gridColor);
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            painter.setPen(textColor);
            painter.drawText(QRectF(content.left(), y - labelHeight / 2.0, plot.left() - content.left() - 6, labelHeight),
                             Qt::AlignRight | Qt::AlignVCenter, yLabels[i]);
        }

        painter.setPen(textColor);
        painter.drawLine(plot.bottomLeft(), plot.topLeft());
        painter.drawLine(plot.bottomLeft(), plot.bottomRight());
        const QString horizontalTitle = view == View::Line
            ? horizontalAxisTitle : QStringLiteral("Файл с текстом");
        painter.drawText(QRectF(content.left(), legendTop - labelHeight - 5, content.width(), labelHeight),
                         Qt::AlignCenter, horizontalTitle);

        if(view == View::Line) drawLineChart(painter, plot, upperTime, gridColor);
        else drawBarChart(painter, plot, upperTime);
    }

private:
    struct Series {
        const char* key;
        QString label;
        QColor color;
        Qt::PenStyle style;
    };

    struct Sample {
        QString fileName;
        int size;
        std::vector<std::optional<double>> times;
    };

    /* Упорядочивает замеры и определяет, какие линии показать */
    void finishResults(bool noResults)
    {
        visibleSeries.clear();
        for(std::size_t i = 0; i < series.size(); ++i) {
            if(std::any_of(samples.cbegin(), samples.cend(), [i](const Sample& sample) {
                return sample.times[i].has_value();
            })) visibleSeries.push_back(i);
        }
        std::sort(samples.begin(), samples.end(), [](const Sample& left, const Sample& right) {
            if(left.size != right.size) return left.size < right.size;
            return left.fileName < right.fileName;
        });
        emptyMessage = noResults ? QStringLiteral("Проведите эксперимент, чтобы увидеть график.")
                                 : QStringLiteral("Для выбранных параметров нет замеров.");
        update();
    }

    /* Рисует линии по измерениям и размечает логарифмическую ось размеров */
    void drawLineChart(QPainter& painter, const QRectF& plot, double upperTime, const QColor& gridColor) const
    {
        const QFontMetrics metrics = painter.fontMetrics();
        const QLocale locale;
        const double smallestSize = samples.front().size;
        const double largestSize = samples.back().size;
        const double leftLog = std::log10(smallestSize);
        const double rightLog = std::log10(largestSize);
        const double xPadding = leftLog == rightLog ? 0.5 : std::max(0.06, (rightLog - leftLog) * 0.06);
        const double leftBound = leftLog - xPadding;
        const double rightBound = rightLog + xPadding;
        const auto xPosition = [&](double size) {
            return plot.left() + (std::log10(size) - leftBound) * plot.width() / (rightBound - leftBound);
        };

        std::vector<double> xTicks;
        if(smallestSize == largestSize) {
            xTicks.push_back(smallestSize);
        } else {
            for(int decade = static_cast<int>(std::ceil(leftBound)); decade <= std::floor(rightBound); ++decade) {
                xTicks.push_back(std::pow(10.0, decade));
            }
            if(xTicks.size() < 2) xTicks = {smallestSize, largestSize};
        }

        double lastLabelRight = 0;
        for(double tick : xTicks) {
            const double x = xPosition(tick);
            painter.setPen(gridColor);
            painter.drawLine(QPointF(x, plot.top()), QPointF(x, plot.bottom()));
            const QString label = locale.toString(static_cast<qint64>(tick));
            const int labelWidth = metrics.horizontalAdvance(label) + 2;
            const QRectF labelRect(x - labelWidth / 2.0, plot.bottom() + 5, labelWidth, metrics.height());
            if(labelRect.left() < lastLabelRight + 6) continue;
            painter.setPen(palette().color(QPalette::Text));
            painter.drawText(labelRect, Qt::AlignCenter, label);
            lastLabelRight = labelRect.right();
        }

        painter.setRenderHint(QPainter::Antialiasing);
        for(const auto index : visibleSeries) {
            const auto& line = series[index];
            QPolygonF points;
            for(const auto& sample : samples) {
                if(const auto& time = sample.times[index]) {
                    points.append(QPointF(xPosition(sample.size), plot.bottom() - *time * plot.height() / upperTime));
                }
            }

            const QColor color = displayColor(line.color);
            painter.setPen(QPen(color, 2, line.style));
            painter.drawPolyline(points);
            painter.setPen(QPen(palette().color(QPalette::Base), 1));
            painter.setBrush(color);
            for(const auto& point : points) painter.drawEllipse(point, 4, 4);
        }
    }

    /* Рисует рядом столбцы измеренных методов для каждого файла */
    void drawBarChart(QPainter& painter, const QRectF& plot, double upperTime) const
    {
        const QFontMetrics metrics = painter.fontMetrics();
        const double groupWidth = plot.width() / samples.size();
        const double groupBarsWidth = std::min(groupWidth * 0.78, 118.0);
        const double slotWidth = groupBarsWidth / visibleSeries.size();
        const double barWidth = slotWidth * 0.84;
        for(std::size_t group = 0; group < samples.size(); ++group) {
            const auto& sample = samples[group];
            const double groupLeft = plot.left() + group * groupWidth;
            const double barsLeft = groupLeft + (groupWidth - groupBarsWidth) / 2.0;
            for(std::size_t slot = 0; slot < visibleSeries.size(); ++slot) {
                const auto index = visibleSeries[slot];
                const auto& time = sample.times[index];
                if(!time) continue;

                const double left = barsLeft + slot * slotWidth + (slotWidth - barWidth) / 2.0;
                const double height = *time * plot.height() / upperTime;
                const QColor color = displayColor(series[index].color);
                if(height > 0.0) {
                    painter.fillRect(QRectF(left, plot.bottom() - height, barWidth, height), color);
                } else {
                    painter.setPen(color);
                    painter.drawLine(QPointF(left, plot.bottom()), QPointF(left + barWidth, plot.bottom()));
                }
            }

            const int labelWidth = static_cast<int>(std::max(0.0, groupWidth - 8));
            const QString label = metrics.elidedText(sample.fileName, Qt::ElideMiddle, labelWidth);
            painter.setPen(palette().color(QPalette::Text));
            painter.drawText(QRectF(groupLeft, plot.bottom() + 5, groupWidth, metrics.height()), Qt::AlignCenter, label);
        }
    }

    /* Подбирает яркость цвета линии для светлой или тёмной палитры */
    QColor displayColor(const QColor& color) const
    {
        return palette().color(QPalette::Base).lightness() < 128 ? color.lighter(155) : color;
    }

    /* Рисует легенду у нижнего левого края с переносом строк при узком окне */
    int drawLegend(QPainter& painter, const QRect& content, int labelHeight) const
    {
        const QFontMetrics metrics = painter.fontMetrics();
        std::vector<QPoint> positions;
        int x = content.left();
        int y = 0;
        for(const auto index : visibleSeries) {
            const int textWidth = metrics.horizontalAdvance(series[index].label);
            const int itemWidth = textWidth + 49;
            if(x > content.left() && x + itemWidth > content.right()) {
                x = content.left();
                y += labelHeight + 4;
            }
            positions.emplace_back(x, y);
            x += itemWidth;
        }

        const int top = content.bottom() - y - labelHeight + 1;
        for(std::size_t i = 0; i < visibleSeries.size(); ++i) {
            const auto& line = series[visibleSeries[i]];
            const auto& position = positions[i];
            const int row = top + position.y();
            const int midY = row + labelHeight / 2;
            const QColor color = displayColor(line.color);
            if(view == View::Line) {
                painter.setPen(QPen(color, 2, line.style));
                painter.drawLine(position.x(), midY, position.x() + 24, midY);
            } else {
                painter.fillRect(QRect(position.x(), midY - 4, 24, 8), color);
            }
            painter.setPen(palette().color(QPalette::Text));
            const int textWidth = metrics.horizontalAdvance(line.label);
            painter.drawText(QRect(position.x() + 31, row, textWidth + 2, labelHeight), Qt::AlignVCenter, line.label);
        }
        return top;
    }

    View view = View::Line;
    std::vector<Series> series;
    std::vector<Sample> samples;
    std::vector<std::size_t> visibleSeries;
    QString horizontalAxisTitle;
    QString verticalTitle;
    QString emptyMessage;
};

#endif // BENCHMARKCHART_H
