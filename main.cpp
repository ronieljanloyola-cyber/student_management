#include "MainWindow.h"

#include <QApplication>
#include <QEasingCurve>
#include <QPropertyAnimation>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion"); // Clean cross-platform UI theme
    app.setApplicationName("Academic Records & GWA Management System");

    MainWindow window;
    window.show();

    // Gentle fade-in so the app feels alive the moment it opens.
    QPropertyAnimation fade(&window, "windowOpacity");
    fade.setDuration(360);
    fade.setStartValue(0.0);
    fade.setEndValue(1.0);
    fade.setEasingCurve(QEasingCurve::OutCubic);
    fade.start();

    return app.exec();
}
