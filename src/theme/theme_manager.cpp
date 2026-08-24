#include "theme/theme_manager.hpp"

#include <algorithm>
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

const QString default_theme_id = QStringLiteral("default");

const std::array<QString, 20> required_colour_names = {
    QStringLiteral("window"),
    QStringLiteral("tabWidgetPane"),
    QStringLiteral("tabBarBackground"),
    QStringLiteral("tabBarText"),
    QStringLiteral("tabBarHoveredBackground"),
    QStringLiteral("tabBarSelectedBackground"),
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
    background-color: {{tabWidgetPane}};
    border-top-left-radius: 0px;
    border-top-right-radius: 10px;
    border-bottom-left-radius: 10px;
    border-bottom-right-radius: 10px;
    top: -1px;
}

QTabBar::tab {
    min-width: 92px;
    padding: 10px 18px;
    margin-right: 4px;
    color: {{tabBarText}};
    background-color: {{tabBarBackground}};
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
}

QTabBar::tab:hover {
    color: {{text}};
    background-color: {{tabBarHoveredBackground}};
}

QTabBar::tab:selected {
    color: {{text}};
    background-color: {{tabBarSelectedBackground}};
    border-bottom: 2px solid {{accent}};
}

QLabel#sortLabel,
QLabel#orderLabel,
QLabel#locationRequiredDescription,
QLabel#appearanceSettingsDescription,
QLabel#beatmapSettingsDescription {
    color: {{text}};
}

QLineEdit,
QComboBox {
    color: {{text}};
    border-radius: 8px;
    padding: 0 12px;
}

QLineEdit {
    background-color: {{input}};
    border: 1px solid {{border}};
}

QLineEdit#searchLineEdit {
    background-color: {{searchBarBackground}};
    placeholder-text-color: {{searchBarPlaceholderText}};
    border: none;
}

QComboBox {
    color: {{comboBoxText}};
    background-color: {{comboBoxBackground}};
    border: none;
    combobox-popup: 0;
}

QLineEdit:hover {
    border-color: {{strongBorder}};
}

QComboBox:hover {
    color: {{comboBoxHoveredText}};
    background-color: {{comboBoxHoveredBackground}};
}

QLineEdit:focus {
    border-color: {{accent}};
}

QComboBox:on {
    color: {{comboBoxSelectedText}};
    background-color: {{comboBoxSelectedBackground}};
}

QLineEdit:read-only {
    color: {{secondaryText}};
    background-color: {{input}};
}

QLineEdit:disabled,
QComboBox:disabled {
    color: {{disabledText}};
    background-color: {{input}};
    border-color: {{border}};
}

QComboBox::drop-down {
    width: 28px;
    border: none;
}

QComboBox QAbstractItemView {
    color: {{comboBoxItemText}};
    background-color: {{comboBoxItemBackground}};
    border: none;
    border-radius: 8px;
    selection-color: {{comboBoxItemHoveredText}};
    selection-background-color: {{comboBoxItemHoveredBackground}};
    show-decoration-selected: 1;
    outline: none;
}

QPushButton {
    min-height: 36px;
    padding: 0 16px;
    color: {{pushButtonText}};
    background-color: {{pushButtonBackground}};
    border-radius: 8px;
}

QPushButton:hover {
    color: {{pushButtonHoveredText}};
    background-color: {{pushButtonHoveredBackground}};
}

QPushButton:pressed {
    color: {{accentText}};
    background-color: {{accent}};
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
    margin: 0;
    background-color: {{scrollBarBackground}};
    border: none;
    border-radius: 6px;
}

QScrollBar:horizontal {
    height: 12px;
    margin: 0;
    background-color: {{scrollBarBackground}};
    border: none;
    border-radius: 6px;
}

QScrollBar::handle {
    min-width: 28px;
    min-height: 28px;
    margin: 2px;
    background-color: {{scrollBarHandle}};
    border: none;
    border-radius: 4px;
}

QScrollBar::handle:hover {
    background-color: {{scrollBarHandleHovered}};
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

    const auto load_optional_colour = [&colour_values, &colours](const QString &name, const QString &fallback_name) {
        const QJsonValue value = colour_values.value(name);

        if (value.isUndefined()) {
            colours.insert(name, colours.value(fallback_name));
            return true;
        }

        const QColor colour(value.toString());

        if (!colour.isValid()) {
            qWarning() << "Theme has an invalid color:" << name;
            return false;
        }

        colours.insert(name, colour);
        return true;
    };

    return load_optional_colour(QStringLiteral("searchBarBackground"), QStringLiteral("input")) && load_optional_colour(QStringLiteral("searchBarPlaceholderText"), QStringLiteral("secondaryText")) && load_optional_colour(QStringLiteral("comboBoxBackground"), QStringLiteral("input")) &&
           load_optional_colour(QStringLiteral("comboBoxText"), QStringLiteral("text")) && load_optional_colour(QStringLiteral("comboBoxHoveredBackground"), QStringLiteral("raised")) && load_optional_colour(QStringLiteral("comboBoxHoveredText"), QStringLiteral("comboBoxText")) &&
           load_optional_colour(QStringLiteral("comboBoxSelectedBackground"), QStringLiteral("raised")) && load_optional_colour(QStringLiteral("comboBoxSelectedText"), QStringLiteral("comboBoxHoveredText")) &&
           load_optional_colour(QStringLiteral("comboBoxItemBackground"), QStringLiteral("comboBoxBackground")) && load_optional_colour(QStringLiteral("comboBoxItemText"), QStringLiteral("text")) &&
           load_optional_colour(QStringLiteral("comboBoxItemHoveredBackground"), QStringLiteral("comboBoxSelectedBackground")) && load_optional_colour(QStringLiteral("comboBoxItemHoveredText"), QStringLiteral("text")) &&
           load_optional_colour(QStringLiteral("beatmapCardBackground"), QStringLiteral("card")) && load_optional_colour(QStringLiteral("beatmapCardBackgroundHovered"), QStringLiteral("raised")) && load_optional_colour(QStringLiteral("tooltipBackground"), QStringLiteral("card")) &&
           load_optional_colour(QStringLiteral("tooltipText"), QStringLiteral("text")) && load_optional_colour(QStringLiteral("tooltipBorder"), QStringLiteral("strongBorder")) && load_optional_colour(QStringLiteral("scrollBarBackground"), QStringLiteral("input")) &&
           load_optional_colour(QStringLiteral("scrollBarHandle"), QStringLiteral("raised")) && load_optional_colour(QStringLiteral("scrollBarHandleHovered"), QStringLiteral("strongBorder")) && load_optional_colour(QStringLiteral("pushButtonBackground"), QStringLiteral("card")) &&
           load_optional_colour(QStringLiteral("pushButtonText"), QStringLiteral("text")) && load_optional_colour(QStringLiteral("pushButtonHoveredBackground"), QStringLiteral("raised")) && load_optional_colour(QStringLiteral("pushButtonHoveredText"), QStringLiteral("visitedLink"));
}

QPalette create_palette(const QHash<QString, QColor> &colours) {
    QPalette palette;

    palette.setColor(QPalette::Window, colours[QStringLiteral("window")]);
    palette.setColor(QPalette::WindowText, colours[QStringLiteral("text")]);
    palette.setColor(QPalette::Base, colours[QStringLiteral("card")]);
    palette.setColor(QPalette::AlternateBase, colours[QStringLiteral("raised")]);
    palette.setColor(QPalette::ToolTipBase, colours[QStringLiteral("tooltipBackground")]);
    palette.setColor(QPalette::ToolTipText, colours[QStringLiteral("tooltipText")]);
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

QString normalize_theme_id(QString theme_id) {
    theme_id = theme_id.trimmed();

    if (theme_id.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive)) {
        theme_id.chop(5);
    }

    return theme_id;
}

QString theme_path(const QString &theme_id, const QString &custom_theme_directory_path) {
    const QString custom_path = QDir(custom_theme_directory_path).filePath(theme_id + QStringLiteral(".json"));

    return QFileInfo::exists(custom_path) ? custom_path : QStringLiteral(":/themes/%1.json").arg(theme_id);
}

bool has_supported_metadata(const QJsonObject &theme, const QString &theme_id, const QString &path) {
    const QJsonValue schema_version = theme.value(QStringLiteral("schemaVersion"));

    if ((!schema_version.isUndefined() && schema_version.toInt() != 1) || theme.value(QStringLiteral("id")).toString() != theme_id) {
        qWarning() << "Theme metadata is invalid in" << path;
        return false;
    }

    return true;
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
    bool should_save_selection = !config_file.exists();

    if (config_file.exists()) {
        QJsonObject config;

        if (read_json_object(config_file, config)) {
            const QString configured_theme = config.value(QStringLiteral("appearance")).toObject().value(QStringLiteral("theme")).toString();

            if (!configured_theme.isEmpty()) {
                theme_id = normalize_theme_id(configured_theme);
                should_save_selection = theme_id != configured_theme;
            } else {
                should_save_selection = true;
            }
        }
    }

    if (!apply_theme(theme_id)) {
        qWarning() << "Could not load configured theme" << theme_id << "- falling back to" << default_theme_id;

        if (!apply_theme(default_theme_id)) {
            return false;
        }

        should_save_selection = true;
    }

    if (should_save_selection && !save_theme_selection(m_current_theme_id)) {
        qWarning() << "The theme was applied, but its selection could not be saved";
    }

    return true;
}

bool ThemeManager::set_theme(const QString &theme_id) {
    const QString normalized_theme_id = normalize_theme_id(theme_id);
    const QString previous_theme_id = m_current_theme_id;

    if (!apply_theme(normalized_theme_id)) {
        return false;
    }

    if (save_theme_selection(normalized_theme_id)) {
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

QList<ThemeInfo> ThemeManager::available_themes() const {
    QSet<QString> theme_ids;

    for (const QString &directory_path : {QStringLiteral(":/themes"), m_custom_theme_directory_path}) {
        const QDir theme_directory(directory_path);

        for (const QString &file_name : theme_directory.entryList({QStringLiteral("*.json")}, QDir::Files)) {
            theme_ids.insert(QFileInfo(file_name).completeBaseName());
        }
    }

    QList<ThemeInfo> themes;

    for (const QString &theme_id : theme_ids) {
        const QString path = theme_path(theme_id, m_custom_theme_directory_path);
        QFile theme_file(path);
        QJsonObject theme;

        if (!read_json_object(theme_file, theme) || !has_supported_metadata(theme, theme_id, path)) {
            continue;
        }

        const QString display_name = theme.value(QStringLiteral("displayName")).toString(theme_id);

        themes.append({theme_id, display_name});
    }

    std::sort(themes.begin(), themes.end(), [](const ThemeInfo &left, const ThemeInfo &right) {
        return QString::compare(left.display_name, right.display_name, Qt::CaseInsensitive) < 0;
    });

    return themes;
}

const QString &ThemeManager::config_file_path() const {
    return m_config_file_path;
}

const QString &ThemeManager::custom_theme_directory_path() const {
    return m_custom_theme_directory_path;
}

bool ThemeManager::apply_theme(const QString &theme_id) {
    static const QRegularExpression valid_id(QStringLiteral("^[A-Za-z0-9_-]+$"));
    const QString normalized_theme_id = normalize_theme_id(theme_id);

    if (!valid_id.match(normalized_theme_id).hasMatch()) {
        qWarning() << "Invalid theme id" << theme_id;
        return false;
    }

    const QString path = theme_path(normalized_theme_id, m_custom_theme_directory_path);
    QFile theme_file(path);

    QJsonObject theme;

    if (!read_json_object(theme_file, theme)) {
        return false;
    }

    if (!has_supported_metadata(theme, normalized_theme_id, path)) {
        return false;
    }

    QHash<QString, QColor> colours;

    if (!load_colours(theme, colours)) {
        qWarning() << "Theme colors are invalid in" << path;
        return false;
    }

    const QString style = theme.value(QStringLiteral("style")).toString(QStringLiteral("Fusion"));

    m_application.setStyle(style);
    m_application.setPalette(create_palette(colours));
    m_application.setProperty("ducksuBeatmapCardBackground", colours[QStringLiteral("beatmapCardBackground")]);
    m_application.setProperty("ducksuBeatmapCardBackgroundHovered", colours[QStringLiteral("beatmapCardBackgroundHovered")]);
    m_application.setProperty("ducksuTooltipBorder", colours[QStringLiteral("tooltipBorder")]);
    m_application.setStyleSheet(create_stylesheet(colours));

    m_current_theme_id = normalized_theme_id;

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
