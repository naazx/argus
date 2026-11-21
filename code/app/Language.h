#pragma once

#include <QString>

class QTranslator;

namespace language {

inline constexpr const char* kEnglish = "en";
inline constexpr const char* kUkrainian = "uk";

QString saved();
void save(const QString& code);

// Loads the translation for the saved language; English needs none.
bool load(QTranslator& translator);

} // namespace language
