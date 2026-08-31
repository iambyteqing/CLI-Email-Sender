#ifndef GENERAL_FUNCS
#define GENERAL_FUNCS
#include "consoleColorsNFormat.h"
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <thread>
#include <regex>   
#include <vector> 
#include <chrono>
#include <type_traits>

namespace fs = std::filesystem;

inline std::string parent;
struct projectDirectory {
    std::string root, directory;
};

inline bool ProjectDirectoryIsReady(const projectDirectory& pd) {
    const char* env = std::getenv("HOME");
#ifdef _WIN32
    if (!env) env = std::getenv("USERPROFILE");
#endif
    if (!env) {
        std::cerr << "PROGRAM FAILED TO PREPARE PROJECT DIRECTORY, PLEASE RESTART PROGRAM AND TRY AGAIN.\n";
        return false;
    }
    fs::path dir = fs::path(env) / pd.root / pd.directory;
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) {
        std::cerr << "PROGRAM FAILED TO PREPARE PROJECT DIRECTORY, PLEASE RESTART PROGRAM AND TRY AGAIN.\n";
        std::cerr << "ERROR: " << ec.message() << "\n";
        return false;
    }
    parent = dir.string();
    return true;
}

inline bool makedirectory(const fs::path& dirpath, const std::string& directory) {
    fs::path dir = fs::path(dirpath) / directory;
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) {
        // std::cerr << "FAILED TO CREATE DIRECTORY: " << directory << "\n";
        std::cerr << "ERROR: " << ec.message() << "\n";
        return false;
    }
    return true;
}

inline bool makeprogramfiles(const fs::path& filepath, const std::vector<std::string>& files) {
    for (const auto& f : files) {
        fs::path path = fs::path(filepath) / f;
        std::ofstream create(path, std::ios::app);
        if (!create) return false;
    }
    return true;
}

inline bool isFileEmpty(const fs::path& file) {
    std::error_code ec;
    if (!fs::exists(file, ec) || !fs::is_regular_file(file, ec))
        return true;
    auto size = fs::file_size(file, ec);
    return ec || size == 0;
}

inline bool DetectedFile(const fs::path& path) {
    for (const auto& entry : fs::directory_iterator(path)) {
        if (entry.is_regular_file()) {
            return true;
        }
    }
    return false;
}

inline void listFolderFiles(const fs::path& path) {

    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║         DIRECTORY CONTENTS            ║\n"
        << "  ╚═══════════════════════════════════════╝\n\n";

    int count = 0;
    for (const auto& entry : fs::directory_iterator(path)) {
        ++count;
        std::cout << "  [ " << std::left << count << " ] " << entry.path().filename().string() << "\n";
    }

}

inline bool hasSpecialChar(const std::string& input) {
    std::regex pattern("[^a-zA-Z0-9]");
    return std::regex_search(input, pattern);
}

inline void clearConsole() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
    printf("\033[H");  // move cursor to top left after clear
#endif
}

inline void delay(int seconds) {
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
}

template <typename Container>
inline bool fillContainer(Container& c, const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;
    std::string value;
    while (std::getline(file, value)) {
        if (value.empty()) continue;
        if constexpr (requires { c.push_back(value); }) {
            c.push_back(value);
        }
        else {
            c.insert(value);
        }
    }
    return true;
}

template <typename Container>
inline bool fillContainerForMedia(Container& c, const std::filesystem::path& path) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  DIRECTORY ERROR               ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  CHECK PERMISSIONS AND TRY AGAIN      ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(1);
        clearConsole();
        return false;
    }


    int count = 0;
    for (const auto& entry : fs::directory_iterator(path)) {
        c.push_back(entry.path());
    }
    return true;

}



template <typename Container>
inline void extractContainer(Container& c, const std::filesystem::path& path) {
    std::ofstream file(path);
    for (const auto& f : c) {
        file << f << "\n";
    }
}

inline bool isHTML(const fs::path& filepath) {
    std::ifstream file(filepath);
    if (!file) return false;

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    return content.find("<!DOCTYPE html>") != std::string::npos ||
        content.find("<html") != std::string::npos ||
        content.find("<body") != std::string::npos ||
        content.find("<div") != std::string::npos ||
        content.find("<p>") != std::string::npos;
}
#endif