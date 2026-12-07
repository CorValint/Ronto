#pragma once
#include <QJsonObject>
#include <QMap>
#include <QString>
#include <QStringList>

// UI translations. The data lives in i18n/strings.json, shared with the Android app.
class I18n {
public:
    static const I18n &instance();
    QStringList codes() const { return order; }
    QString nativeName(const QString &code) const;
    bool has(const QString &code) const { return langs.contains(code); }
    // "system" -> best match for the system UI language, falling back to English
    QString resolve(const QString &setting) const;
    QString text(const QString &code, const QString &key) const;   // falls back to English
    QString level(const QString &code, int index) const;           // humorous level name, index 0..9

private:
    I18n();
    QStringList order;
    QMap<QString, QJsonObject> langs;
};
