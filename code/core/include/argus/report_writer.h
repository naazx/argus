#pragma once

#include <filesystem>
#include <memory>
#include <ostream>

#include "argus/report.h"
#include "argus/transaction_set.h"

namespace argus {

// Записує звіт аналізу у файл. Абстрактний клас з шаблонним методом (Template Method):
// write відкриває файл, викликає writeTo нащадка і перевіряє, що все записалось, — це
// однаково для всіх форматів. Нащадки визначають лише сам формат.
// Новий формат (наприклад, HTML) — новий нащадок, решта коду не змінюється.
class ReportWriter {
public:
    virtual ~ReportWriter() = default;

    // data потрібен, щоб до кожного спрацювання дописати час, рахунки і суму транзакції.
    // Кидає FileError, якщо файл не відкрився або не записався.
    void write(const std::filesystem::path& file, const Report& report, const TransactionSet& data) const;

    // Фабричний метод: вибирає формат за розширенням файлу (.csv або .json).
    // Кидає ValidationError для іншого розширення.
    static std::unique_ptr<ReportWriter> forFile(const std::filesystem::path& file);

protected:
    virtual void writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const = 0;
};

// Таблиця спрацювань: один рядок — одне спрацювання правила. Відкривається в Excel.
class CsvReportWriter final : public ReportWriter {
protected:
    void writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const override;
};

// Повний звіт: зведення, статистика за правилами і всі спрацювання. Зручно читати програмою.
class JsonReportWriter final : public ReportWriter {
protected:
    void writeTo(std::ostream& out, const Report& report, const TransactionSet& data) const override;
};

} // namespace argus
