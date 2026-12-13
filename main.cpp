#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleFactory>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Smart Hospital ER Triage & Ward System"));
    QApplication::setOrganizationName(QStringLiteral("Smart Hospital"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#0f172a"));
    palette.setColor(QPalette::WindowText, QColor("#f8fafc"));
    palette.setColor(QPalette::Base, QColor("#0f172a"));
    palette.setColor(QPalette::AlternateBase, QColor("#1e293b"));
    palette.setColor(QPalette::Text, QColor("#f8fafc"));
    palette.setColor(QPalette::Button, QColor("#334155"));
    palette.setColor(QPalette::ButtonText, QColor("#f8fafc"));
    palette.setColor(QPalette::Highlight, QColor("#0284c7"));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    app.setPalette(palette);

    MainWindow window;
    window.show();
    return app.exec();
}
