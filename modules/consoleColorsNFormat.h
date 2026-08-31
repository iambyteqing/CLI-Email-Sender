#ifndef GLOBAL_COLORS_H
#define GLOBAL_COLORS_H
#include <string_view>

struct Color {
    // Regular Colors
    static constexpr std::string_view reset = "\033[0m";
    static constexpr std::string_view black = "\033[30m";
    static constexpr std::string_view red = "\033[31m";
    static constexpr std::string_view green = "\033[32m";
    static constexpr std::string_view yellow = "\033[33m";
    static constexpr std::string_view blue = "\033[34m";
    static constexpr std::string_view magenta = "\033[35m";
    static constexpr std::string_view cyan = "\033[36m";
    static constexpr std::string_view white = "\033[37m";
 
    // Bright Colors
    static constexpr std::string_view brightBlack = "\033[90m";
    static constexpr std::string_view brightRed = "\033[91m";
    static constexpr std::string_view brightGreen = "\033[92m";
    static constexpr std::string_view brightYellow = "\033[93m";
    static constexpr std::string_view brightBlue = "\033[94m";
    static constexpr std::string_view brightMagenta = "\033[95m";
    static constexpr std::string_view brightCyan = "\033[96m";
    static constexpr std::string_view brightWhite = "\033[97m";

    // Styles
    static constexpr std::string_view bold = "\033[1m";
    static constexpr std::string_view underline = "\033[4m";
    static constexpr std::string_view reversed = "\033[7m";
};
#endif