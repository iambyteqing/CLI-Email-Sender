#include "app/MailUtilities.h"
static bool rootIsset = false;

int homedisplay() {
    clearConsole(false);
    int x;
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║   ECHO MAIL  |  TELEGRAM: ECHOVSL     ║\n"
        << "  ╚═══════════════════════════════════════╝\n\n"
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║  [1]  EMAIL EXTRACTOR                 ║\n"
        << "  ║  [2]  EMAIL SORTER                    ║\n"
        << "  ║  [3]  EMAIL SENDER                    ║\n"
        << "  ║  [4]  SMTP TESTER                     ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [0]  EXIT                            ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  CHOOSE PROGRAM: ";
    std::cin >> x;

    if (std::cin.fail()) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        clearConsole(false);
        std::cout << Color::brightRed << "[ERR] INVALID INPUT, ENTER NUMBERS ONLY\n";
        delay(2);
        return homedisplay();
    }

    if (x < 0 || x > 4) {
        clearConsole(false);
        std::cout << Color::brightRed << "[ERR] INVALID CHOICE, PLEASE CHOOSE BETWEEN THE OPTIONS\n";
        delay(2);
        return homedisplay();
    }
    return x;
}

void dummyheader() {
    clearConsole(false);
    std::cout
        << Color::brightCyan
        << "═══════════════════════════════════════════════════════\n"
        << " ECHOMAIL SET PROJECT DIRECTORY | TELEGRAM: ECHOVSL \n"
        << "═══════════════════════════════════════════════════════\n";
}

void programheader(const std::string& header) {
    clearConsole(false);
    std::string title = header == "SORTER" ? "ECHO MAIL SORTER" : "ECHO " + header;
    const std::string contact = " | TELEGRAM: ECHOVSL";
    const std::string content = "  " + title + contact;
    const size_t      boxwidth = 43;
    std::string       line = content;
    if (line.size() < boxwidth - 2)
        line += std::string(boxwidth - 2 - line.size(), ' ');

    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║" << line << "\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        ;
}
bool getRootReady() {
    int x;
    clearConsole(false);
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║         SELECT ROOT DIRECTORY         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [1]  DESKTOP                         ║\n"
        << "  ║  [2]  DOCUMENTS                       ║\n"
        << "  ║  [3]  DOWNLOADS                       ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [0]  EXIT                            ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  CHOOSE ROOT DIRECTORY: ";
    std::cin >> x;
    if (x == 0) {
        clearConsole(false);
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║            SEE YOU SOON...!           ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  ECHO MAIL | TELEGRAM: ECHOVSL        ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        clearConsole(true);
        return false;
    }

    projectDirectory dir;

    auto getProjectName = [&](const std::string& rootName) -> bool {
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║         SET PROJECT DIRECTORY         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  ROOT : " << rootName << "\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  CREATE OR SET PROJECT NAME: ";
        std::cin >> dir.directory;

        if (dir.directory.empty() || hasSpecialChar(dir.directory)) {
            clearConsole(false);
            std::cout
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║         ✘ INVALID PROJECT NAME        ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  NAME CANNOT BE EMPTY OR CONTAIN      ║\n"
                << "  ║  SPECIAL CHARACTERS                   ║\n"
                << "  ╚═══════════════════════════════════════╝\n";
            delay(2);
            return getRootReady();
        }

        dir.root = rootName;

        if (ProjectDirectoryIsReady(dir)) {
            std::cout
                << Color::brightCyan
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║      ✔  PROJECT DIRECTORY READY       ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  ROOT DIRECTORY: " << rootName << "   \n"
                << "  ║  PROJECT FOLDER: " << dir.directory << "\n"
                << "  ╚═══════════════════════════════════════╝\n\n";
            std::cout << Color::brightCyan << "PRESS ENTER TO CONTINUE..." << Color::reset;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cin.get();
            clearConsole(false);
            rootIsset = true;
            return true;
        }

        clearConsole(false);
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  FAILED TO SET DIRECTORY       ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        return false;
        };

    switch (x) {
    case 1: return getProjectName("Desktop");
    case 2: return getProjectName("Documents");
    case 3: return getProjectName("Downloads");
    default:
        std::cout << Color::brightRed << "[ERR] INVALID OPTION. PLEASE TRY AGAIN.\n";
        delay(2);
        return getRootReady();
    }
}

void handleSender() {
    int i;
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║           SELECT SENDER TYPE          ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [1]  MICROSOFT OFFICE 365            ║\n"
        << "  ║  [2]  STANDARD EMAIL                  ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [0]  BACK                            ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  CHOOSE SENDER TYPE: ";
    std::cin >> i;

    if (std::cin.fail() || i < 0 || i > 2) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  INVALID CHOICE                ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  PLEASE TRY AGAIN, OPTIONS [1, 2]     ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        clearConsole(false);
        return handleSender();
    }

    if (i == 0) return;

    if (i == 1) {
        clearConsole(false);
        std::cout
            << Color::brightYellow
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ⚡ COMING SOON                    ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  MICROSOFT OFFICE 365 INTEGRATION     ║\n"
            << "  ║  IS CURRENTLY UNDER DEVELOPMENT       ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        return;
    }

    if (i == 2) {
        int j;
        clearConsole(false);
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      CHOOSE STANDARD MAILER TYPE      ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  [1]  CONSTANT                        ║\n"
            << "  ║  [2]  VARIABLE                        ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  [0]  BACK                            ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  CHOOSE SEND TYPE: " << Color::reset;
        std::cin >> j;

        if (std::cin.fail() || j < 0 || j > 2) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║      ✘  INVALID CHOICE                ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  PLEASE TRY AGAIN, OPTIONS [1, 2]     ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
            delay(2);
            clearConsole(false);
            return handleSender();
        }

        if (j == 0) return;

        if (j == 1) {
            if (sender("CONSTANT")) {
                std::cout
                    << Color::brightCyan
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║    CONSTANT OUTBOUND SESSION CLOSED   ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✔  SUCCESSFUL               ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            else {
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║    CONSTANT OUTBOUND SESSION CLOSED   ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✘  FAILED                   ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
        }

        if (j == 2) {
            clearConsole(false);
            char c;
            std::cout
                << Color::brightCyan
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║          ⚠  VARIABLE NOTICE           ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  FLAG {user_email} MUST BE PRESENT    ║\n"
                << "  ║  IN YOUR LETTER OR PROGRAM WILL FAIL  ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << "\n"
                << "  DO YOU WANT TO CONTINUE? (Y/N): " << Color::reset;
            std::cin >> c;
            if (c == 'y' || c == 'Y') {
                if (sender("VARIABLE")) {
                    std::cout
                        << Color::brightCyan
                        << "  ╔═══════════════════════════════════════╗\n"
                        << "  ║    VARIABLE OUTBOUND SESSION CLOSED   ║\n"
                        << "  ╠═══════════════════════════════════════╣\n"
                        << "  ║  STATUS : ✔  SUCCESSFUL               ║\n"
                        << "  ╚═══════════════════════════════════════╝\n"
                        << Color::reset;
                }
                else {
                    std::cout
                        << Color::brightRed
                        << "  ╔═══════════════════════════════════════╗\n"
                        << "  ║    VARIABLE OUTBOUND SESSION CLOSED   ║\n"
                        << "  ╠═══════════════════════════════════════╣\n"
                        << "  ║  STATUS : ✘  FAILED                   ║\n"
                        << "  ╚═══════════════════════════════════════╝\n"
                        << Color::reset;
                }
            }
        }
    }
}

int main() {
    if (!rootIsset) {
        if (!getRootReady()) return 0;
    }

    while (true) {
        const int choice = homedisplay();

        switch (choice) {
        case 0:
            clearConsole(false);
            std::cout
                << Color::brightCyan
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║            SEE YOU SOON...!           ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  ECHO MAIL | TELEGRAM: ECHOVSL        ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
            delay(2);
            clearConsole(true);
            return 0;

        case 1:
            programheader("EMAIL EXTRACTOR");
            clearConsole(false);
            if (extractor()) {
                std::cout
                    << Color::brightCyan
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         EXTRACTION COMPLETE           ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✔  SUCCESSFUL               ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            else {
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         EXTRACTION COMPLETE           ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✘  FAILED                   ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            break;

        case 2:
            programheader("SORTER");
            clearConsole(false);
            if (sorter()) {
                std::cout
                    << Color::brightCyan
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         LEAD SORTER COMPLETE          ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✔  SUCCESSFUL               ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            else {
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         LEAD SORTER COMPLETE          ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✘  FAILED                   ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            break;

        case 3:
            programheader("EMAIL SENDER");
            handleSender();
            break;

        case 4:
            programheader("SMTP TESTER");
            clearConsole(false);
            if (smtptester()) {
                std::cout
                    << Color::brightCyan
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         SMTP TESTER COMPLETE          ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✔  SUCCESSFUL               ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            else {
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         SMTP TESTER COMPLETE          ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  STATUS : ✘  FAILED                   ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
            }
            break;

        default:
            std::cout
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║      ✘  INVALID CHOICE                ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  PLEASE TRY AGAIN, OPTIONS            ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
            delay(1);
            continue;
        }

        char ch;
        std::cout << Color::brightCyan << "\n[OPT] DO YOU WANT TO RETURN HOME? (Y/N): ";
        std::cin >> ch;
        if (ch != 'y' && ch != 'Y') {
            clearConsole(false);
            std::cout
                << Color::brightCyan
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║            SEE YOU SOON...!           ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  ECHO MAIL | TELEGRAM: ECHOVSL        ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
            delay(2);
            clearConsole(true);
            return 0;
        }
    }
}