#include "modules/service/filesys.h" // Included for managing file system operations related to email functionalities
#include "modules/utility/utils.h" // Included for general utility functions
#include "modules/mail/mail.h" // Included for mail-related functionalities
#include "modules/includes/colors.h" // Included for colorful console output

GeneralUtility utility; // Instance of GeneralUtility class to access utility functions
mailsystem app; // Instance of mailsystem class to access mail-related functionalities
int main();

int homedisplay() {
    utility.clearConsole();
    int x;
    std::cout
        << Color::brightGreen << "====================================\n"
        << Color::brightRed << "ECHOMAIL V2 HOME\n"
        << Color::brightGreen << "====================================\n"
        << Color::reset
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

    switch (homedisplay()) {
    case 0:
        utility.clearConsole();
        std::cout
            << Color::brightYellow
            << "[INF] TERMINATING PROGRAM... GOODBYE!"
            << Color::reset << std::endl;
        utility.delay(3);
        utility.clearConsole();
        exit(0);
        break;
    case 1:

        std::cout
            << Color::brightGreen
            << "[INF] EMAIL SENDER FILES PREPARED SUCCESSFULLY."
            << Color::reset << std::endl;

        break;
    case 2:

        std::cout
            << Color::brightGreen
            << "[INF] SMTP TESTER FILES PREPARED SUCCESSFULLY."
            << Color::reset << std::endl;

        break;
    case 3:
        (app.extractor()) ?
            std::cout << Color::brightGreen << "[INF] EMAIL EXTRACTOR FILES PREPARED SUCCESSFULLY." << Color::reset << std::endl :
            std::cout << Color::brightRed << "[ERR] FAILED TO PREPARE EMAIL EXTRACTOR FILES. PLEASE TRY AGAIN." << Color::reset << std::endl;
        utility.delay(4);
        break;
    case 4:
        (app.sorter()) ?
            std::cout << Color::brightGreen << "PROGRAM ENDS GRACEFULLY.." << Color::reset << std::endl :
            std::cout << Color::brightRed << "PROGRAM FAILED TRY AGAIN..." << Color::reset << std::endl;
        break;
    default:
        std::cout << Color::brightRed << "[WAR] INVALID INPUT! PLEASE TRY AGAIN." << Color::reset << std::endl;
        utility.delay(2);
        utility.clearConsole();
        break;
    }
    main();

}