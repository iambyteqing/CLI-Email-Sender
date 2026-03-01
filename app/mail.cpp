#include "mail.h"

bool sorter() {
    if (preparesorterfiles()) return false;

    fs::path raw = fs::path(parent) / "SORTER" / "raw.txt";
    fs::path sort = fs::path(parent) / "SORTER" / "sorted.txt";
    int x;
    std::cout << Color::brightGreen << "1 REMOVE DUPLICATES ONLY \n2 SORT BY DOMAIN \nCHOOSE OPERATION [0 TO EXIT]: ";
    std::cin >> x;
    if (x == 0) return true;

    if (x == 1) {
        char c;
        std::variant<std::set<std::string>, std::unordered_set<std::string>> container;
        std::cout << Color::brightGreen << "[INF] DO YOU WANT DATA SORTED ALPABETICAL ORDER? (Y/N)\n ";
        std::cin >> c;
        if (c == 'y' || c == 'Y') {
            container = std::set<std::string>{};
        }
        else {
            container = std::unordered_set<std::string>{};
        }
        if (!fillContainer(container, raw)) {
            return false;
        }
        extractContainer(container, sort);
        return true;
    }
}
