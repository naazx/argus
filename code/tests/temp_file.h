#pragma once

#include <filesystem>
#include <fstream>
#include <string>

// Тимчасовий файл із заданим вмістом; видаляється, коли об'єкт виходить з області видимості.
// Кожен файл лежить в окремій папці, тому зберігає саме ту назву, яку йому дали.
class TempFile {
public:
    explicit TempFile(const std::string& content, const std::string& name = "data.csv")
        : dir_(std::filesystem::temp_directory_path() / ("argus_test_" + std::to_string(counter_++)))
        , path_(dir_ / name)
    {
        std::filesystem::create_directories(dir_);
        std::ofstream(path_, std::ios::binary) << content;
    }

    ~TempFile() { std::filesystem::remove_all(dir_); }

    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    const std::filesystem::path& path() const { return path_; }

private:
    static inline int counter_ = 0;
    std::filesystem::path dir_;
    std::filesystem::path path_;
};
