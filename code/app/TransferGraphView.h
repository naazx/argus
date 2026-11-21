#pragma once

#include <memory>
#include <optional>

#include <QWidget>

#include "Theme.h"
#include "argus/transfer_graph.h"

// Draws accounts as nodes and transfers as arrows; cycles and suspicious transfers stand out.
class TransferGraphView final : public QWidget {
    Q_OBJECT

public:
    explicit TransferGraphView(QWidget* parent = nullptr);

    void setGraph(std::unique_ptr<argus::TransferGraph> graph, const argus::TransactionSet* data);
    void setTheme(const Theme& theme);

signals:
    void accountClicked(const QString& id);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void relayout();
    QPointF position(const argus::GraphNode& node) const;
    double radius(const argus::GraphNode& node) const;
    std::optional<std::size_t> nodeAt(const QPointF& point) const;
    bool touchesHovered(const argus::GraphEdge& edge) const;

    std::unique_ptr<argus::TransferGraph> graph_;
    const argus::TransactionSet* data_ = nullptr;
    Theme theme_ = Theme::light();
    std::optional<std::size_t> hovered_;
};
