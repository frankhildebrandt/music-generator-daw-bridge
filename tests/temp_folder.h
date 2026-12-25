#pragma once

#include <filesystem>
#include <random>

/// An own folder that disappears with the test.
class TempFolder {
public:
    TempFolder() : path_(std::filesystem::temp_directory_path() / ("bridge-test-" + std::to_string(std::random_device{}()))) {
        std::filesystem::create_directories(path_);
    }
    ~TempFolder() { std::filesystem::remove_all(path_); }

    std::filesystem::path operator/(const char* name) const { return path_ / name; }

private:
    std::filesystem::path path_;
};
