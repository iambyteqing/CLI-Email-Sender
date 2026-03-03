#include "app/mail.h"
int main();

int homedisplay() {
    clearConsole();
    int x;
    std::cout
        << Color::brightGreen
        << "=======================================\n"
        << " ECHO MAIL PROGRAM | TELEGRAM: ECHOVSL \n"
        << "=======================================\n"
        << "[1]" << " EMAIL EXTRACTOR\n"
        << "[2]" << " EMAIL SENDER\n"
        << "[3]" << " SMTP TESTER\n"
        << "[4]" << " SORTER\n"
        << "[0]" << " EXIT\n"
        << "CHOOSE PROGRAM: " << Color::reset;
    std::cin >> x;
    return x;
}

void programheader(std::string header) {
    header = header == "SORTER" ? "ECHO MAIL SORTER" : "ECHO " + header;
    const std::string divider = "====================================";
    const size_t width = divider.size();
    const std::string contact = " | TELEGRAM: ECHOVSL";
    std::string line = header + contact;
    if (line.size() < width) line += std::string(width - line.size(), ' ');
    std::cout
        << Color::brightGreen
        << divider << "\n"
        << line << "\n"
        << divider << "\n"
        << Color::reset;
}

int main() {
    const int choice = homedisplay();
    switch (choice) {
    case 0:
        clearConsole();
        std::cout << Color::brightGreen << "CLOSING APPLICATION, SEE YOU SOON...!\n" << Color::reset;
        delay(2);
        clearConsole();
        return 0;

    case 1:
        programheader("EMAIL EXTRACTOR");
        extractor()
            ? std::cout << Color::brightGreen << "[INF] EXTRACTION COMPLETED SUCCESSFULLY.\n" << Color::reset
            : std::cout << Color::brightRed << "[ERR] EXTRACTION FAILED.\n" << Color::reset;
        break;

        // case 2:
        //     programheader("EMAIL SENDER");
        //     extractor()
        //         ? std::cout << Color::brightGreen << "[INF] EMAIL SENDER COMPLETED SUCCESSFULLY.\n" << Color::reset
        //         : std::cout << Color::brightRed << "[ERR] EMAIL SENDER FAILED.\n" << Color::reset;
        //     break;
    case 3:
        programheader("SMTP TESTER");
        smtptester()
            ? std::cout << Color::brightGreen << "[INF] SMTP TESTER COMPLETED SUCCESSFULLY.\n" << Color::reset
            : std::cout << Color::brightRed << "[ERR] SMTP TESTER FAILED.\n" << Color::reset;
        break;
    case 4:
        programheader("SORTER");
        sorter()
            ? std::cout << Color::brightGreen << "[INF] EMAIL SORTER COMPLETED SUCCESSFULLY.\n" << Color::reset
            : std::cout << Color::brightRed << "[ERR] EMAIL FAILED.\n" << Color::reset;
        break;
    default:
        std::cout << Color::brightRed << "[ERR] INVALID CHOICE, PLEASE TRY AGAIN\n" << Color::reset;
    }
    char ch;
    std::cout << "\n[INF] DO YOU WANT TO RETURN HOME? (Y/N): ";
    std::cin >> ch;
    if (ch == 'y' || ch == 'Y') {
        main();
    }
    clearConsole();
    std::cout << Color::brightGreen << "CLOSING APPLICATION, SEE YOU SOON...!\n" << Color::reset;
    delay(2);
    clearConsole();
    return 0;

}