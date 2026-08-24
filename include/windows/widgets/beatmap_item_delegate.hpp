#pragma once

#include <QImage>
#include <QSet>
#include <QStyledItemDelegate>
#include <QThreadPool>

namespace windows::widgets {

class BeatmapItemDelegate final : public QStyledItemDelegate {
  public:
    enum DataRole {
        TitleRole = Qt::UserRole + 1,
        ArtistRole,
        CreatorRole,
        BackgroundPathRole,
        KeyCountRole,
        StarRatingRole
    };

    explicit BeatmapItemDelegate(QObject *parent = nullptr);
    ~BeatmapItemDelegate() override;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

  private:
    mutable QThreadPool m_cover_thread_pool;
    mutable QSet<QString> m_loading_paths;
    mutable QSet<QString> m_failed_paths;

    QPixmap cached_cover(const QString &path) const;
    void request_cover(const QString &path) const;
    void finish_cover_load(const QString &path, QImage image);
};

} // namespace windows::widgets
