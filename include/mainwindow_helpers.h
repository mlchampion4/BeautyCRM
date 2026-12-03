#ifndef MAINWINDOW_HELPERS_H
#define MAINWINDOW_HELPERS_H

#include <QAbstractItemView>
#include <QCryptographicHash>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QHeaderView>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QTableWidget>
#include <algorithm>
#include <ctime>

#include "status.h"

namespace salon_ui {

constexpr int kSlotStepMinutes = 30;
const QString kAdminLogin = QStringLiteral("admin");
const QString kAdminDefaultPass = QStringLiteral("admin123");
const QString kHashPrefix = QStringLiteral("sha256:");

inline QString hashPassword(const QString &plainPassword) {
    const QByteArray digest = QCryptographicHash::hash(
        plainPassword.toUtf8(), QCryptographicHash::Sha256);
    return kHashPrefix + QString::fromLatin1(digest.toHex());
}

inline bool isHashedPasswordFormat(const QString &storedPassword) {
    if (!storedPassword.startsWith(kHashPrefix)) return false;
    const QString hexPart = storedPassword.mid(kHashPrefix.size());
    if (hexPart.size() != 64) return false;
    static const QRegularExpression hexRe(QStringLiteral("^[0-9a-fA-F]{64}$"));
    return hexRe.match(hexPart).hasMatch();
}

inline bool verifyPassword(const QString &plainPassword, const QString &storedPassword) {
    if (plainPassword.isEmpty() || storedPassword.isEmpty()) return false;
    if (isHashedPasswordFormat(storedPassword)) {
        return QString::compare(hashPassword(plainPassword), storedPassword, Qt::CaseInsensitive) == 0;
    }
    return plainPassword == storedPassword;
}

inline QString adminPasswordHash() {
    const QString envPass = qEnvironmentVariable("SALON_ADMIN_PASSWORD");
    return hashPassword(envPass.isEmpty() ? kAdminDefaultPass : envPass);
}

inline bool isValidPhone(const QString &phone) {
    QString normalized = phone.trimmed();
    normalized.replace(QChar(0x00A0), QLatin1Char(' '));
    normalized.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral(" "));
    static const QRegularExpression re(
        QStringLiteral(R"(^\+375\s*(?:\((?:29|44|25|33)\)|(?:29|44|25|33))\s*\d{3}[\s-]?\d{2}[\s-]?\d{2}$)")
        );
    return re.match(normalized).hasMatch();
}

inline bool isValidEmail(const QString &email) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}$"));
    return re.match(email.trimmed()).hasMatch();
}

inline bool isValidLogin(const QString &login) {
    const QString s = login.trimmed();
    if (s.size() < 3 || s.size() > 64) return false;
    if (s.contains(' ')) return false;
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9._%+@-]{3,64}$"));
    return re.match(s).hasMatch();
}

inline bool isValidPassword(const QString &password) {
    if (password.size() < 4 || password.size() > 64) return false;
    return !password.contains(' ');
}

inline QString dataStorageDir() {
    const QString dirPath = QCoreApplication::applicationDirPath() + "/salon_data";
    QDir().mkpath(dirPath);
    return dirPath;
}

inline QString autoSaveFilePath() {
    return dataStorageDir() + "/salon_autosave.txt";
}

inline QString usersFilePath() {
    return dataStorageDir() + "/salon_users.txt";
}

inline QString escapeField(const QString &s) {
    QString out = s;
    out.replace("\\", "\\\\");
    out.replace("|", "\\p");
    out.replace("\n", "\\n");
    out.replace("\r", "");
    return out;
}

inline QString unescapeField(const QString &s) {
    QString out;
    out.reserve(s.size());
    for (int i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            const QChar nxt = s[i + 1];
            if (nxt == '\\') { out.append('\\'); ++i; continue; }
            if (nxt == 'p')  { out.append('|');  ++i; continue; }
            if (nxt == 'n')  { out.append('\n'); ++i; continue; }
        }
        out.append(s[i]);
    }
    return out;
}

inline void configureModalDialog(QDialog &dlg, int width = 460, int height = 260) {
    dlg.setMinimumSize(width, height);
    dlg.resize(width, height);
    dlg.setStyleSheet(R"(
        QDialog {
            background-color: #182232;
            color: #ffffff;
        }
        QLabel {
            background-color: transparent;
            color: #ffffff;
            font-size: 13px;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QDateTimeEdit {
            background-color: #f9fafb;
            color: #111827;
            border: 1px solid #475569;
            border-radius: 7px;
            padding: 6px 10px;
            min-height: 22px;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QDateTimeEdit:focus {
            background-color: #ffffff;
            color: #111827;
            border: 1px solid #3b82f6;
        }
        QComboBox QAbstractItemView {
            background-color: #ffffff;
            color: #111827;
            border: 1px solid #cbd5e1;
            selection-background-color: #dbeafe;
            selection-color: #1e3a8a;
        }
        QToolButton {
            background-color: #243247;
            color: #ffffff;
            border: 1px solid #475569;
            border-radius: 7px;
            padding: 6px 10px;
            min-height: 22px;
            font-size: 12px;
            font-weight: 600;
        }
        QToolButton:hover {
            background-color: #334155;
            color: #ffffff;
        }
        QToolButton:checked {
            background-color: #2563eb;
            color: #ffffff;
            border: 1px solid #60a5fa;
        }
        QPushButton {
            background-color: #243247;
            color: #ffffff;
            border: 1px solid #475569;
            border-radius: 7px;
            padding: 6px 14px;
            min-width: 80px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #334155;
            color: #ffffff;
        }
        QPushButton#primaryBtn {
            background-color: #2563eb;
            color: #ffffff;
            border: none;
        }
        QPushButton#primaryBtn:hover {
            background-color: #1d4ed8;
        }
    )");
}

inline QString statusToRussian(Status st) {
    switch (st) {
    case Status::PENDING:   return "Ожидает";
    case Status::CONFIRMED: return "Подтверждена";
    case Status::COMPLETED: return "Завершена";
    case Status::CANCELLED: return "Отменена";
    }
    return "Неизвестно";
}

inline QColor statusColor(Status st) {
    switch (st) {
    case Status::PENDING:   return QColor("#b45309");
    case Status::CONFIRMED: return QColor("#1d4ed8");
    case Status::COMPLETED: return QColor("#047857");
    case Status::CANCELLED: return QColor("#b91c1c");
    }
    return QColor("#374151");
}

inline void styleTable(QTableWidget *table) {
    if (!table) return;
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->setTextElideMode(Qt::ElideRight);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(44);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setMinimumSectionSize(55);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    table->setFrameShape(QFrame::NoFrame);
}

inline void fitColumnsToTable(QTableWidget *table,
                              const QList<int> &minWidths,
                              const QList<int> &flexWeights = {}) {
    if (!table || table->columnCount() == 0) return;

    const int cols = table->columnCount();
    const int availWidth = table->viewport()->width();
    if (availWidth <= 0) return;

    QList<int> widths;
    widths.reserve(cols);
    int totalMin = 0;

    for (int col = 0; col < cols; ++col) {
        const int baseMin = std::max(55, (col < minWidths.size()) ? minWidths[col] : 80);
        widths.append(baseMin);
        totalMin += baseMin;
    }

    if (availWidth > totalMin) {
        const int extra = availWidth - totalMin;
        int weightSum = 0;
        for (int col = 0; col < cols; ++col) {
            weightSum += (col < flexWeights.size()) ? std::max(0, flexWeights[col]) : 1;
        }
        if (weightSum > 0) {
            int distributed = 0;
            for (int col = 0; col < cols; ++col) {
                const int wgt = (col < flexWeights.size()) ? std::max(0, flexWeights[col]) : 1;
                if (col == cols - 1) {
                    widths[col] += (extra - distributed);
                } else {
                    const int add = (extra * wgt) / weightSum;
                    widths[col] += add;
                    distributed += add;
                }
            }
        } else {
            widths.last() += extra;
        }
    }

    for (int col = 0; col < cols; ++col) {
        table->setColumnWidth(col, widths[col]);
    }
}

inline bool isNoChangeOrSelfConflictMessage(const QString &msg) {
    const QString lower = msg.toLower();
    return lower.contains("изменен") ||
           lower.contains("уже существует") ||
           lower.contains("совпадает") ||
           lower.contains("no change");
}

}

#endif