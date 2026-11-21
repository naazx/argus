#include "Language.h"

#include <QSettings>
#include <QTranslator>

namespace language {

namespace {

const char* kKey = "appearance/language";

} // namespace

QString saved()
{
    const QString code = QSettings().value(kKey, kEnglish).toString();
    return code == kUkrainian ? QString(kUkrainian) : QString(kEnglish);
}

void save(const QString& code)
{
    QSettings().setValue(kKey, code);
}

bool load(QTranslator& translator)
{
    const QString code = saved();
    return code != kEnglish && translator.load(":/i18n/argus_" + code + ".qm");
}

} // namespace language
