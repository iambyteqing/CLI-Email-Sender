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
    if (x == 2) {
        std::ifstream inFile(raw);
        if (!inFile.is_open()) {
            std::cerr << Color::brightRed << "[ERR] SORTER FAILED TO ACCESS RAW DATA FILE\n" << Color::reset;
            return false;
        }
        std::unordered_map<std::string, std::vector<std::string>> domainMap;
        std::string line;
        while (std::getline(inFile, line)) {
            if (line.empty()) continue;
            std::string email = line;
            size_t colonPos = line.find(':');
            if (colonPos != std::string::npos) {
                email = line.substr(0, colonPos);
            }
            size_t atPos = email.find('@');
            if (atPos == std::string::npos) continue;
            std::string domain = email.substr(atPos + 1);
            std::transform(domain.begin(), domain.end(), domain.begin(), ::tolower);
            domainMap[domain].push_back(line);
        }
        inFile.close();
        fs::path sorterDir = fs::path(parent) / "SORTER" / "domains";
        fs::create_directories(sorterDir);
        size_t domainCount = 0;
        size_t totalLines = 0;

        for (const auto& [domain, entries] : domainMap) {
            fs::path domainFile = sorterDir / (domain + ".txt");
            std::ofstream outFile(domainFile, std::ios::app);
            std::string domainUpper = domain;
            std::transform(domainUpper.begin(), domainUpper.end(), domainUpper.begin(), ::toupper);
            if (!outFile.is_open()) {
                std::cerr << Color::brightRed << "[ERR] SORTER FAILED TO WRITE RESULTS OF " << domainUpper << " TO FILE\n" << Color::reset;
                continue;
            }
            size_t linecount = 0;
            for (const auto& entry : entries) {
                outFile << entry << "\n";
                linecount++;
            }
            domainCount++;
            totalLines += entries.size();
            std::cout
                << Color::brightGreen
                << "[INF] TOTAL NUMBER OF EMAILS FROM " << domainUpper << " IS " << linecount
                << Color::reset << std::endl;
        }
        std::cout << Color::brightGreen << "[INF] SORTED TOTAL OF " << totalLines << " EMAILS FROM " << domainCount << " DOMAINS" << Color::reset;
        return true;
    }
    else {
        std::cerr << Color::brightRed << "[ERR] INCORRECT ENTRY, PLEASE TRY AGAIN" << Color::reset << std::endl;
        return false;
    }
}
bool extractor() {
    if (!prepareExtractorFiles()) return false;
    fs::path raw = fs::path(parent) / "EXTRACTOR" / "raw.txt";
    fs::path sort = fs::path(parent) / "EXTRACTOR" / "extracted.txt";
}