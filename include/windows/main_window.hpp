#pragma once

#include "database/database.hpp"

#include <filesystem>
#include <memory>
#include <QMainWindow>

namespace Ui {
class MainWindow;
}

class QTimer;

namespace theme {
class ThemeManager;
}

namespace windows {

class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(database::Database &database, theme::ThemeManager &theme_manager, QWidget *parent = nullptr);
    ~MainWindow() override;

  private:
    std::unique_ptr<Ui::MainWindow> m_ui;

    database::Database &m_database;
    theme::ThemeManager &m_theme_manager;

    QString m_beatmap_location;
    QTimer *m_search_timer = nullptr;

    void load_settings();
    void populate_theme_picker();
    void select_beatmap_location();

    void load_database();
    void load_beatmaps(const std::filesystem::path &beatmap_directory);
    void populate_beatmap_library();
    void update_beatmap_page();
};

} // namespace windows
