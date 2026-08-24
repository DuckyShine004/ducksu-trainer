#include "windows/main_window.hpp"

#include "core/logger/logger_macros.hpp"
#include "core/utility/file_utility.hpp"
#include "database/models/beatmap_model.hpp"
#include "parser/mode.hpp"
#include "parser/parser.hpp"
#include "theme/theme_manager.hpp"
#include "ui_main_window.h"
#include "windows/widgets/beatmap_item_delegate.hpp"
#include "windows/widgets/rounded_item_tooltip.hpp"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QApplication>
#include <QFileDialog>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QTimer>

namespace windows {

namespace {

constexpr int combo_box_popup_gap = 4;
constexpr int combo_box_popup_radius = 8;
constexpr int combo_box_item_radius = 4;
constexpr int combo_box_highlight_inset = 4;
constexpr int combo_box_indicator_left = 10;
constexpr int combo_box_indicator_width = 3;
constexpr int combo_box_indicator_height = 14;
constexpr int combo_box_text_left = 30;

QPainterPath combo_box_item_path(const QRectF &rect, bool first, bool last) {
    const qreal top_radius = first ? combo_box_popup_radius : combo_box_item_radius;
    const qreal bottom_radius = last ? combo_box_popup_radius : combo_box_item_radius;
    QPainterPath path;

    path.moveTo(rect.left() + top_radius, rect.top());
    path.lineTo(rect.right() - top_radius, rect.top());
    path.quadTo(rect.right(), rect.top(), rect.right(), rect.top() + top_radius);
    path.lineTo(rect.right(), rect.bottom() - bottom_radius);
    path.quadTo(rect.right(), rect.bottom(), rect.right() - bottom_radius, rect.bottom());
    path.lineTo(rect.left() + bottom_radius, rect.bottom());
    path.quadTo(rect.left(), rect.bottom(), rect.left(), rect.bottom() - bottom_radius);
    path.lineTo(rect.left(), rect.top() + top_radius);
    path.quadTo(rect.left(), rect.top(), rect.left() + top_radius, rect.top());
    path.closeSubpath();

    return path;
}

class ComboBoxItemDelegate final : public QStyledItemDelegate {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;

    [[nodiscard]] QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        const QSize content_size = QStyledItemDelegate::sizeHint(option, index);

        return {content_size.width() + 40, option.fontMetrics.height() + 12};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QStyleOptionViewItem item(option);

        initStyleOption(&item, index);

        const bool first = index.row() == 0;
        const bool last = index.row() == index.model()->rowCount(index.parent()) - 1;
        const bool highlighted = item.state.testFlag(QStyle::State_Selected) || item.state.testFlag(QStyle::State_MouseOver);
        const QPalette::ColorGroup group = item.state.testFlag(QStyle::State_Enabled) ? QPalette::Active : QPalette::Disabled;
        const QColor background = item.palette.color(group, QPalette::Base);
        const QColor highlight_background = item.palette.color(group, QPalette::Highlight);
        const QColor foreground = item.palette.color(group, highlighted ? QPalette::HighlightedText : QPalette::Text);
        const QRectF background_rect(item.rect);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setCompositionMode(QPainter::CompositionMode_Source);
        painter->setPen(Qt::NoPen);
        painter->setBrush(background);
        painter->drawPath(combo_box_item_path(background_rect, first, last));
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);

        if (highlighted) {
            const QRectF highlight_rect = background_rect.adjusted(combo_box_highlight_inset, combo_box_highlight_inset, -combo_box_highlight_inset, -combo_box_highlight_inset);
            const QRectF indicator_rect(highlight_rect.left() + combo_box_indicator_left,
                                        highlight_rect.center().y() - combo_box_indicator_height / 2.0,
                                        combo_box_indicator_width,
                                        combo_box_indicator_height);

            painter->setBrush(highlight_background);
            painter->drawRoundedRect(highlight_rect, combo_box_item_radius, combo_box_item_radius);
            painter->setBrush(QApplication::palette().color(QPalette::Highlight));
            painter->drawRoundedRect(indicator_rect, combo_box_indicator_width / 2.0, combo_box_indicator_width / 2.0);
        }

        QRect content_rect = item.rect.adjusted(combo_box_text_left, 0, -10, 0);

        if (!item.icon.isNull()) {
            const QSize icon_size = item.decorationSize.isValid() ? item.decorationSize : QSize(16, 16);
            const QRect icon_rect(content_rect.left(), content_rect.center().y() - icon_size.height() / 2, icon_size.width(), icon_size.height());

            item.icon.paint(painter, icon_rect);
            content_rect.setLeft(icon_rect.right() + 7);
        }

        painter->setFont(item.font);
        painter->setPen(foreground);
        painter->drawText(content_rect, Qt::AlignLeft | Qt::AlignVCenter, item.fontMetrics.elidedText(item.text, item.textElideMode, content_rect.width()));
        painter->restore();
    }
};

class ComboBoxPopupStyler final : public QObject {
  public:
    explicit ComboBoxPopupStyler(QComboBox &combo_box)
        : QObject(&combo_box), m_combo_box(combo_box), m_view(*combo_box.view()), m_popup(*m_view.window()) {
        combo_box.setMaxVisibleItems(8);
        m_view.setItemDelegate(new ComboBoxItemDelegate(&m_view));
        m_view.setMouseTracking(true);
        update_scrollbar_policy();

        connect(combo_box.model(), &QAbstractItemModel::rowsInserted, this, [this]() {
            update_scrollbar_policy();
        });
        connect(combo_box.model(), &QAbstractItemModel::rowsRemoved, this, [this]() {
            update_scrollbar_policy();
        });
        connect(combo_box.model(), &QAbstractItemModel::modelReset, this, [this]() {
            update_scrollbar_policy();
        });

        m_popup.setObjectName(QStringLiteral("comboBoxPopup"));
        m_popup.setAttribute(Qt::WA_TranslucentBackground);
        m_popup.setAutoFillBackground(false);
        m_popup.setStyleSheet(QStringLiteral("#comboBoxPopup { background: transparent; border: none; }"));
        m_popup.layout()->setContentsMargins(0, 0, 0, 0);
        m_popup.setContentsMargins(0, combo_box_popup_gap, 0, 0);
        m_view.installEventFilter(this);
        m_view.viewport()->installEventFilter(this);
    }

  protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if ((watched == &m_view || watched == m_view.viewport()) && event->type() == QEvent::Wheel && m_combo_box.count() <= m_combo_box.maxVisibleItems()) {
            return true;
        }

        return QObject::eventFilter(watched, event);
    }

  private:
    QComboBox &m_combo_box;
    QAbstractItemView &m_view;
    QWidget &m_popup;

    void update_scrollbar_policy() {
        m_view.setVerticalScrollBarPolicy(m_combo_box.count() <= m_combo_box.maxVisibleItems() ? Qt::ScrollBarAlwaysOff : Qt::ScrollBarAsNeeded);
    }
};

void configure_combo_box_popup(QComboBox &combo_box) {
    new ComboBoxPopupStyler(combo_box);
}

} // namespace

MainWindow::MainWindow(database::Database &database, theme::ThemeManager &theme_manager, QWidget *parent) : QMainWindow(parent), m_ui(std::make_unique<Ui::MainWindow>()), m_database(database), m_theme_manager(theme_manager) {
    m_ui->setupUi(this);

    configure_combo_box_popup(*m_ui->sortComboBox);
    configure_combo_box_popup(*m_ui->orderComboBox);
    configure_combo_box_popup(*m_ui->themeComboBox);

    m_ui->beatmapListWidget->setItemDelegate(new widgets::BeatmapItemDelegate(m_ui->beatmapListWidget));
    new widgets::RoundedItemToolTip(*m_ui->beatmapListWidget, this);
    m_ui->beatmapListWidget->setMouseTracking(true);
    m_ui->searchLineEdit->addAction(QIcon(":/icons/search.png"), QLineEdit::LeadingPosition);
    m_search_timer = new QTimer(this);
    m_search_timer->setInterval(150);
    m_search_timer->setSingleShot(true);
    populate_theme_picker();

    connect(m_ui->browseButton, &QPushButton::clicked, this, &MainWindow::select_beatmap_location);
    connect(m_ui->searchLineEdit, &QLineEdit::textChanged, this, [this]() {
        m_search_timer->start();
    });
    connect(m_search_timer, &QTimer::timeout, this, &MainWindow::populate_beatmap_library);
    connect(m_ui->sortComboBox, &QComboBox::currentIndexChanged, this, [this]() {
        m_search_timer->stop();
        populate_beatmap_library();
    });
    connect(m_ui->orderComboBox, &QComboBox::currentIndexChanged, this, [this]() {
        m_search_timer->stop();
        populate_beatmap_library();
    });
    connect(m_ui->themeComboBox, &QComboBox::currentIndexChanged, this, [this](int index) {
        const QString theme_id = m_ui->themeComboBox->itemData(index).toString();

        if (theme_id.isEmpty() || theme_id == m_theme_manager.current_theme_id()) {
            return;
        }

        if (!m_theme_manager.set_theme(theme_id)) {
            const QSignalBlocker blocker(m_ui->themeComboBox);
            const int previous_index = m_ui->themeComboBox->findData(m_theme_manager.current_theme_id());

            if (previous_index >= 0) {
                m_ui->themeComboBox->setCurrentIndex(previous_index);
            }

            QMessageBox::warning(this, tr("Theme could not be changed"), tr("The selected theme could not be loaded or saved."));
            return;
        }

        m_ui->beatmapListWidget->viewport()->update();
    });

    connect(m_ui->openSettingsButton, &QPushButton::clicked, this, [this]() {
        m_ui->mainTabWidget->setCurrentWidget(m_ui->settingsTab);
    });

    load_settings();
}

MainWindow::~MainWindow() = default;

void MainWindow::populate_theme_picker() {
    const QSignalBlocker blocker(m_ui->themeComboBox);

    m_ui->themeComboBox->clear();

    for (const theme::ThemeInfo &theme : m_theme_manager.available_themes()) {
        m_ui->themeComboBox->addItem(theme.display_name, theme.id);
    }

    const int current_index = m_ui->themeComboBox->findData(m_theme_manager.current_theme_id());

    if (current_index >= 0) {
        m_ui->themeComboBox->setCurrentIndex(current_index);
    }

    m_ui->themeComboBox->setEnabled(m_ui->themeComboBox->count() > 1);
}

void MainWindow::load_settings() {
    const QSettings settings;

    m_beatmap_location = settings.value("beatmaps/location").toString();
    m_ui->beatmapLocationLineEdit->setText(m_beatmap_location);

    if (!m_beatmap_location.isEmpty()) {
        load_database();
        update_beatmap_page();
    }
}

void MainWindow::select_beatmap_location() {
    const QString initial_directory = m_beatmap_location.isEmpty() ? QDir::homePath() : m_beatmap_location;
    const QString directory = QFileDialog::getExistingDirectory(this, tr("Select osu! Songs directory"), initial_directory, QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (directory.isEmpty()) {
        return;
    }

    m_beatmap_location = directory;
    m_ui->beatmapLocationLineEdit->setText(directory);

    QSettings settings;
    settings.setValue("beatmaps/location", directory);

    load_database();
    update_beatmap_page();
}

void MainWindow::load_database() {
    const std::filesystem::path beatmap_location(m_beatmap_location.toStdString());

    m_database.beatmap_repository().clear();

    const std::vector<std::filesystem::path> beatmap_directories = core::utility::FileUtility::children(beatmap_location);

    int cnt = 0;
    for (const std::filesystem::path &beatmap_directory : beatmap_directories) {
        load_beatmaps(beatmap_directory);
        ++cnt;
        if (cnt >= 20) {
            break;
        }
    }

    populate_beatmap_library();
}

// TODO: Multithread
void MainWindow::load_beatmaps(const std::filesystem::path &beatmap_directory) {
    const std::vector<std::filesystem::path> files = core::utility::FileUtility::children(beatmap_directory);

    for (const std::filesystem::path &file : files) {
        const std::string &extension = core::utility::FileUtility::extension(file);

        if (extension != ".osu") {
            continue;
        }

        parser::Parser parser(beatmap_directory);

        database::models::BeatmapModel beatmap_model = parser.parse(file);

        if (static_cast<parser::Mode>(beatmap_model.mode) == parser::Mode::Mania) {
            m_database.beatmap_repository().create(beatmap_model);
        }
    }
}

void MainWindow::populate_beatmap_library() {
    const auto sort_field = static_cast<database::repositories::BeatmapSortField>(m_ui->sortComboBox->currentIndex());
    const auto sort_order = static_cast<database::repositories::BeatmapSortOrder>(m_ui->orderComboBox->currentIndex());
    const std::string query = m_ui->searchLineEdit->text().toUtf8().toStdString();
    const std::vector<database::models::BeatmapModel> beatmaps = m_database.beatmap_repository().search(query, sort_field, sort_order);

    m_ui->beatmapListWidget->setUpdatesEnabled(false);
    m_ui->beatmapListWidget->clear();

    for (const database::models::BeatmapModel &beatmap : beatmaps) {
        auto *item = new QListWidgetItem(m_ui->beatmapListWidget);

        item->setData(widgets::BeatmapItemDelegate::TitleRole, QString::fromStdString(std::format("{} [{}]", beatmap.title, beatmap.version)));
        item->setData(widgets::BeatmapItemDelegate::ArtistRole, QString::fromStdString(beatmap.artist));
        item->setData(widgets::BeatmapItemDelegate::CreatorRole, QString::fromStdString(beatmap.creator));
        item->setData(widgets::BeatmapItemDelegate::BackgroundPathRole, QString::fromStdString(beatmap.background_path));
        item->setData(widgets::BeatmapItemDelegate::KeyCountRole, beatmap.key_count);
        item->setData(widgets::BeatmapItemDelegate::StarRatingRole, beatmap.star_rating);

        item->setToolTip(QString::fromStdString(std::format("{} [{}]", beatmap.title, beatmap.version)));
    }

    m_ui->beatmapListWidget->setUpdatesEnabled(true);
    m_ui->beatmapListWidget->viewport()->update();
}

void MainWindow::update_beatmap_page() {
    const bool exists = !m_beatmap_location.isEmpty() && QDir(m_beatmap_location).exists();

    m_ui->beatmapsStack->setCurrentWidget(exists ? m_ui->resultsPage : m_ui->locationRequiredPage);
}

} // namespace windows
