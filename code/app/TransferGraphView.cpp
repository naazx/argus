#include "TransferGraphView.h"

#include <algorithm>
#include <cmath>

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include "DisplayText.h"
#include "argus/money.h"

namespace {

constexpr double kMargin = 36.0;

QColor withAlpha(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

} // namespace

TransferGraphView::TransferGraphView(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(360);
}

void TransferGraphView::setGraph(std::unique_ptr<argus::TransferGraph> graph, const argus::TransactionSet* data)
{
    graph_ = std::move(graph);
    data_ = data;
    hovered_.reset();
    relayout();
}

void TransferGraphView::relayout()
{
    if (graph_) {
        const double w = std::max(1.0, width() - 2 * kMargin);
        const double h = std::max(1.0, height() - 2 * kMargin);
        graph_->layout(w / h);
    }
    update();
}

void TransferGraphView::resizeEvent(QResizeEvent*)
{
    relayout();
}

void TransferGraphView::setTheme(const Theme& theme)
{
    theme_ = theme;
    update();
}

QPointF TransferGraphView::position(const argus::GraphNode& node) const
{
    const double w = std::max(1.0, width() - 2 * kMargin);
    const double h = std::max(1.0, height() - 2 * kMargin);
    return {kMargin + node.x * w, kMargin + node.y * h};
}

double TransferGraphView::radius(const argus::GraphNode& node) const
{
    return 4.0 + std::min<double>(node.degree, 10.0) * 0.6;
}

std::optional<std::size_t> TransferGraphView::nodeAt(const QPointF& point) const
{
    if (!graph_)
        return std::nullopt;
    std::optional<std::size_t> best;
    double bestDistance = 14.0; // px: a small node is still easy to hit
    for (std::size_t i = 0; i < graph_->nodes().size(); ++i) {
        const QPointF delta = position(graph_->nodes()[i]) - point;
        const double distance = std::hypot(delta.x(), delta.y());
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

bool TransferGraphView::touchesHovered(const argus::GraphEdge& edge) const
{
    return hovered_ && (edge.from == *hovered_ || edge.to == *hovered_);
}

void TransferGraphView::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const ThemeColors& c = theme_.colors();

    if (!graph_ || graph_->nodes().empty()) {
        painter.setPen(c.textMuted);
        painter.drawText(rect(), Qt::AlignCenter, tr("Open or generate data to see who sends money to whom."));
        return;
    }

    const auto& nodes = graph_->nodes();
    QFont small = font();
    if (small.pixelSize() > 0) // the stylesheet sets sizes in pixels
        small.setPixelSize(std::max(9, small.pixelSize() - 2));
    else
        small.setPointSizeF(small.pointSizeF() * 0.85);

    // separate parts with a cycle sit on a soft card of their own
    for (std::size_t part = 1; part < graph_->partCount(); ++part) {
        QRectF box;
        bool cycle = false;
        int accounts = 0;
        for (const argus::GraphNode& node : nodes) {
            if (node.part != part)
                continue;
            const QPointF p = position(node);
            box = box.isNull() ? QRectF(p, QSizeF(1, 1)) : box.united(QRectF(p, QSizeF(1, 1)));
            cycle = cycle || node.inCycle;
            ++accounts;
        }
        if (!cycle)
            continue;
        box.adjust(-30, -38, 30, 40);
        const QString caption = tr("money cycle · %1 accounts").arg(accounts);
        const double captionWidth = QFontMetricsF(small).horizontalAdvance(caption) + 28;
        if (box.width() < captionWidth)
            box.adjust(-(captionWidth - box.width()) / 2, 0, (captionWidth - box.width()) / 2, 0);
        painter.setPen(QPen(withAlpha(c.danger, 70), 1.0));
        painter.setBrush(withAlpha(c.dangerSoft, 150));
        painter.drawRoundedRect(box, 14, 14);
        painter.setFont(small);
        painter.setPen(c.danger);
        painter.drawText(box.adjusted(0, 0, 0, -8), Qt::AlignHCenter | Qt::AlignBottom, caption);
    }

    // edges under nodes; highlighted ones last so they stay on top
    std::vector<const argus::GraphEdge*> order;
    for (const argus::GraphEdge& edge : graph_->edges())
        order.push_back(&edge);
    const auto rank = [this](const argus::GraphEdge* e) {
        return touchesHovered(*e) ? 3 : e->inCycle ? 2 : e->suspicious ? 1 : 0;
    };
    std::stable_sort(order.begin(), order.end(), [&](auto* a, auto* b) { return rank(a) < rank(b); });

    for (const argus::GraphEdge* edge : order) {
        const QPointF from = position(nodes[edge->from]);
        const QPointF to = position(nodes[edge->to]);
        const QPointF direction = to - from;
        const double length = std::hypot(direction.x(), direction.y());
        if (length < 1.0)
            continue;
        const QPointF normal(-direction.y() / length, direction.x() / length);
        const QPointF control = (from + to) / 2 + normal * length * 0.12; // a slight bend: A→B and B→A do not overlap

        QColor color = withAlpha(c.textMuted, hovered_ ? 35 : 70);
        double width = 1.0 + 0.5 * std::log2(static_cast<double>(edge->count));
        if (edge->suspicious) {
            color = withAlpha(c.danger, 170);
            width += 0.6;
        }
        if (edge->inCycle) {
            color = c.danger;
            width += 1.2;
        }
        if (touchesHovered(*edge)) {
            color = c.primary;
            width += 0.6;
        }

        // stop the curve at the edge of the target node, where the arrowhead starts
        const QPointF tangent = to - control;
        const double tangentLength = std::max(1.0, std::hypot(tangent.x(), tangent.y()));
        const QPointF unit = tangent / tangentLength;
        const QPointF tip = to - unit * (radius(nodes[edge->to]) + 1.5);
        const double size = 4.0 + width * 1.5;
        QPainterPath curve(from);
        curve.quadTo(control, tip - unit * size * 0.7);
        painter.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(curve);

        const QPointF side(-unit.y(), unit.x());
        QPainterPath arrow;
        arrow.moveTo(tip);
        arrow.lineTo(tip - unit * size + side * size * 0.45);
        arrow.lineTo(tip - unit * size - side * size * 0.45);
        arrow.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPath(arrow);
    }

    // nodes: quiet for normal accounts, a red halo for the interesting ones
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const argus::GraphNode& node = nodes[i];
        const QPointF center = position(node);
        const bool flagged = node.suspicious || node.inCycle;
        const double r = radius(node) + (hovered_ == i ? 2.5 : 0.0);
        if (flagged) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(withAlpha(c.danger, 45));
            painter.drawEllipse(center, r + 6.0, r + 6.0);
        }
        QColor fill = node.kind == argus::AccountKind::Business ? c.accent
            : node.kind == argus::AccountKind::Merchant         ? c.success
                                                                 : c.primary;
        if (!flagged && hovered_ != i)
            fill = withAlpha(fill, 150);
        if (flagged)
            fill = c.danger;
        painter.setPen(QPen(c.surface, 2.0));
        painter.setBrush(fill);
        painter.drawEllipse(center, r, r);
    }

    // labels as small pills; one that would cover another label is skipped
    painter.setFont(small);
    const QFontMetricsF metrics(small);
    std::vector<QRectF> taken;
    const auto drawLabel = [&](std::size_t i, bool force) {
        const argus::GraphNode& node = nodes[i];
        const QString text = fromStd(node.id);
        const QPointF center = position(node);
        const double r = radius(node);
        QRectF box(0, 0, metrics.horizontalAdvance(text) + 12, metrics.height() + 4);
        box.moveCenter(center + QPointF(0, -(r + 6 + box.height() / 2)));
        for (const QRectF& other : taken)
            if (!force && other.intersects(box))
                return;
        taken.push_back(box);
        painter.setPen(QPen(node.suspicious || node.inCycle ? withAlpha(c.danger, 120) : c.border, 1.0));
        painter.setBrush(c.surface);
        painter.drawRoundedRect(box, box.height() / 2, box.height() / 2);
        painter.setPen(hovered_ == i ? c.primary : c.text);
        painter.drawText(box, Qt::AlignCenter, text);
    };
    if (hovered_)
        drawLabel(*hovered_, true);
    for (std::size_t i = 0; i < nodes.size(); ++i)
        if (hovered_ != i && (nodes[i].inCycle || nodes[i].suspicious))
            drawLabel(i, false);
}

void TransferGraphView::mouseMoveEvent(QMouseEvent* event)
{
    const auto node = nodeAt(event->position());
    if (node == hovered_)
        return;
    hovered_ = node;
    setCursor(node ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
    if (!node) {
        QToolTip::hideText();
        return;
    }

    const argus::GraphNode& n = graph_->nodes()[*node];
    std::size_t out = 0;
    std::size_t in = 0;
    argus::Cents sent = 0;
    for (const argus::GraphEdge& edge : graph_->edges()) {
        if (edge.from == *node) {
            out += edge.count;
            sent += edge.total;
        }
        if (edge.to == *node)
            in += edge.count;
    }
    const argus::Account* account = data_ != nullptr ? data_->findAccount(n.id) : nullptr;
    QString text = "<b>" + fromStd(n.id) + "</b>";
    if (account != nullptr)
        text += " · " + fromStd(account->owner()).toHtmlEscaped();
    text += "<br>" + tr("transfers out: %1 (%2), in: %3").arg(out).arg(fromStd(argus::formatMoney(sent))).arg(in);
    if (n.inCycle)
        text += "<br>" + tr("part of a money cycle");
    text += "<br><i>" + tr("click to see its transactions") + "</i>";
    QToolTip::showText(event->globalPosition().toPoint(), text, this);
}

void TransferGraphView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && hovered_)
        emit accountClicked(fromStd(graph_->nodes()[*hovered_].id));
}

void TransferGraphView::leaveEvent(QEvent*)
{
    hovered_.reset();
    update();
}
