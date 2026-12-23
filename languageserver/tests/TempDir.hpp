#pragma once

#include "../src/utils/PathText.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <system_error>
#include <thread>

namespace mtype::lsp::test {

namespace fs = std::filesystem;

class TempDir {
public:
    TempDir() {
        // create_directory answers false for a folder that exists, so test
        // processes running side by side never share one.
        std::random_device random;
        do {
            path_ = fs::temp_directory_path() / ("mtype_test_" + std::to_string(random()));
        } while (!fs::create_directory(path_));
    }

    // Windows refuses to delete a file or folder that something else (a virus
    // scanner, the indexer) has open for a moment: try again. Nothing may
    // throw here; a folder that stays in use is left behind.
    ~TempDir() {
        std::error_code failed;
        for (int attempt = 0; attempt < 100; ++attempt) {
            fs::remove_all(path_, failed);
            if (!failed) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    // Paths are UTF-8 text here, as in the server.
    std::string path() const { return PathText::toUtf8(path_); }

    void createFile(const std::string& relativePath, const std::string& content) {
        fs::path filePath = path_ / PathText::toPath(relativePath);
        fs::create_directories(filePath.parent_path());
        std::ofstream out(filePath);
        out << content;
    }

private:
    fs::path path_;
};

} // namespace mtype::lsp::test
