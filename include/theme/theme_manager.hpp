#pragma once

#include <QList>
#include <QString>

class QApplication;

namespace theme {

struct ThemeInfo {
    QString id;
    QString display_name;
};

class ThemeManager final {
  public:
    explicit ThemeManager(QApplication &application);

    [[nodiscard]] bool load();
    [[nodiscard]] bool set_theme(const QString &theme_id);

    [[nodiscard]] const QString &current_theme_id() const;
    [[nodiscard]] QList<ThemeInfo> available_themes() const;
    [[nodiscard]] const QString &config_file_path() const;
    [[nodiscard]] const QString &custom_theme_directory_path() const;

  private:
    [[nodiscard]] bool apply_theme(const QString &theme_id);
    [[nodiscard]] bool save_theme_selection(const QString &theme_id) const;

    QApplication &m_application;
    QString m_config_file_path;
    QString m_custom_theme_directory_path;
    QString m_current_theme_id;
};

} // namespace theme
