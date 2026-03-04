#include "mail.h"
void extract(const std::string& text, std::unordered_set<std::string>& results, std::mutex& resultsMutex) {
    static const std::regex emailPattern(R"(([\w\.-]+)@([\w\.-]+)\.([a-zA-Z]{2,}))");
    std::unordered_set<std::string> localset;
    auto start = text.cbegin();
    std::smatch match;
    while (std::regex_search(start, text.cend(), match, emailPattern)) {
        localset.insert(match[0]);
        start = match.suffix().first;
    }
    std::lock_guard<std::mutex> lock(resultsMutex);
    results.insert(localset.begin(), localset.end());
}
bool sorter() {
    if (!preparesorterfiles()) return false;
    fs::path raw = fs::path(parent) / "SORTER" / "raw.txt";
    fs::path sort = fs::path(parent) / "SORTER" / "sorted.txt";
    clearConsole();
    char ch;
    std::cout << Color::brightGreen
        << "[INF] EMAIL SORTER INITIALIZED, CONFIRM THAT RAW.TXT FILE IS NOT EMPTY.\n"
        << "DO YOU WANT TO PROCEED? (Y/N): " << Color::reset;
    std::cin >> ch;
    if (ch != 'y' || ch != 'y') {
        return false;
    }
    if (isFileEmpty(raw)) {
        clearConsole();
        std::cerr << Color::brightRed << "[ERR] RAW.TXT FILE IS EMPTY, UPLOAD DATA AND TRY AGAIN.\n" << Color::reset;
        return false;
    }
    int x;
    clearConsole();
    std::cout << Color::brightGreen << "1 REMOVE DUPLICATES ONLY \n2 SORT BY DOMAIN \nCHOOSE OPERATION [0 TO EXIT]: ";
    std::cin >> x;
    if (x == 0) return true;

    if (x == 1) {
        char c;
        std::variant<std::set<std::string>, std::unordered_set<std::string>> container;
        std::cout << Color::brightGreen << "[INF] DO YOU WANT DATA SORTED ALPHABETICAL ORDER? (Y/N)\n ";
        std::cin >> c;
        if (c == 'y' || c == 'Y') {
            container = std::set<std::string>{};
        }
        else {
            container = std::unordered_set<std::string>{};
        }
        if (!std::visit([&](auto& col) { return fillContainer(col, raw); }, container)) {
            return false;
        }
        std::visit([&](auto& col) { extractContainer(col, sort); }, container);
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
            for (const auto& entry : entries) {
                outFile << entry << "\n";
            }
            domainCount++;
            totalLines += entries.size();
            std::cout
                << Color::brightGreen
                << "[INF] [" << domainCount << "] TOTAL NUMBER OF EMAILS FROM " << domainUpper << " IS " << entries.size()
                << Color::reset << std::endl;
        }
        std::cout << Color::brightGreen << "[INF] SORTED TOTAL OF " << totalLines << " EMAILS FROM " << domainCount << " DOMAINS\n" << Color::reset;
        return true;
    }

    std::cerr << Color::brightRed << "[ERR] INCORRECT ENTRY, PLEASE TRY AGAIN\n" << Color::reset;
    return false;
}
bool extractor() {

    if (!prepareExtractorFiles()) return false;
    fs::path raw = fs::path(parent) / "EXTRACTOR" / "raw.txt";
    fs::path out = fs::path(parent) / "EXTRACTOR" / "extracted.txt";
    clearConsole();
    char ch;
    std::cout << Color::brightGreen
        << "[INF] EMAIL EXTRACTOR INITIALIZED, CONFIRM THAT RAW.TXT FILE IS NOT EMPTY. \n"
        << "DO YOU WANT TO PROCEED? (Y/N): " << Color::reset;
    std::cin >> ch;
    if (ch != 'y' && ch != 'y') {
        return false;
    }
    if (isFileEmpty(raw)) {
        clearConsole();
        std::cerr << Color::brightRed << "[ERR] RAW.TXT FILE IS EMPTY, UPLOAD DATA AND TRY AGAIN\n" << Color::reset;
        return false;
    }
    std::ifstream inputfile(raw, std::ios::binary);
    if (!inputfile) return false;

    inputfile.seekg(0, std::ios::end);
    size_t fileSize = static_cast<size_t>(inputfile.tellg());
    inputfile.seekg(0, std::ios::beg);
    std::string data(fileSize, '\0');
    inputfile.read(&data[0], fileSize);
    inputfile.close();

    size_t numThreads = 2;

    if (fileSize > 2 * 1024 * 1024) {
        size_t maxThreads = std::thread::hardware_concurrency();
        if (maxThreads <= 2) maxThreads = 4;

        do {
            std::cout << Color::brightGreen
                << "[INF] DATA SIZE FOUND IS ABOVE 2MB.\n"
                << "[INF] MULTITHREADING IS RECOMMENDED.\n"
                << "[INF] YOUR CPU SUPPORTS UP TO " << maxThreads << " THREADS.\n"
                << "SPECIFY NUMBER OF THREADS (MIN 2, MAX " << maxThreads - 2 << "): " << Color::reset;
            std::cin >> numThreads;
            if (std::cin.fail() || numThreads < 2 || numThreads > maxThreads - 2) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                clearConsole();
                std::cout << Color::brightRed << "[ERR] INVALID INPUT. USE BETWEEN 2 AND " << maxThreads - 2 << " THREADS.\n" << Color::reset;
                delay(2);
                clearConsole();
                numThreads = 0;
            }
        } while (numThreads < 2 || numThreads > maxThreads - 2);
    }

    clearConsole();
    std::cout << Color::brightGreen << "[INF] EMAIL EXTRACTOR RUNNING, USING " << numThreads << " THREADS...\n" << Color::reset;

    size_t chunkSize = fileSize / numThreads;
    std::vector<std::thread> threads;
    std::unordered_set<std::string> results;
    std::mutex resultsMutex;

    for (size_t i = 0; i < numThreads; ++i) {
        size_t start = i * chunkSize;
        size_t end = (i == numThreads - 1) ? fileSize : (i + 1) * chunkSize;

        while (end < fileSize && data[end] != '\n') ++end;
        if (end < fileSize) ++end;

        std::string chunk = data.substr(start, end - start);
        threads.emplace_back(extract, chunk, std::ref(results), std::ref(resultsMutex));
    }

    for (auto& t : threads) t.join();

    std::ofstream outputfile(out);
    if (!outputfile) {
        std::cout << Color::brightRed << "[ERR] FAILED TO WRITE EXTRACTED RESULTS TO FILE.\n" << Color::reset;
        delay(1);
        return false;
    }

    for (const auto& email : results) {
        outputfile << email << "\n";
    }
    outputfile.close();

    std::cout << Color::brightGreen << "[INF] " << results.size() << " TOTAL EMAILS EXTRACTED SUCCESSFULLY.\n" << Color::reset;
    return true;
}
bool smtptester() {
    if (!prepareSmtpTexterFiles()) return false;
    fs::path raw = fs::path(parent) / "SMTP TESTER" / "raw.txt";
    fs::path live = fs::path(parent) / "SMTP TESTER" / "live";
    fs::path fail = fs::path(parent) / "SMTP TESTER" / "failed.txt";
    return false;
}
