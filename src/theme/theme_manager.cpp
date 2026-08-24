#include "theme/theme_manager.hpp"

#include <array>
#include <QApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPalette>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>

namespace theme {

namespace {

const QString default_theme_id = QStringLiteral("catppuccin-mocha");

const std::array<QString, 15> required_colour_names = {
    QStringLiteral("window"),
    QStringLiteral("text"),
    QStringLiteral("secondaryText"),
    QStringLiteral("disabledText"),
    QStringLiteral("card"),
    QStringLiteral("raised"),
    QStringLiteral("input"),
    QStringLiteral("border"),
    QStringLiteral("strongBorder"),
    QStringLiteral("shadow"),
    QStringLiteral("accent"),
    QStringLiteral("accentText"),
    QStringLiteral("danger"),
    QStringLiteral("link"),
    QStringLiteral("visitedLink"),
};

QString stylesheet_template() {
    return QStringLiteral(R"QSS(
QWidget {
    color: {{text}};
    selection-background-color: {{accent}};
    selection-color: {{accentText}};
}

QMainWindow,
QWidget#centralWidget {
    background-color: {{window}};
}

QTabWidget::pane {
    background-color: {{window}};
    border: 1px solid {{card}};
    border-radius: 10px;
    top: -1px;
}

QTabBar::tab {
    min-width: 92px;
    padding: 10px 18px;
    margin-right: 4px;
    color: {{secondaryText}};
    background-color: {{input}};
    border: 1px solid {{card}};
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
}

QTabBar::tab:hover {
    color: {{text}};
    background-color: {{card}};
}

QTabBar::tab:selected {
    color: {{accent}};
    background-color: {{card}};
    border-color: {{border}};
    border-bottom: 2px solid {{accent}};
}

QLabel#sortLabel,
QLabel#locationRequiredDescription,
QLabel#beatmapSettingsDescription {
    color: {{secondaryText}};
}

QLineEdit,
QComboBox {
    color: {{text}};
    background-color: {{input}};
    border: 1px solid {{border}};
    border-radius: 8px;
    padding: 0 12px;
}

QLineEdit:hover,
QComboBox:hover {
    border-color: {{strongBorder}};
}

QLineEdit:focus,
QComboBox:focus,
QComboBox:on {
    border-color: {{accent}};
}

QLineEdit:read-only {
    color: {{secondaryText}};
    background-color: {{shadow}};
}

QLineEdit:disabled,
QComboBox:disabled {
    color: {{disabledText}};
    background-color: {{input}};
    border-color: {{card}};
}

QComboBox::drop-down {
    width: 28px;
    border: none;
}

QComboBox QAbstractItemView {
    color: {{text}};
    background-color: {{card}};
    border: 1px solid {{strongBorder}};
    selection-color: {{text}};
    selection-background-color: {{raised}};
    outline: none;
}

QPushButton {
    min-height: 36px;
    padding: 0 16px;
    color: {{text}};
    background-color: {{card}};
    border: 1px solid {{border}};
    border-radius: 8px;
}

QPushButton:hover {
    color: {{visitedLink}};
    background-color: {{raised}};
    border-color: {{strongBorder}};
}

QPushButton:pressed {
    color: {{accentText}};
    background-color: {{accent}};
    border-color: {{accent}};
}

QPushButton:focus {
    border-color: {{accent}};
}

QPushButton:disabled {
    color: {{disabledText}};
    background-color: {{input}};
    border-color: {{card}};
}

QAbstractItemView {
    outline: none;
}

QScrollBar:vertical {
    width: 12px;
    margin: 2px;
    background-color: {{input}};
    border-radius: 6px;
}

QScrollBar:horizontal {
    height: 12px;
    margin: 2px;
    background-color: {{input}};
    border-radius: 6px;
}

QScrollBar::handle {
    min-width: 28px;
    min-height: 28px;
    background-color: {{raised}};
    border-radius: 5px;
}

QScrollBar::handle:hover {
    background-color: {{strongBorder}};
}

QScrollBar::add-line,
QScrollBar::sub-line,
QScrollBar::add-page,
QScrollBar::sub-page {
    width: 0;
    height: 0;
    background: transparent;
    border: none;
}

QToolTip {
    color: {{text}};
    background-color: {{card}};
    border: 1px solid {{strongBorder}};
    border-radius: 6px;
    padding: 6px 8px;
}

QMenu {
    color: {{text}};
    background-color: {{card}};
    border: 1px solid {{strongBorder}};
    border-radius: 8px;
    padding: 5px;
}

QMenu::item {
    padding: 7px 20px;
    border-radius: 5px;
}

QMenu::item:selected {
    color: {{accentText}};
    background-color: {{accent}};
}
)QSS");
}

bool read_json_object(QFile &file, QJsonObject &object) {
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Could not open JSON file" << file.fileName() << file.errorString();
        return false;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);

    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        qWarning() << "Could not parse JSON file" << file.fileName() << error.errorString();
        return false;
    }

    object = document.object();
    return true;
}

bool load_colours(const QJsonObject &theme, QHash<QString, QColor> &colours) {
    const QJsonObject colour_values = theme.value(QStringLiteral("colors")).toObject();

    for (const QString &name : required_colour_names) {
        const QColor colour(colour_values.value(name).toString());

        if (!colour.isValid()) {
            qWarning() << "Theme has a missing or invalid color:" << name;
            return false;
        }

        colours.insert(name, colour);
    }

    return true;
}

QPalette create_palette(const QHash<QString, QColor> &colours) {
    QPalette palette;

    palette.setColor(QPalette::Window, colours[QStringLiteral("window")]);
    palette.setColor(QPalette::WindowText, colours[QStringLiteral("text")]);
    palette.setColor(QPalette::Base, colours[QStringLiteral("card")]);
    palette.setColor(QPalette::AlternateBase, colours[QStringLiteral("raised")]);
    palette.setColor(QPalette::ToolTipBase, colours[QStringLiteral("card")]);
    palette.setColor(QPalette::ToolTipText, colours[QStringLiteral("text")]);
    palette.setColor(QPalette::Text, colours[QStringLiteral("text")]);
    palette.setColor(QPalette::Button, colours[QStringLiteral("card")]);
    palette.setColor(QPalette::ButtonText, colours[QStringLiteral("text")]);
    palette.setColor(QPalette::BrightText, colours[QStringLiteral("danger")]);
    palette.setColor(QPalette::Light, colours[QStringLiteral("strongBorder")]);
    palette.setColor(QPalette::Midlight, colours[QStringLiteral("raised")]);
    palette.setColor(QPalette::Mid, colours[QStringLiteral("border")]);
    palette.setColor(QPalette::Dark, colours[QStringLiteral("shadow")]);
    palette.setColor(QPalette::Shadow, colours[QStringLiteral("shadow")]);
    palette.setColor(QPalette::Highlight, colours[QStringLiteral("accent")]);
    palette.setColor(QPalette::HighlightedText, colours[QStringLiteral("accentText")]);
    palette.setColor(QPalette::Link, colours[QStringLiteral("link")]);
    palette.setColor(QPalette::LinkVisited, colours[QStringLiteral("visitedLink")]);
    palette.setColor(QPalette::PlaceholderText, colours[QStringLiteral("secondaryText")]);

    palette.setColor(QPalette::Disabled, QPalette::WindowText, colours[QStringLiteral("disabledText")]);
    palette.setColor(QPalette::Disabled, QPalette::Text, colours[QStringLiteral("disabledText")]);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, colours[QStringLiteral("disabledText")]);
    palette.setColor(QPalette::Disabled, QPalette::Base, colours[QStringLiteral("input")]);
    palette.setColor(QPalette::Disabled, QPalette::Button, colours[QStringLiteral("input")]);
    palette.setColor(QPalette::Disabled, QPalette::Highlight, colours[QStringLiteral("raised")]);
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, colours[QStringLiteral("secondaryText")]);

    return palette;
}

QString create_stylesheet(const QHash<QString, QColor> &colours) {
    QString stylesheet = stylesheet_template();

    for (auto iterator = colours.constBegin(); iterator != colours.constEnd(); ++iterator) {
        stylesheet.replace(QStringLiteral("{{%1}}").arg(iterator.key()), iterator.value().name(QColor::HexRgb));
    }

    return stylesheet;
}

} // namespace

ThemeManager::ThemeManager(QApplication &application) : m_application(application) {
    const QString config_directory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    m_config_file_path = QDir(config_directory).filePath(QStringLiteral("config.json"));
    m_custom_theme_directory_path = QDir(config_directory).filePath(QStringLiteral("themes"));
}

bool ThemeManager::load() {
    QString theme_id = default_theme_id;
    QFile config_file(m_config_file_path);
    bool should_write_default_config = !config_file.exists();

    if (config_file.exists()) {
        QJsonObject config;

        if (read_json_object(config_file, config)) {
            const QString configured_theme = config.value(QStringLiteral("appearance")).toObject().value(QStringLiteral("theme")).toString();

            if (!configured_theme.isEmpty()) {
                theme_id = configured_theme;
            } else {
                should_write_default_config = true;
            }
        }
    }

    if (!apply_theme(theme_id)) {
        qWarning() << "Could not load configured theme" << theme_id << "- falling back to" << default_theme_id;

        if (!apply_theme(default_theme_id)) {
            return false;
        }
    }

    if (should_write_default_config && !save_theme_selection(m_current_theme_id)) {
        qWarning() << "The theme was applied, but its selection could not be saved";
    }

    return true;
}

bool ThemeManager::set_theme(const QString &theme_id) {
    const QString previous_theme_id = m_current_theme_id;

    if (!apply_theme(theme_id)) {
        return false;
    }

    if (save_theme_selection(theme_id)) {
        return true;
    }

    if (!previous_theme_id.isEmpty()) {
        if (!apply_theme(previous_theme_id)) {
            qWarning() << "Could not restore previous theme" << previous_theme_id;
        }
    }

    return false;
}

const QString &ThemeManager::current_theme_id() const {
    return m_current_theme_id;
}

QStringList ThemeManager::available_theme_ids() const {
    QSet<QString> theme_ids = {default_theme_id};
    const QDir theme_directory(m_custom_theme_directory_path);

    for (const QString &file_name : theme_directory.entryList({QStringLiteral("*.json")}, QDir::Files)) {
        theme_ids.insert(QFileInfo(file_name).completeBaseName());
    }

    QStringList sorted_theme_ids(theme_ids.begin(), theme_ids.end());

    sorted_theme_ids.sort(Qt::CaseInsensitive);

    return sorted_theme_ids;
}

const QString &ThemeManager::config_file_path() const {
    return m_config_file_path;
}

const QString &ThemeManager::custom_theme_directory_path() const {
    return m_custom_theme_directory_path;
}

bool ThemeManager::apply_theme(const QString &theme_id) {
    static const QRegularExpression valid_id(QStringLiteral("^[A-Za-z0-9_-]+$"));

    if (!valid_id.match(theme_id).hasMatch()) {
        qWarning() << "Invalid theme id" << theme_id;
        return false;
    }

    const QString custom_path = QDir(m_custom_theme_directory_path).filePath(theme_id + QStringLiteral(".json"));
    const QString theme_path = QFileInfo::exists(custom_path) ? custom_path : QStringLiteral(":/themes/%1.json").arg(theme_id);
    QFile theme_file(theme_path);
    QJsonObject theme;

    if (!read_json_object(theme_file, theme)) {
        return false;
    }

    if (theme.value(QStringLiteral("schemaVersion")).toInt() != 1 || theme.value(QStringLiteral("id")).toString() != theme_id) {
        qWarning() << "Theme metadata is invalid in" << theme_path;
        return false;
    }

    QHash<QString, QColor> colours;

    if (!load_colours(theme, colours)) {
        qWarning() << "Theme colors are invalid in" << theme_path;
        return false;
    }

    const QString style = theme.value(QStringLiteral("style")).toString(QStringLiteral("Fusion"));

    m_application.setStyle(style);
    m_application.setPalette(create_palette(colours));
    m_application.setStyleSheet(create_stylesheet(colours));

    m_current_theme_id = theme_id;

    return true;
}

bool ThemeManager::save_theme_selection(const QString &theme_id) const {
    QJsonObject config;
    QFile existing_config(m_config_file_path);

    if (existing_config.exists() && !read_json_object(existing_config, config)) {
        qWarning() << "Refusing to overwrite invalid config file" << m_config_file_path;
        return false;
    }

    QJsonObject appearance = config.value(QStringLiteral("appearance")).toObject();

    appearance.insert(QStringLiteral("theme"), theme_id);
    config.insert(QStringLiteral("appearance"), appearance);

    if (!QDir().mkpath(QFileInfo(m_config_file_path).absolutePath())) {
        qWarning() << "Could not create config directory for" << m_config_file_path;
        return false;
    }

    QSaveFile config_file(m_config_file_path);

    if (!config_file.open(QIODevice::WriteOnly)) {
        qWarning() << "Could not write config file" << m_config_file_path << config_file.errorString();
        return false;
    }

    config_file.write(QJsonDocument(config).toJson(QJsonDocument::Indented));

    if (!config_file.commit()) {
        qWarning() << "Could not save config file" << m_config_file_path << config_file.errorString();
        return false;
    }

    return true;
}

} // namespace theme
