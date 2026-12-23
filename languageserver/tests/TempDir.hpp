#pragma once

#include <atomic>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <system_error>

namespace mtype::lsp::test {

namespace fs = std::filesystem;

class TempDir {
public:
    TempDir() {
        // create_directory claims the name: another test process that started
        // in the same second must not share (and delete) this directory.
        static std::atomic<int> counter{0};
        do {
            path_ = fs::temp_directory_path() / ("mtype_test_" + std::to_string(++counter)
                    + "_" + std::to_string(std::random_device{}()));
        } while (!fs::create_directory(path_));
    }

    ~TempDir() {
        // A destructor that throws ends the process.
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    std::string path() const { return path_.string(); }

    void createFile(const std::string& relativePath, const std::string& content) {
        fs::path filePath = path_ / relativePath;
        fs::create_directories(filePath.parent_path());
        std::ofstream out(filePath);
        out << content;
    }

private:
    fs::path path_;
};

} // namespace mtype::lsp::test
