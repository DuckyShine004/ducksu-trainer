#include "database/database.hpp"
#include "theme/theme_manager.hpp"
#include "windows/main_window.hpp"

#include <QApplication>
#include <QFontDatabase>

int main(int argc, char *argv[]) {
    QApplication application(argc, argv);

    theme::ThemeManager theme_manager(application);

    if (!theme_manager.load()) {
        qWarning() << "Failed to load application theme";
    }

    const int font_id = QFontDatabase::addApplicationFont(":/fonts/comfortaa.ttf");

    if (font_id == -1) {
        qWarning() << "Failed to load bundled font";
    } else {
        const QStringList families = QFontDatabase::applicationFontFamilies(font_id);

        if (!families.isEmpty()) {
            QFont font(families.constFirst());
            font.setPointSize(10);

            application.setFont(font);
        }
    }

    database::Database database;

    windows::MainWindow window(database, theme_manager);
    window.show();

    return application.exec();
}
