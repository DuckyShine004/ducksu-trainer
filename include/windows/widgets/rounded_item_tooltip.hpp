#pragma once

#include <QPersistentModelIndex>
#include <QWidget>

class QLabel;
class QListWidget;
class QPaintEvent;
class QTimer;

namespace windows::widgets {

class RoundedItemToolTip final : public QWidget {
  public:
    explicit RoundedItemToolTip(QListWidget &list_widget, QWidget *parent = nullptr);

  protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

  private:
    QListWidget &m_list_widget;
    QLabel *m_label;
    QTimer *m_hide_timer;
    QPersistentModelIndex m_index;

    void show_tooltip(const QModelIndex &index, const QPoint &global_position);
};

} // namespace windows::widgets
