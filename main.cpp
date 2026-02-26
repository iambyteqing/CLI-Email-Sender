#include <iostream>
#include "modules/consoleColorsNFormat.h"
#include "modules/utilities.h"
int main();

int homedisplay() {
    clearConsole();
    int x;
    std::cout
        << Color::brightGreen << "====================================\n"
        << Color::brightRed << "ECHOMAIL | TELEGRAM: ECHOVSL \n"
        << Color::brightGreen << "====================================\n"
        << Color::brightGreen << "[3]" << Color::brightRed << " EMAIL EXTRACTOR\n"
        << Color::brightGreen << "[1]" << Color::brightRed << " EMAIL SENDER\n"
        << Color::brightGreen << "[2]" << Color::brightRed << " SMTP TESTER\n"
        << Color::brightGreen << "[4]" << Color::brightRed << " SORTER\n"
        << Color::brightGreen << "[0]" << Color::brightRed << " EXIT\n"
        << Color::brightGreen << "CHOOSE PROGRAM: \033[0m";
    std::cin >> x;
    return x;
}


int main() {
    const int choice = homedisplay();

    switch (choice) {
    case 0:
        std::cout << Color::brightGreen << "CLOSING APPLICATION, SEE YOU SOON...!\n" << Color::reset;
        delay(2);
        clearConsole();
        return 0;
    }
}