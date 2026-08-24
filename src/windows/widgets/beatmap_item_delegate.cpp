#include "windows/widgets/beatmap_item_delegate.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <QAbstractItemView>
#include <QApplication>
#include <QFontMetrics>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>

namespace windows::widgets {

namespace {

constexpr int card_width = 450;
constexpr int card_height = 134;
constexpr int card_padding = 10;
constexpr int cover_width = 176;
constexpr int cover_height = 112;
constexpr int content_spacing = 12;
constexpr int pill_height = 24;
constexpr int maximum_pending_covers = 16;

struct ColourStop {
    double position;
    QColor colour;
};

QColor sample_gradient(const auto &gradient, double point) {
    if (point < gradient.front().position) {
        return gradient.front().colour;
    }

    for (std::size_t i = 0; i + 1 < gradient.size(); ++i) {
        const ColourStop &start = gradient[i];
        const ColourStop &end = gradient[i + 1];

        if (point >= end.position) {
            continue;
        }

        const double amount = (point - start.position) / (end.position - start.position);

        return QColor::fromRgbF(start.colour.redF() + (end.colour.redF() - start.colour.redF()) * amount,
                                start.colour.greenF() + (end.colour.greenF() - start.colour.greenF()) * amount,
                                start.colour.blueF() + (end.colour.blueF() - start.colour.blueF()) * amount,
                                start.colour.alphaF() + (end.colour.alphaF() - start.colour.alphaF()) * amount);
    }

    return gradient.back().colour;
}

double round_to_two_decimal_places(double value) {
    return std::round(value * 100.0) / 100.0;
}

double floor_to_two_decimal_places(double value) {
    return std::floor(value * 100.0) / 100.0;
}

QColor star_rating_background(double star_rating) {
    static const std::array<ColourStop, 13> spectrum = {
        ColourStop{0.1, QColor("#aaaaaa")},
        ColourStop{0.1, QColor("#4290fb")},
        ColourStop{1.25, QColor("#4fc0ff")},
        ColourStop{2.0, QColor("#4fffd5")},
        ColourStop{2.5, QColor("#7cff4f")},
        ColourStop{3.3, QColor("#f6f05c")},
        ColourStop{4.2, QColor("#ff8068")},
        ColourStop{4.9, QColor("#ff4e6f")},
        ColourStop{5.8, QColor("#c645b8")},
        ColourStop{6.7, QColor("#6563de")},
        ColourStop{7.7, QColor("#18158e")},
        ColourStop{9.0, QColor("#000000")},
        ColourStop{10.0, QColor("#000000")},
    };

    return sample_gradient(spectrum, round_to_two_decimal_places(star_rating));
}

QColor star_rating_foreground(double star_rating) {
    if (star_rating < 6.5) {
        return QColor(0, 0, 0, 191);
    }

    if (star_rating < 9.0) {
        return QColor("#ffd966");
    }

    static const std::array<ColourStop, 5> spectrum = {
        ColourStop{9.0, QColor("#f6f05c")},
        ColourStop{9.9, QColor("#ff8068")},
        ColourStop{10.6, QColor("#ff4e6f")},
        ColourStop{11.5, QColor("#c645b8")},
        ColourStop{12.4, QColor("#6563de")},
    };

    return sample_gradient(spectrum, round_to_two_decimal_places(star_rating));
}

QColor key_count_background(int key_count) {
    static const std::array<ColourStop, 4> spectrum = {
        ColourStop{1.0, QColor("#4fc0ff")},
        ColourStop{4.0, QColor("#4fffd5")},
        ColourStop{7.0, QColor("#f6f05c")},
        ColourStop{10.0, QColor("#ff8068")},
    };

    return sample_gradient(spectrum, static_cast<double>(key_count));
}

QString cover_cache_key(const QString &path) {
    return QStringLiteral("beatmap-cover:%1:%2x%3").arg(path).arg(cover_width).arg(cover_height);
}

void draw_pill(QPainter &painter, const QRect &rect, const QString &text, const QBrush &background, const QColor &foreground, const QPen &border = Qt::NoPen) {
    painter.setPen(border);
    painter.setBrush(background);
    painter.drawRoundedRect(rect, pill_height / 2.0, pill_height / 2.0);

    painter.setPen(foreground);
    painter.drawText(rect, Qt::AlignCenter, text);
}

} // namespace

BeatmapItemDelegate::BeatmapItemDelegate(QObject *parent) : QStyledItemDelegate(parent) {
    m_cover_thread_pool.setMaxThreadCount(3);
    m_cover_thread_pool.setExpiryTimeout(5000);
}

BeatmapItemDelegate::~BeatmapItemDelegate() {
    m_cover_thread_pool.clear();
    m_cover_thread_pool.waitForDone();
}

QPixmap BeatmapItemDelegate::cached_cover(const QString &path) const {
    QPixmap cover;

    if (!path.isEmpty()) {
        QPixmapCache::find(cover_cache_key(path), &cover);
    }

    return cover;
}

void BeatmapItemDelegate::request_cover(const QString &path) const {
    if (path.isEmpty() || m_loading_paths.contains(path) || m_failed_paths.contains(path) || !cached_cover(path).isNull() || m_loading_paths.size() >= maximum_pending_covers) {
        return;
    }

    m_loading_paths.insert(path);

    auto *delegate = const_cast<BeatmapItemDelegate *>(this);

    m_cover_thread_pool.start([delegate, path]() {
        QImageReader reader(path);

        reader.setAutoTransform(true);

        if (reader.size().isValid()) {
            reader.setScaledSize(reader.size().scaled(QSize(cover_width, cover_height), Qt::KeepAspectRatioByExpanding));
        }

        QImage image = reader.read();

        if (!image.isNull()) {
            image = image.scaled(cover_width, cover_height, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);

            const int left = std::max(0, (image.width() - cover_width) / 2);
            const int top = std::max(0, (image.height() - cover_height) / 2);

            image = image.copy(left, top, cover_width, cover_height);
        }

        QMetaObject::invokeMethod(
            delegate,
            [delegate, path, image = std::move(image)]() mutable {
                delegate->finish_cover_load(path, std::move(image));
            },
            Qt::QueuedConnection);
    });
}

void BeatmapItemDelegate::finish_cover_load(const QString &path, QImage image) {
    m_loading_paths.remove(path);

    if (image.isNull()) {
        m_failed_paths.insert(path);
    } else {
        QPixmapCache::insert(cover_cache_key(path), QPixmap::fromImage(std::move(image)));
    }

    if (auto *view = qobject_cast<QAbstractItemView *>(parent())) {
        view->viewport()->update();
    }
}

void BeatmapItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const {
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);

    const QPalette palette = QApplication::palette();
    const QRect card_rect = option.rect.adjusted(0, 0, -1, -1);
    QColor card_background = palette.color(QPalette::Base);
    QColor card_border = palette.color(QPalette::Mid);

    if (option.state.testFlag(QStyle::State_Selected)) {
        card_background = palette.color(QPalette::AlternateBase);
        card_border = palette.color(QPalette::Highlight);
    } else if (option.state.testFlag(QStyle::State_MouseOver)) {
        card_background = palette.color(QPalette::AlternateBase);
        card_border = palette.color(QPalette::Light);
    }

    painter->setPen(QPen(card_border));
    painter->setBrush(card_background);
    painter->drawRoundedRect(card_rect, 10, 10);

    const QRect cover_rect(card_rect.left() + card_padding, card_rect.top() + card_padding, cover_width, cover_height);
    const QString background_path = index.data(BackgroundPathRole).toString();
    const QPixmap cover = cached_cover(background_path);

    if (cover.isNull()) {
        request_cover(background_path);

        const QModelIndex next_row = index.siblingAtRow(index.row() + 2);

        if (next_row.isValid() && m_loading_paths.size() < maximum_pending_covers / 2) {
            request_cover(next_row.data(BackgroundPathRole).toString());
        }
    }

    QPainterPath cover_clipping_path;

    cover_clipping_path.addRoundedRect(cover_rect, 8, 8);

    painter->save();
    painter->setClipPath(cover_clipping_path);

    if (cover.isNull()) {
        painter->fillRect(cover_rect, palette.brush(QPalette::AlternateBase));

        if (background_path.isEmpty() || m_failed_paths.contains(background_path)) {
            painter->setPen(palette.color(QPalette::PlaceholderText));
            painter->drawText(cover_rect, Qt::AlignCenter, tr("No cover"));
        }
    } else {
        painter->drawPixmap(cover_rect, cover);
    }

    painter->restore();

    const int content_left = cover_rect.right() + content_spacing + 1;
    const int content_width = card_rect.right() - card_padding - content_left + 1;

    QFont title_font = option.font;

    title_font.setPointSize(title_font.pointSize() + 1);
    title_font.setBold(true);

    painter->setFont(title_font);

    const QFontMetrics title_metrics(title_font);
    const QRect title_rect(content_left, card_rect.top() + card_padding + 1, content_width, title_metrics.height());
    const QString title = title_metrics.elidedText(index.data(TitleRole).toString(), Qt::ElideRight, content_width);

    painter->setPen(palette.color(QPalette::Text));
    painter->drawText(title_rect, Qt::AlignLeft | Qt::AlignVCenter, title);
    painter->setFont(option.font);

    const QFontMetrics metadata_metrics(option.font);

    const int metadata_height = metadata_metrics.height();
    const int artist_top = title_rect.bottom() + 4;
    const int creator_top = artist_top + metadata_height + 3;

    const QString artist = metadata_metrics.elidedText(tr("by %1").arg(index.data(ArtistRole).toString()), Qt::ElideRight, content_width);
    const QString creator = metadata_metrics.elidedText(tr("mapped by %1").arg(index.data(CreatorRole).toString()), Qt::ElideRight, content_width);

    painter->setPen(palette.color(QPalette::PlaceholderText));
    painter->drawText(QRect(content_left, artist_top, content_width, metadata_height), Qt::AlignLeft | Qt::AlignVCenter, artist);
    painter->drawText(QRect(content_left, creator_top, content_width, metadata_height), Qt::AlignLeft | Qt::AlignVCenter, creator);

    QFont pill_font = option.font;

    pill_font.setBold(true);

    painter->setFont(pill_font);

    const QFontMetrics pill_metrics(pill_font);
    const QString key_count = tr("%1K").arg(index.data(KeyCountRole).toInt());
    const int key_count_value = index.data(KeyCountRole).toInt();
    const double star_rating = index.data(StarRatingRole).toDouble();
    const QString difficulty = tr("★ %1").arg(floor_to_two_decimal_places(star_rating), 0, 'f', 2);
    const int key_pill_width = pill_metrics.horizontalAdvance(key_count) + 18;
    const int difficulty_pill_width = pill_metrics.horizontalAdvance(difficulty) + 18;
    const int pill_top = card_rect.bottom() - card_padding - pill_height + 1;

    const QRect key_pill_rect(content_left, pill_top, key_pill_width, pill_height);
    const QRect difficulty_pill_rect(card_rect.right() - card_padding - difficulty_pill_width + 1, pill_top, difficulty_pill_width, pill_height);

    const QColor key_background = key_count_background(key_count_value);

    draw_pill(*painter, key_pill_rect, key_count, key_background, QColor(0, 0, 0, 191), QPen(key_background.darker(125)));
    draw_pill(*painter, difficulty_pill_rect, difficulty, star_rating_background(star_rating), star_rating_foreground(star_rating));

    painter->restore();
}

QSize BeatmapItemDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const {
    return {card_width, card_height};
}

} // namespace windows::widgets
