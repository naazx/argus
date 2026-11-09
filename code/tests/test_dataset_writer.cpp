#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "argus/dataset_loader.h"
#include "argus/dataset_writer.h"
#include "argus/default_generator.h"
#include "argus/errors.h"

using namespace argus;

namespace {

// Тимчасова папка, яка видаляється разом з об'єктом (RAII, як TempFile).
class TempDirectory {
public:
    TempDirectory()
        : path_(std::filesystem::temp_directory_path() / ("argus_writer_" + std::to_string(counter_++)))
    {
        std::filesystem::remove_all(path_);
    }
    ~TempDirectory() { std::filesystem::remove_all(path_); }
    TempDirectory(const TempDirectory&) = delete;
    TempDirectory& operator=(const TempDirectory&) = delete;

    const std::filesystem::path& path() const { return path_; }

private:
    static inline int counter_ = 0;
    std::filesystem::path path_;
};

} // namespace

TEST_CASE("DatasetWriter::quote")
{
    CHECK(DatasetWriter::quote("ACC001") == "ACC001");
    CHECK(DatasetWriter::quote("") == "");
    CHECK(DatasetWriter::quote("Коваль, Петро") == "\"Коваль, Петро\"");
    CHECK(DatasetWriter::quote("ТОВ \"Сонях\"") == "\"ТОВ \"\"Сонях\"\"\"");
    CHECK(DatasetWriter::quote(" пробіл") == "\" пробіл\"");
}

TEST_CASE("DatasetWriter: записане читається назад без втрат")
{
    const GeneratedData original = makeDefaultGenerator(5).generate();
    const TempDirectory dir;
    DatasetWriter().write(dir.path() / "nested", original.data, original.labels); // папки ще немає

    const DatasetLoader loader;
    LoadResult loaded = loader.load(dir.path() / "nested/accounts.csv", dir.path() / "nested/transactions.csv");
    const Labels labels = loader.loadLabels(dir.path() / "nested/labels.csv", loaded.problems);

    CHECK(loaded.problems.empty());
    CHECK(loaded.data.accounts().size() == original.data.accounts().size());
    REQUIRE(loaded.data.transactionCount() == original.data.transactionCount());
    for (std::size_t i = 0; i < original.data.transactionCount(); ++i) {
        const Transaction& a = original.data.transactions()[i];
        const Transaction& b = loaded.data.transactions()[i];
        CHECK(a.id() == b.id());
        CHECK(a.timestamp() == b.timestamp());
        CHECK(a.amount() == b.amount());
        CHECK(a.from() == b.from());
    }
    CHECK(labels.count() == original.labels.count());
    CHECK(labels.all() == original.labels.all());
}

TEST_CASE("DatasetWriter: не вдалося записати")
{
    // Шлях, де замість папки лежить файл: створити в ньому папку не можна.
    const TempDirectory dir;
    std::filesystem::create_directories(dir.path());
    const auto blocker = dir.path() / "file";
    { std::ofstream(blocker) << "x"; }

    CHECK_THROWS_AS(DatasetWriter().write(blocker / "data", TransactionSet(), Labels()), FileError);
}
