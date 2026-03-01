#ifndef GENERAL_FUNCS
#define GENERAL_FUNCS
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <thread>
#include <chrono>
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

#endif