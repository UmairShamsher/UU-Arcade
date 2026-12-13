#ifndef VALIDATION_H
#define VALIDATION_H

#include <QString>

// Input checks shared by the Login and Players screens.
// Each one returns an empty string if the input is fine, else the error.
namespace Validation {

inline QString checkId(const QString &text, int &id) {
    QString t = text.trimmed();
    if (t.isEmpty()) return "Player ID is required.";
    for (int i = 0; i < t.length(); i++)
        if (!t[i].isDigit()) return "Player ID must contain digits only.";
    if (t.length() > 9) return "Player ID can have at most 9 digits.";
    id = t.toInt();
    if (id <= 0) return "Player ID must be greater than 0.";
    return "";
}

inline QString checkName(const QString &text) {
    QString t = text.trimmed();
    if (t.isEmpty()) return "Name is required.";
    if (t.length() < 2) return "Name is too short (at least 2 letters).";
    if (t.length() > 30) return "Name is too long (at most 30 characters).";
    for (int i = 0; i < t.length(); i++) {
        QChar c = t[i];
        if (!c.isLetter() && c != ' ' && c != '.' && c != '-')
            return "Name can only contain letters, spaces, '.' and '-'.";
    }
    return "";
}

inline QString checkPassword(const QString &text) {
    if (text.isEmpty()) return "Password is required.";
    if (text.length() < 4) return "Password must be at least 4 characters.";
    if (text.contains(' ')) return "Password cannot contain spaces.";
    return "";
}

}

#endif
