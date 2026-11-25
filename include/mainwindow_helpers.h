#pragma once

#include <QColor>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QList>
#include <QRegularExpression>
#include <QSizePolicy>
#include <QString>
#include <QTableWidget>

#include "status.h"

namespace salon_ui {

constexpr const char* kAutoSaveFileName = "salon_data.txt";
constexpr const char* kUsersFileName = "salon_users.txt";
constexpr const char* kAdminLogin = "admin";
constexpr const char* kAdminPassword = "admin123";
constexpr int kSlotStepMinutes = 30;

constexpr const char* kModalWhiteTextStyle = R"(
    QDialog {
        background-color: #182232;
        color: #ffffff;
    }
    QDialog QLabel,
    QDialog QCheckBox {
        color: #ffffff;
        background-color: transparent;
    }
    QDialog QLineEdit,
    QDialog QComboBox,
    QDialog QDateEdit,
    QDialog QDateTimeEdit,
    QDialog QDoubleSpinBox,
    QDialog QSpinBox {
        background-color: #243247;
        color: #ffffff;
        border: 1px solid #475569;
        border-radius: 7px;
        padding: 6px 10px;
        min-height: 22px;
    }
    QDialog QLineEdit:focus,
    QDialog QComboBox:focus,
    QDialog QDateEdit:focus,
    QDialog QDateTimeEdit:focus,
    QDialog QDoubleSpinBox:focus,
    QDialog QSpinBox:focus {
        border: 1px solid #60a5fa;
        background-color: #1e293b;
        color: #ffffff;
    }
    QDialog QLineEdit:read-only {
        background-color: #1e293b;
        color: #e2e8f0;
    }
    QDialog QComboBox QAbstractItemView {
        background-color: #1e293b;
        color: #ffffff;
        border: 1px solid #475569;
        selection-background-color: #2563eb;
        selection-color: #ffffff;
        outline: none;
    }
    QDialog QComboBox QAbstractItemView::item {
        color: #ffffff;
        background-color: #1e293b;
        padding: 6px 10px;
        min-height: 22px;
    }
    QDialog QComboBox QAbstractItemView::item:hover,
    QDialog QComboBox QAbstractItemView::item:selected {
        background-color: #2563eb;
        color: #ffffff;
    }
    QDialog QPushButton {
        background-color: #243247;
        color: #ffffff;
        border: 1px solid #475569;
        border-radius: 7px;
        padding: 7px 16px;
        font-weight: 600;
    }
    QDialog QPushButton:hover {
        background-color: #334155;
        color: #ffffff;
    }
    QDialog QPushButton#primaryBtn {
        background-color: #2563eb;
        color: #ffffff;
        border: none;
    }
    QDialog QPushButton#primaryBtn:hover {
        background-color: #1d4ed8;
        color: #ffffff;
    }
)";

inline QString autoSaveFilePath() {
    return QDir(QCoreApplication::applicationDirPath()).filePath(kAutoSaveFileName);
}

inline QString usersFilePath() {
    return QDir(QCoreApplication::applicationDirPath()).filePath(kUsersFileName);
}

inline bool isValidPhone(const QString &phone) {
    static const QRegularExpression re(R"(^\+375 \(\d{2}\) \d{3}-\d{2}-\d{2}$)");
    return re.match(phone.trimmed()).hasMatch();
}

inline bool isValidEmail(const QString &email) {
    static const QRegularExpression re(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
    return re.match(email.trimmed()).hasMatch();
}

inline bool isValidLogin(const QString &login) {
    static const QRegularExpression re(R"(^[A-Za-z0-9._%+-@]{3,64}$)");
    return re.match(login.trimmed()).hasMatch();
}

inline bool isValidPassword(const QString &password) {
    static const QRegularExpression re(R"(^[^\s]{4,64}$)");
    return re.match(password).hasMatch();
}

inline bool isNoChangeOrSelfConflictMessage(const QString &msg) {
    const QString lower = msg.toLower();
    return lower.contains("не изменил") ||
           lower.contains("без изменен") ||
           lower.contains("совпада") ||
           lower.contains("уже существует") ||
           lower.contains("дублик") ||
           lower.contains("already exists") ||
           lower.contains("no change");
}

inline QString escapeField(const QString &value) {
    QString out = value;
    out.replace("\\", "\\\\");
    out.replace("|", "\\p");
    out.replace("\n", "\\n");
    out.replace("\r", "");
    return out;
}

inline QString unescapeField(const QString &value) {
    QString out;
    out.reserve(value.size());
    for (int i = 0; i < value.size(); ++i) {
        if (value[i] == '\\' && i + 1 < value.size()) {
            const QChar next = value[i + 1];
            if (next == '\\') {
                out.append('\\');
            } else if (next == 'p') {
                out.append('|');
            } else if (next == 'n') {
                out.append('\n');
            } else {
                out.append(next);
            }
            ++i;
        } else {
            out.append(value[i]);
        }
    }
    return out;
}

inline QString statusToRussian(Status status) {
    switch (status) {
    case Status::PENDING:   return "Ожидает";
    case Status::CONFIRMED: return "Подтверждена";
    case Status::COMPLETED: return "Завершена";
    case Status::CANCELLED: return "Отменена";
    }
    return "Неизвестно";
}

inline QColor statusColor(Status status) {
    switch (status) {
    case Status::PENDING:   return QColor("#d97706");
    case Status::CONFIRMED: return QColor("#2563eb");
    case Status::COMPLETED: return QColor("#059669");
    case Status::CANCELLED: return QColor("#dc2626");
    }
    return QColor("#374151");
}

inline void styleTable(QTableWidget *table) {
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setShowGrid(false);
    table->setFrameShape(QFrame::NoFrame);
    table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

inline void fitColumnsToTable(QTableWidget *table,
                              const QList<int> &minWidths,
                              const QList<int> &flexWeights = {}) {
    if (!table || table->columnCount() == 0) return;

    const int cols = table->columnCount();
    table->resizeColumnsToContents();

    QList<int> widths;
    widths.reserve(cols);
    int totalWidth = 0;

    for (int col = 0; col < cols; ++col) {
        int w = table->columnWidth(col) + 28;
        if (col < minWidths.size() && w < minWidths[col]) {
            w = minWidths[col];
        }
        widths.append(w);
        totalWidth += w;
    }

    const int availWidth = table->viewport()->width();
    if (availWidth > totalWidth) {
        int extra = availWidth - totalWidth;
        int weightSum = 0;
        for (int col = 0; col < cols; ++col) {
            weightSum += (col < flexWeights.size()) ? flexWeights[col] : 1;
        }
        if (weightSum > 0) {
            int distributed = 0;
            for (int col = 0; col < cols; ++col) {
                const int wgt = (col < flexWeights.size()) ? flexWeights[col] : 1;
                if (col == cols - 1) {
                    widths[col] += (extra - distributed);
                } else {
                    const int add = (extra * wgt) / weightSum;
                    widths[col] += add;
                    distributed += add;
                }
            }
        }
    }

    for (int col = 0; col < cols; ++col) {
        table->setColumnWidth(col, widths[col]);
    }
}

inline void configureModalDialog(QDialog &dlg, int width, int height) {
    dlg.setMinimumSize(width, height);
    dlg.resize(width, height);
    dlg.setStyleSheet(QString::fromLatin1(kModalWhiteTextStyle));
    if (auto *layout = qobject_cast<QFormLayout*>(dlg.layout())) {
        layout->setContentsMargins(20, 18, 20, 18);
        layout->setHorizontalSpacing(14);
        layout->setVerticalSpacing(12);
    }
}

}