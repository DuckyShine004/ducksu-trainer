#include "windows/widgets/rounded_item_tooltip.hpp"

#include <algorithm>
#include <QApplication>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>

namespace windows::widgets {

namespace {

constexpr int corner_radius = 4;
constexpr int horizontal_padding = 9;
constexpr int vertical_padding = 6;
constexpr int cursor_spacing = 20;
constexpr int window_margin = 4;

} // namespace

RoundedItemToolTip::RoundedItemToolTip(QListWidget &list_widget, QWidget *parent) : QWidget(parent), m_list_widget(list_widget), m_label(new QLabel(this)), m_hide_timer(new QTimer(this)) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);

    m_label->setTextFormat(Qt::PlainText);
    m_label->setWordWrap(false);

    auto *layout = new QVBoxLayout(this);

    layout->setContentsMargins(horizontal_padding, vertical_padding, horizontal_padding, vertical_padding);
    layout->addWidget(m_label);

    m_hide_timer->setInterval(8000);
    m_hide_timer->setSingleShot(true);

    connect(m_hide_timer, &QTimer::timeout, this, &QWidget::hide);
    m_list_widget.viewport()->installEventFilter(this);
}

bool RoundedItemToolTip::eventFilter(QObject *watched, QEvent *event) {
    if (watched != m_list_widget.viewport()) {
        return QWidget::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::ToolTip:
            {
                const auto *help_event = static_cast<QHelpEvent *>(event);
                const QModelIndex index = m_list_widget.indexAt(help_event->pos());

                if (!index.isValid() || index.data(Qt::ToolTipRole).toString().isEmpty()) {
                    hide();
                    return true;
                }

                show_tooltip(index, help_event->globalPos());
                return true;
            }
        case QEvent::MouseMove:
            {
                const auto *mouse_event = static_cast<QMouseEvent *>(event);
                const QPoint position = mouse_event->position().toPoint();
                const QModelIndex index = m_list_widget.indexAt(position);

                if (!index.isValid() || index.data(Qt::ToolTipRole).toString().isEmpty()) {
                    hide();
                    break;
                }

                show_tooltip(index, m_list_widget.viewport()->mapToGlobal(position));
                break;
            }
        case QEvent::Leave:
        case QEvent::MouseButtonPress:
        case QEvent::Wheel:
        case QEvent::Hide:
            hide();
            break;
        default:
            break;
    }

    return QWidget::eventFilter(watched, event);
}

void RoundedItemToolTip::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    const QColor configured_border = QApplication::instance()->property("ducksuTooltipBorder").value<QColor>();
    const QColor border = configured_border.isValid() ? configured_border : QApplication::palette().color(QPalette::Light);

    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(border));
    painter.setBrush(QApplication::palette().color(QPalette::ToolTipBase));
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), corner_radius, corner_radius);
}

void RoundedItemToolTip::show_tooltip(const QModelIndex &index, const QPoint &global_position) {
    m_index = index;
    const QString text = index.data(Qt::ToolTipRole).toString();

    QPalette label_palette = QApplication::palette();

    label_palette.setColor(QPalette::WindowText, label_palette.color(QPalette::ToolTipText));
    m_label->setPalette(label_palette);
    const QFontMetrics metrics(m_label->font());
    const QWidget *container = parentWidget();

    if (container == nullptr) {
        return;
    }

    const QRect available = container->rect().adjusted(window_margin, window_margin, -window_margin, -window_margin);
    const int natural_width = metrics.horizontalAdvance(text) + horizontal_padding * 2;
    const int tooltip_width = std::min(natural_width, available.width());
    const int text_width = std::max(0, tooltip_width - horizontal_padding * 2);
    const QString displayed_text = metrics.elidedText(text, Qt::ElideRight, text_width);

    m_label->setText(displayed_text);
    setFixedSize(tooltip_width, metrics.height() + vertical_padding * 2);

    const QPoint cursor_position = container->mapFromGlobal(global_position);
    const int horizontal_position = cursor_position.x() - tooltip_width / 2;
    const int below_position = cursor_position.y() + cursor_spacing;
    const int above_position = cursor_position.y() - height() - cursor_spacing;
    const int vertical_position = below_position + height() - 1 <= available.bottom() ? below_position : above_position;
    const QPoint position(std::clamp(horizontal_position, available.left(), available.right() - width() + 1), std::clamp(vertical_position, available.top(), available.bottom() - height() + 1));

    move(position);

    if (!isVisible()) {
        show();
        raise();
    }

    m_hide_timer->start();
}

} // namespace windows::widgets
