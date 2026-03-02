#ifndef GENERAL_FUNCS
#define GENERAL_FUNCS
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <thread>
#include <chrono>
#include <type_traits>

namespace fs = std::filesystem;

static std::string parent;
struct projectDirectory {
    static std::string root, directory;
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

inline bool makedirectory(const std::string& dirpath, const std::string& directory) {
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

bool makeprogramfiles(const fs::path& filepath, const std::vector<std::string>& files) {
    for (const auto& f : files) {
        fs::path path = fs::path(filepath) / f;
        std::ofstream create(path, std::ios::app);
        if (!create) return false;
    }
    return true;
}

inline void clearConsole() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

inline void delay(int seconds) {
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
}


template <typename fillContainer>
inline bool fillContainer(fillContainer& c, const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;
    std::string value;
    while (std::getline(file, value)) {
        if constexpr (requires { c.push_back(value); }) {
            c.push_back(value);
        }
        else {
            c.insert(value);
        }
    }
    file.close();
    return true;
}

template <typename pullContainer>
inline bool extractContainer(pullContainer& c, const std::filesystem::path& path) {
    int count = 0;
    std::fstream file(path, std::ios::app);
    if (!file.is_open()) return false;
    for (const auto& f : c) {
        file << f << "\n";
        count++;
    }
    file.close();
    count < 2 ?
        std::cout << Color::brightGreen << "[INF] TOTAL EMAILS SORTED IS " << count << " EMAIL\n" << Color::reset :
        std::cout << Color::brightGreen << "[INF] TOTAL EMAILS SORTED ARE " << count << " EMAILS\n" << Color::reset;
    return true;
}

#endif