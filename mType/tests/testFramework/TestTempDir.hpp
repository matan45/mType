#pragma once
#include <filesystem>
#include <random>
#include <string>
#include <system_error>

namespace tests::testFramework
{
    /**
     * The folder this test process keeps its temporary files in, removed when
     * the process ends. Two suites may run at once on one machine: with fixed
     * names directly in the system's folder each deleted the other's files.
     */
    class TestTempDir
    {
    public:
        static const std::filesystem::path& path()
        {
            static const TestTempDir instance;
            return instance.folder;
        }

        TestTempDir(const TestTempDir&) = delete;
        TestTempDir& operator=(const TestTempDir&) = delete;

    private:
        TestTempDir()
            : folder(std::filesystem::temp_directory_path() /
                     ("mtype_tests_" + std::to_string(std::random_device{}())))
        {
            std::filesystem::create_directories(folder);
        }

        ~TestTempDir()
        {
            std::error_code ignored;
            std::filesystem::remove_all(folder, ignored);
        }

        std::filesystem::path folder;
    };
}
