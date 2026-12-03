#include <QApplication>
#include <QMessageBox>
#include <QPalette>
#include <QStyleFactory>
#include <cstdlib>
#include <exception>
#include <string>

#include "bank_rules/admin_service.h"
#include "bank_rules/auth_rules.h"
#include "bank_rules/bank_service.h"
#include "bank_rules/session.h"
#include "db/storage.h"
#include "gui/atm_window.h"
#include "hashing/PINtohash.h"

static void applyClassicLightPalette(QApplication& app) {
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#F0F0F0"));
    pal.setColor(QPalette::WindowText, QColor("#000000"));
    pal.setColor(QPalette::Base, QColor("#FFFFFF"));
    pal.setColor(QPalette::AlternateBase, QColor("#F7F7F7"));
    pal.setColor(QPalette::ToolTipBase, QColor("#FFFFE1"));
    pal.setColor(QPalette::ToolTipText, QColor("#000000"));
    pal.setColor(QPalette::Text, QColor("#000000"));
    pal.setColor(QPalette::Button, QColor("#E1E1E1"));
    pal.setColor(QPalette::ButtonText, QColor("#000000"));
    pal.setColor(QPalette::BrightText, QColor("#FF0000"));
    pal.setColor(QPalette::Highlight, QColor("#3399FF"));
    pal.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    pal.setColor(QPalette::PlaceholderText, QColor("#7A7A7A"));
    app.setPalette(pal);

    app.setStyleSheet(R"(
        * {
            font-family: "Segoe UI", "Tahoma", sans-serif;
            font-size: 13px;
            color: #000000;
        }
        QMainWindow, QDialog, QMessageBox {
            background-color: #F0F0F0;
        }
        QWidget#CardPanel {
            background-color: #F8F8F8;
            border: 1px solid #A0A0A0;
            border-radius: 0px;
        }
        QLabel#TitleLabel {
            font-size: 18px;
            font-weight: 700;
            color: #000000;
        }
        QLabel#SubtitleLabel {
            font-size: 13px;
            color: #333333;
        }
        QLabel#ErrorLabel {
            font-size: 12px;
            font-weight: 600;
            color: #B00000;
        }
        QLineEdit {
            padding: 6px 8px;
            background-color: #FFFFFF;
            color: #000000;
            border: 1px solid #7A7A7A;
            border-radius: 0px;
            selection-background-color: #3399FF;
            selection-color: #FFFFFF;
        }
        QLineEdit:focus {
            border: 1px solid #0078D7;
        }
        QPushButton {
            padding: 6px 14px;
            background-color: #E1E1E1;
            color: #000000;
            border: 1px solid #ADADAD;
            border-radius: 0px;
            min-height: 24px;
        }
        QPushButton:hover {
            background-color: #E5F1FB;
            border: 1px solid #0078D7;
        }
        QPushButton:pressed {
            background-color: #CCE4F7;
            border: 1px solid #005499;
        }
        QPushButton#KeypadBtn {
            background-color: #E8E8E8;
            color: #000000;
            border: 1px solid #999999;
            font-size: 14px;
            font-weight: 600;
            min-height: 36px;
        }
        QPushButton#KeypadBtn:hover {
            background-color: #E5F1FB;
            border: 1px solid #0078D7;
        }
        QTableWidget {
            background-color: #FFFFFF;
            alternate-background-color: #F7F7F7;
            color: #000000;
            border: 1px solid #A0A0A0;
            border-radius: 0px;
            gridline-color: #D9D9D9;
            selection-background-color: #3399FF;
            selection-color: #FFFFFF;
        }
        QTableWidget::item {
            color: #000000;
            padding: 3px 6px;
        }
        QTableWidget::item:selected {
            background-color: #3399FF;
            color: #FFFFFF;
        }
        QHeaderView::section {
            background-color: #E1E1E1;
            color: #000000;
            padding: 5px 8px;
            font-weight: 600;
            border: none;
            border-right: 1px solid #BDBDBD;
            border-bottom: 1px solid #A0A0A0;
        }
    )");
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    applyClassicLightPalette(app);

    try {
        const char* envUrl = std::getenv("ATM_DB_URL");
        const std::string dbUrl = envUrl ? envUrl : "postgresql://atm:atm@localhost:5432/atm";

        Storage db(dbUrl);
        db.initSchema(ATM_SCHEMA_PATH);
        Pinhasher hasher;
        Session session;

        AuthRules auth(db, db, hasher, session);
        BankService bank(db, db, session);
        AdminService admin(db, db, db, hasher);

        if (auth.checkAdminPass("ifiwereyou")) {
            QMessageBox::information(
                nullptr, "Первый запуск",
                "Задан пароль администратора по умолчанию: ifiwereyou");
        }

        AtmWindow window(auth, bank, admin, session);
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(
            nullptr, "Критическая ошибка запуска",
            QString("Не удалось запустить приложение:\n%1").arg(QString::fromUtf8(e.what())));
        return 1;
    }
}
