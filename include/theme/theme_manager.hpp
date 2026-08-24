#pragma once

#include <QString>
#include <QStringList>

class QApplication;

namespace theme {

class ThemeManager final {
  public:
    explicit ThemeManager(QApplication &application);

    [[nodiscard]] bool load();
    [[nodiscard]] bool set_theme(const QString &theme_id);

    [[nodiscard]] const QString &current_theme_id() const;
    [[nodiscard]] QStringList available_theme_ids() const;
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
