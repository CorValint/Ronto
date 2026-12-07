#include "i18n.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>

I18n::I18n() {
    QFile f(":/strings.json");
    if (!f.open(QIODevice::ReadOnly)) return;
    const QJsonArray arr = QJsonDocument::fromJson(f.readAll()).object().value("languages").toArray();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        const QString code = o.value("code").toString();
        order << code;
        langs.insert(code, o);
    }
}

const I18n &I18n::instance() {
    static const I18n i;
    return i;
}

QString I18n::nativeName(const QString &code) const { return langs.value(code).value("name").toString(code); }

QString I18n::resolve(const QString &setting) const {
    if (langs.contains(setting)) return setting;
    for (const QString &ui : QLocale::system().uiLanguages()) {   // e.g. "pt-BR", "hu-HU"
        const QString c = ui.left(2).toLower();
        if (langs.contains(c)) return c;
    }
    return "en";
}

QString I18n::text(const QString &code, const QString &key) const {
    const QString s = langs.value(code).value("strings").toObject().value(key).toString();
    if (!s.isEmpty()) return s;
    return langs.value("en").value("strings").toObject().value(key).toString(key);
}

QString I18n::level(const QString &code, int index) const {
    QJsonArray a = langs.value(code).value("levels").toArray();
    if (index >= a.size()) a = langs.value("en").value("levels").toArray();
    return a.at(index).toString();
}
