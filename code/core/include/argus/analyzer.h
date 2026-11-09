#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "argus/analysis_observer.h"
#include "argus/report.h"
#include "argus/rule.h"
#include "argus/transaction_set.h"

namespace argus {

// Проганяє транзакції через набір правил і збирає результат у Report.
//
// Знає лише абстрактний Rule (інверсія залежностей): нові правила додаються через addRule,
// а код Analyzer не змінюється. Володіє правилами через unique_ptr — це композиція:
// правила живуть, поки живе аналізатор.
//
// Два режими. Пакетний: run(дані) — усе одразу. Живий: start(рахунки), а далі feed(транзакція)
// по одній, як вони приходили б у банку. run побудований на start і feed, тож логіка одна.
// В обох режимах підписані спостерігачі (AnalysisObserver) дізнаються про кожну транзакцію.
class Analyzer {
public:
    Analyzer() = default;
    // Правила й накопичений стан не копіюються (unique_ptr), але аналізатор можна переміщувати.
    Analyzer(Analyzer&&) = default;
    Analyzer& operator=(Analyzer&&) = default;

    // Кидає ValidationError, якщо rule порожній або правило з такою назвою вже є.
    void addRule(std::unique_ptr<Rule> rule);
    std::size_t ruleCount() const noexcept { return rules_.size(); }

    // Підписати спостерігача. Analyzer ним не володіє (агрегація): спостерігач має жити,
    // доки підписаний, і сам відписатися перед знищенням. Кидає ValidationError для nullptr.
    void subscribe(AnalysisObserver* observer);
    void unsubscribe(AnalysisObserver* observer);

    // Пакетний режим: аналізує всі транзакції набору в порядку часу. Кожне правило бачить лише
    // операції, що були до поточної. Стан правил скидається, тому run можна викликати повторно.
    Report run(const TransactionSet& data);

    // Живий режим. start скидає правила й звіт і бере з data лише рахунки; транзакції далі
    // подаються через feed. Повторний start починає все спочатку.
    void start(const TransactionSet& data);
    // Аналізує одну транзакцію, додає її в історію і повертає спрацювання.
    // Кидає ValidationError, якщо start не викликали або транзакція не підходить (повтор id,
    // невідомий рахунок, час назад); тоді ні правила, ні звіт не змінюються.
    std::vector<Finding> feed(const Transaction& transaction);

    bool isStarted() const noexcept { return seen_ != nullptr; }
    // Звіт живого режиму на цей момент. Кидає ValidationError, якщо start не викликали.
    const Report& liveReport() const;

private:
    std::vector<std::unique_ptr<Rule>> rules_;
    std::vector<AnalysisObserver*> observers_; // не володіє: лише знає, кому повідомити

    // Стан живого режиму. seen_ — минуле на момент поточної транзакції; unique_ptr, бо
    // TransactionSet не копіюється, а «ще не почали» зручно позначати як nullptr.
    std::unique_ptr<TransactionSet> seen_;
    Report report_;
};

} // namespace argus
