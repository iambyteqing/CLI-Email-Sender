#ifndef GLOBAL_ERROR_CONSOLE_H
#define GLOBAL_ERROR_CONSOLE_H
#include "colors.h" 
#include <iostream>

inline void ConsoleError(const size_t code) {
    switch (code) {
    case 220:
        std::cerr << Color::brightRed << "[ERR] PROGRAM FAILED TO CREATE ROOT DIRECTORY.\n" << Color::reset;
        break;
    case 221:
        std::cerr << Color::brightRed << "[ERR] PROGRAM FAILED TO CREATE PROJECT DIRECTORY\n" << Color::reset;
        break;
    case 222:
        std::cerr << Color::brightRed << "[ERR] PROGRAM FAILED TO CREATE PROJECT FILES\n" << Color::reset;
        break;
    case 223:
        std::cerr << Color::brightRed << "[ERR] PROGRAM FAILED TO READ DATA FROM FILE\n" << Color::reset;
        break;
    case 224:
        std::cerr << Color::brightRed << "[ERR] PROGRAM FAILED TO WRITE DATA TO FILE\n" << Color::reset;
        break;
    default:
        std::cerr << Color::brightRed << "[ERR] UNKNWON ERROR CODE...\n" << Color::reset;
        break;
    }
}

#endif