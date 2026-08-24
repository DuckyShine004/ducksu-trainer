#pragma once

#include "database/database.hpp"

#include <filesystem>
#include <memory>
#include <QMainWindow>

namespace Ui {
class MainWindow;
}

namespace windows {

class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(database::Database &database, QWidget *parent = nullptr);
    ~MainWindow() override;

  private:
    std::unique_ptr<Ui::MainWindow> m_ui;

    database::Database &m_database;

    QString m_beatmap_location;

    void load_settings();
    void select_beatmap_location();

    void load_database();
    void load_beatmaps(const std::filesystem::path &beatmap_directory);
    void populate_beatmap_library();
    void update_beatmap_page();
};

} // namespace windows
