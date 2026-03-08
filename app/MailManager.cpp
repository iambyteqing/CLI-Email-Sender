#include "MailUtilities.h"

std::mutex printMutex;
std::mutex liveMutex;
std::mutex failMutex;
std::atomic<int> successCount(0);
std::atomic<int> failCount(0);
std::atomic<int> totalTested(0);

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
    if (ch != 'y' && ch != 'y') {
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
    if (!prepareSmtpTesterFiles()) return false;
    fs::path raw = fs::path(parent) / "SMTP TESTER" / "raw.txt";
    fs::path live = fs::path(parent) / "SMTP TESTER" / "live.txt";
    fs::path fail = fs::path(parent) / "SMTP TESTER" / "failed.txt";
    clearConsole();
    char ch;
    std::cout << Color::brightGreen
        << "[INF] EMAIL EXTRACTOR INITIALIZED, CONFIRM THAT RAW.TXT FILE IS NOT EMPTY. \n"
        << "DO YOU WANT TO PROCEED? (Y/N): " << Color::reset;
    std::cin >> ch;
    if (ch != 'y' && ch != 'y') {
        return false;
    }
    successCount = 0;
    failCount = 0;
    totalTested = 0;
    std::ifstream inputFile(raw);
    if (!inputFile) {
        std::cout << Color::brightRed << "[ERR] FAILED TO OPEN RAW.TXT\n" << Color::reset;
        return false;
    }

    std::vector<SMTPCredential> smtps;
    std::string line;
    while (std::getline(inputFile, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        std::string host, portStr, user, pass;
        if (std::getline(ss, host, '|') &&
            std::getline(ss, portStr, '|') &&
            std::getline(ss, user, '|') &&
            std::getline(ss, pass)) {
            try {
                smtps.push_back({ host, user, pass, std::stoi(portStr) });
            }
            catch (...) {
                std::cout << Color::brightRed << "[ERR] SKIPPING INVALID LINE: " << line << "\n" << Color::reset;
            }
        }
    }
    inputFile.close();

    if (smtps.empty()) {
        std::cout << Color::brightRed << "[ERR] NO VALID SMTP ENTRIES FOUND IN RAW.TXT\n" << Color::reset;
        return false;
    }
    std::string recipient;
    std::cout << Color::brightGreen
        << "[INF] " << smtps.size() << " SMTP(S) LOADED.\n"
        << "ENTER TEST EMAIL ADDRESS: " << Color::reset;
    std::cin >> recipient;
    size_t numThreads = 1;
    if (smtps.size() >= 10) {
        size_t maxThreads = std::thread::hardware_concurrency();
        if (maxThreads <= 2) maxThreads = 4;

        do {
            std::cout << Color::brightGreen
                << "[INF] MULTITHREADING IS RECOMMENDED.\n"
                << "[INF] YOUR CPU SUPPORTS UP TO " << maxThreads << " THREADS.\n"
                << "SPECIFY NUMBER OF THREADS (MIN 2, MAX " << maxThreads - 2 << "): " << Color::reset;
            std::cin >> numThreads;
            if (std::cin.fail() || numThreads < 2 || numThreads > maxThreads - 2) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << Color::brightRed
                    << "[ERR] INVALID INPUT. USE BETWEEN 2 AND " << maxThreads - 2 << " THREADS.\n"
                    << Color::reset;
                delay(2);
                numThreads = 0;
            }
        } while (numThreads < 2 || numThreads > maxThreads - 2);
    }

    std::ofstream liveFile(live, std::ios::app);
    std::ofstream failFile(fail, std::ios::app);
    if (!liveFile || !failFile) {
        std::cout << Color::brightRed << "[ERR] FAILED TO OPEN OUTPUT FILES\n" << Color::reset;
        return false;
    }

    clearConsole();
    std::cout
        << Color::brightGreen
        << "[INF] SMTP TESTER RUNNING WITH " << numThreads << " THREAD(S)...\n\n"
        << Color::reset;
    std::vector<SMTPCredential> throttled;
    std::mutex throttledMutex;
    auto processCredentials = [&](const std::vector<SMTPCredential>& chunk, bool isRetry) {
        for (const auto& cred : chunk) {
            SMTPResult result;

            try {
                Poco::Net::MailMessage message;
                message.setSender("ECHO MAIL <" + cred.username + ">");
                message.addRecipient(Poco::Net::MailRecipient(
                    Poco::Net::MailRecipient::PRIMARY_RECIPIENT, recipient));
                message.setSubject("SMTP CONNECTIVITY CONFIRMATION");
                message.setContent(buildPlainBody(cred), Poco::Net::MailMessage::ENCODING_8BIT);

                Poco::Net::SecureSMTPClientSession session(cred.host, cred.port);
                session.setTimeout(Poco::Timespan(10, 0));
                session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN, cred.username, cred.password);
                session.sendMessage(message);
                session.close();
                result = SMTPResult::SUCCESS;

            }
            catch (Poco::Net::SMTPException& e) {
                int code = e.code();
                if (code == 421 || code == 450 || code == 451 || code == 452)
                    result = SMTPResult::THROTTLED;
                else
                    result = SMTPResult::DEAD;
            }
            catch (Poco::TimeoutException&) { result = SMTPResult::DEAD; }
            catch (Poco::Net::ConnectionRefusedException&) { result = SMTPResult::DEAD; }
            catch (Poco::Net::NetException&) { result = SMTPResult::DEAD; }
            catch (...) { result = SMTPResult::UNKNOWN; }

            int idx = ++totalTested;

            std::lock_guard<std::mutex> printLock(printMutex);
            switch (result) {

            case SMTPResult::SUCCESS:
                ++successCount;
                std::cout << Color::brightGreen
                    << "[" << idx << "] [LIVE] " << cred.host << "|" << cred.port
                    << "|" << cred.username << "|" << cred.password << "\n" << Color::reset;
                {
                    std::lock_guard<std::mutex> l(liveMutex);
                    liveFile << cred.raw() << "\n";
                    liveFile.flush();
                }
                break;

            case SMTPResult::THROTTLED:
                if (isRetry) {
                    ++failCount;
                    std::cout << Color::brightRed
                        << "[" << idx << "] [DEAD] (THROTTLED->DEAD) " << cred.host << "|" << cred.port
                        << "|" << cred.username << "|" << cred.password << "\n" << Color::reset;
                    {
                        std::lock_guard<std::mutex> l(failMutex);
                        failFile << cred.raw() << "\n";
                        failFile.flush();
                    }
                }
                else {
                    std::cout << Color::brightYellow
                        << "[" << idx << "] [THROTTLED] QUEUED FOR RETRY: " << cred.host
                        << "|" << cred.username << "|" << cred.password << "\n" << Color::reset;
                    {
                        std::lock_guard<std::mutex> l(throttledMutex);
                        throttled.push_back(cred);
                    }
                }
                break;

            case SMTPResult::DEAD:
            case SMTPResult::UNKNOWN:
                ++failCount;
                std::cout << Color::brightRed
                    << "[" << idx << "] [DEAD] " << cred.host << "|" << cred.port
                    << "|" << cred.username << "|" << cred.password << "\n" << Color::reset;
                {
                    std::lock_guard<std::mutex> l(failMutex);
                    failFile << cred.raw() << "\n";
                    failFile.flush();
                }
                break;
            }
        }
        };

    auto runThreaded = [&](const std::vector<SMTPCredential>& list, bool isRetry) {
        size_t count = std::min(numThreads, list.size());
        size_t chunkSize = list.size() / count;
        std::vector<std::thread> threads;

        for (size_t i = 0; i < count; ++i) {
            size_t start = i * chunkSize;
            size_t end = (i == count - 1) ? list.size() : start + chunkSize;
            std::vector<SMTPCredential> chunk(list.begin() + start, list.begin() + end);
            threads.emplace_back(processCredentials, std::move(chunk), isRetry);
        }
        for (auto& t : threads) t.join();
        };

    runThreaded(smtps, false);
    if (!throttled.empty()) {
        std::cout << Color::brightYellow
            << "\n[INF] RETESTING " << throttled.size() << " THROTTLED SMTP(S)...\n\n"
            << Color::reset;
        delay(3);
        std::vector<SMTPCredential> retryList = throttled;
        runThreaded(retryList, true);
    }

    liveFile.close();
    failFile.close();
    std::cout << Color::brightGreen
        << "\n==================================\n"
        << " SMTP TEST COMPLETED SUCCESSFULLY\n"
        << "==================================\n"
        << " [LIVE]  : " << successCount << "\n"
        << " [DEAD]  : " << failCount << "\n"
        << " [TOTAL] : " << totalTested << "\n"
        << "==================================\n"
        << Color::reset;

    return successCount > 0;
}
