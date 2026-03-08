#include "app/MailUtilities.h"
static bool rootIsset = false;
int homedisplay() {
    clearConsole();
    int x;

    std::cout
        << Color::brightGreen
        << "=======================================\n"
        << " ECHO MAIL PROGRAM | TELEGRAM: ECHOVSL \n"
        << "=======================================\n"
        << "[1]" << " EMAIL EXTRACTOR\n"
        << "[2]" << " EMAIL SORTER\n"
        << "[3]" << " EMAIL SENDER\n"
        << "[4]" << " SMTP TESTER\n"
        << "[0]" << " EXIT\n"
        << "CHOOSE PROGRAM: " << Color::reset;
    std::cin >> x;

    if (std::cin.fail()) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        clearConsole();
        std::cout << Color::brightRed << "[ERR] INVALID INPUT, ENTER NUMBERS ONLY\n" << Color::reset;
        delay(2);
        clearConsole();
        return homedisplay();
    }

    if (x < 0 || x > 4) {
        clearConsole();
        std::cout << Color::brightRed << "[ERR] INVALID CHOICE, PLEASE CHOOSE BETWEEN THE OPTIONS\n" << Color::reset;
        delay(2);
        clearConsole();
        return homedisplay();
    }
    return x;
}


void dummyheader() {
    clearConsole();
    std::cout
        << Color::brightGreen
        << "=======================================================\n"
        << " ECHOMAIL SET PROJECT DIRECTORY | TELEGRAM: ECHOVSL \n"
        << "=======================================================\n";
}
void programheader(std::string header) {
    clearConsole();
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

bool getRootReady() {
    std::string root;
    int x;

    dummyheader();
    std::cout
        << "[1]" << " DESKTOP\n"
        << "[2]" << " DOCUMENTS\n"
        << "[3]" << " DOWNLOADS\n"
        << "[0]" << " EXIT\n"
        << "CHOOSE ROOT DIRECTORY: " << Color::reset;
    std::cin >> x;

    if (x == 0) {
        clearConsole();
        std::cout << Color::brightGreen << "CLOSING APPLICATION, SEE YOU SOON...!\n" << Color::reset;
        delay(2);
        clearConsole();
        return false;
    }

    projectDirectory dir;

    auto getProjectName = [&](const std::string& rootName) -> bool {
        dummyheader();
        std::cout
            << "ROOT DIRECTORY SET: " << rootName << "\n"
            << "CREATE OR SET PROJECT NAME: ";
        std::cin >> dir.directory;

        if (dir.directory.empty() || hasSpecialChar(dir.directory)) {
            clearConsole();
            std::cout << Color::brightRed
                << "[ERR] PROJECT NAME CANNOT BE EMPTY OR CONTAIN SPECIAL CHARACTERS\n"
                << Color::reset;
            delay(2);
            return getRootReady();
        }

        dir.root = rootName;

        if (ProjectDirectoryIsReady(dir)) {
            std::cout << Color::brightGreen << "[INF] PROJECT DIRECTORY IS READY!\n" << Color::reset;
            delay(1);
            clearConsole();
            rootIsset = true;
            return true;
        }

        std::cout << Color::brightRed << "[ERR] FAILED TO SET PROJECT DIRECTORY\n" << Color::reset;
        delay(2);
        return false;
        };

    switch (x) {
    case 1:
        return getProjectName("Desktop");

    case 2:
        return getProjectName("Documents");

    case 3:
        return getProjectName("Downloads");

    default:
        std::cout << Color::brightRed << "[ERR] INVALID OPTION. PLEASE TRY AGAIN.\n" << Color::reset;
        delay(2);
        return getRootReady();
    }
}
int main() {
    if (!rootIsset) {
        if (!getRootReady()) {
            return 0;
        }
    }

    while (true) {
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

        case 2:
            programheader("SORTER");
            sorter()
                ? std::cout << Color::brightGreen << "[INF] EMAIL SORTER COMPLETED SUCCESSFULLY.\n" << Color::reset
                : std::cout << Color::brightRed << "[ERR] EMAIL SORTER FAILED.\n" << Color::reset;
            break;

        case 3:
            programheader("EMAIL SENDER");
            int i;
            std::cout
                << Color::brightGreen
                << "[1] MICROSOFT OFFICE 365\n"
                << "[2] STANDARD EMAIL\n"
                << "CHOOSE PROGRAM TYPE: "
                << Color::reset;
            std::cin >> i;
            if (i == 2) {
                clearConsole();
                std::cout
                    << Color::brightGreen
                    << "[1] CONSTANT\n"
                    << "[2] VARIABLE\n"
                    << "CHOOSE PROGRAM TYPE: "
                    << Color::reset;
                std::cin >> i;

                if (i == 1) {
                    sender("CONSTANT")
                        ? std::cout << Color::brightGreen << "[INF] EMAIL SENDER COMPLETED SUCCESSFULLY.\n" << Color::reset
                        : std::cout << Color::brightRed << "[ERR] EMAIL SENDER FAILED.\n" << Color::reset;
                }
            }
            break;

        case 4:
            programheader("SMTP TESTER");
            smtptester()
                ? std::cout << Color::brightGreen << "[INF] SMTP TESTER COMPLETED SUCCESSFULLY.\n" << Color::reset
                : std::cout << Color::brightRed << "[ERR] SMTP TESTER FAILED.\n" << Color::reset;
            break;

        default:
            std::cout << Color::brightRed << "[ERR] INVALID CHOICE, PLEASE TRY AGAIN\n" << Color::reset;
            delay(1);
            continue; // Skip the "return home?" prompt on invalid input
        }

        char ch;
        std::cout << "\n[INF] DO YOU WANT TO RETURN HOME? (Y/N): ";
        std::cin >> ch;
        if (ch != 'y' && ch != 'Y') {
            clearConsole();
            std::cout << Color::brightGreen << "CLOSING APPLICATION, SEE YOU SOON...!\n" << Color::reset;
            delay(2);
            clearConsole();
            return 0;
        }
    }
}