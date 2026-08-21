#pragma once

#include <memory>
#include <QMainWindow>

namespace Ui {
class MainWindow;
}

namespace windows {

class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

  private:
    std::unique_ptr<Ui::MainWindow> m_ui;

    QString m_beatmap_location;

    void load_settings();
    void select_beatmap_location();

    void update_beatmap_page();
};

} // namespace windows
