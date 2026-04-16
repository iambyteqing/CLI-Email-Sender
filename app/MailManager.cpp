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
    clearConsole(true);
    char ch;

    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║       LEAD SORTER INITIALIZER         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║ CONFIRM RAW.TXT FILE IS NOT EMPTY     ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  DO YOU WANT TO PROCEED? (Y/N): ";
    std::cin >> ch;
    if (ch != 'y' && ch != 'y') {
        return true;
    }
    if (isFileEmpty(raw)) {
        clearConsole(true);
        std::cerr
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║       ✘  CAUTION NOTIFICATION         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  RAW.TXT IS EMPTY.                    ║\n"
            << "  ║  UPLOAD DATA AND TRY AGAIN.           ║\n"
            << "  ║  RESTARTING CURRENT PROGRAM...        ║\n"
            << "  ╚═══════════════════════════════════════╝\n";
        delay(2);
        return sorter();
    }
    int x;
    clearConsole(true);
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║         SELECT SORTING METHOD         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [1]  REMOVE DUPLICATES ONLY          ║\n"
        << "  ║  [2]  SORT BY DOMAIN                  ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  [0]  EXIT                            ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  CHOOSE OPERATION: ";
    std::cin >> x;
    if (x == 0) return true;

    if (x == 1) {
        char c;
        std::variant<std::set<std::string>, std::unordered_set<std::string>> container;
        std::cout << Color::brightCyan << "  [OPT] DO YOU WANT DATA SORTED ALPHABETICAL ORDER? (Y/N)\n ";
        std::cin >> c;
        clearConsole();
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
        clearConsole();
        std::ifstream inFile(raw);
        if (!inFile.is_open()) {
            std::cerr
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║      ✘  SORTER ERROR                  ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  FAILED TO ACCESS RAW DATA FILE       ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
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
        clearConsole(true);
        std::cout << Color::brightCyan
            << "\n╔═══════════════════════════════════════════════════╗\n"
            << "  ║                   SORTER SUMMARY                  ║\n"
            << "  ╠══════════════════════════╦════════════════════════╣\n"
            << "     DOMAIN                  ║  EMAIL COUNT            \n"
            << "  ╠══════════════════════════╬════════════════════════╣\n";
        for (const auto& [domain, entries] : domainMap) {
            fs::path domainFile = sorterDir / (domain + ".txt");
            std::ofstream outFile(domainFile, std::ios::app);
            std::string domainUpper = domain;
            std::transform(domainUpper.begin(), domainUpper.end(), domainUpper.begin(), ::toupper);
            if (!outFile.is_open()) {
                std::cerr << Color::brightRed << "[ERR] SORTER FAILED TO WRITE RESULTS OF " << domainUpper << " TO FILE\n";
                continue;
            }
            for (const auto& entry : entries) {
                outFile << entry << "\n";
            }
            domainCount++;
            totalLines += entries.size();
            std::cout << Color::brightCyan
                << "  " << std::left << std::setw(24) << domainUpper
                << "║  " << std::setw(22) << entries.size() << "\n";
        }
        std::cout << Color::brightCyan
            << "  ══════════════════════════╬════════════════════════\n"
            << "  TOTAL DOMAINS : " << std::left << std::setw(8) << domainCount
            << "\n"
            << "  TOTAL EMAILS: " << std::setw(13) << totalLines << "\n"
            << "  ══════════════════════════╩════════════════════════\n"
            ;
        std::cout << Color::brightCyan << "PRESS ENTER TO CONTINUE...";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cin.get();
        clearConsole(true);
        return true;
    }

    std::cerr
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║      ✘  INCORRECT ENTRY ALERT         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║ RESTARTING CURRENT PROGRAM...         ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    delay(2);
    return sorter();
}
bool extractor() {

    if (!prepareExtractorFiles()) return false;
    fs::path raw = fs::path(parent) / "EXTRACTOR" / "raw.txt";
    fs::path out = fs::path(parent) / "EXTRACTOR" / "extracted.txt";
    clearConsole(true);
    char ch;
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║         EXTRACTOR INITIALIZER         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║ CONFIRM RAW.TXT FILE IS NOT EMPTY     ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  DO YOU WANT TO PROCEED? (Y/N): ";
    std::cin >> ch;
    if (ch != 'y' && ch != 'y') {
        return true;
    }
    if (isFileEmpty(raw)) {
        clearConsole(true);
        std::cerr
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║       ✘  CAUTION NOTIFICATION         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  RAW.TXT IS EMPTY                     ║\n"
            << "  ║  UPLOAD DATA AND TRY AGAIN            ║\n"
            << "  ╚═══════════════════════════════════════╝\n";
        delay(2);
        return extractor();
    }
    std::ifstream inputfile(raw, std::ios::binary);
    if (!inputfile) return false;

    inputfile.seekg(0, std::ios::end);
    size_t fileSize = static_cast<size_t>(inputfile.tellg());
    inputfile.seekg(0, std::ios::beg);
    std::string data(fileSize, '\0');
    inputfile.read(&data[0], fileSize);
    inputfile.close();
    clearConsole(true);
    size_t numThreads = 2;

    if (fileSize > 2 * 1024 * 1024) {
        size_t maxThreads = std::thread::hardware_concurrency();
        if (maxThreads <= 2) maxThreads = 4;

        do {
            std::cout
                << Color::brightCyan
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║       MULTITHREADING RECOMMENDED      ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  DATA SIZE IS ABOVE 2MB                \n"
                << "  ║  CPU THREADS : " << maxThreads << "\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << "\n"
                << "CHOOSE THREADS TO USE (MIN 2, MAX " << maxThreads - 2 << "): ";
            std::cin >> numThreads;
            if (std::cin.fail() || numThreads < 2 || numThreads > maxThreads - 2) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << Color::brightRed << "\n[ERR] INVALID INPUT. USE BETWEEN 2 AND " << maxThreads - 2 << " THREADS.\n";
                delay(2);
                clearConsole(true);
                numThreads = 0;
            }
        } while (numThreads < 2 || numThreads > maxThreads - 2);
    }

    clearConsole(true);
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║           EXTRACTOR RUNNING           ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  " << numThreads << " THREADS ARE CURRENTLY IN USE       ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        ;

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
        std::cout << Color::brightRed << "[ERR] FAILED TO WRITE EXTRACTED RESULTS TO FILE.\n";
        delay(1);
        return false;
    }

    for (const auto& email : results) {
        outputfile << email << "\n";
    }
    outputfile.close();
    clearConsole(true);
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════════╗\n"
        << "  ║           EXTRACTION SUMMARY              ║\n"
        << "  ╠═══════════════════════════════════════════╣\n"
        << "  ║ " << results.size() << " EMAILS EXTRACTED \n"
        << "  ╚═══════════════════════════════════════════╝\n"
        << "\n";
    std::cout << Color::brightCyan << "PRESS ENTER TO CONTINUE...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    clearConsole(true);
    return true;
}

bool smtptester() {
    if (!prepareSmtpTesterFiles()) return false;
    fs::path raw = fs::path(parent) / "SMTP TESTER" / "raw.txt";
    fs::path live = fs::path(parent) / "SMTP TESTER" / "live.txt";
    fs::path fail = fs::path(parent) / "SMTP TESTER" / "failed.txt";
    clearConsole(true);
    char ch;
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║        SMTP TESTER INITIALIZER        ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║ CONFIRM RAW.TXT FILE IS NOT EMPTY     ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  DO YOU WANT TO PROCEED? (Y/N): ";
    std::cin >> ch;
    if (ch != 'y' && ch != 'Y') return true;

    if (isFileEmpty(raw)) {
        clearConsole(true);
        std::cerr
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║       ✘  CAUTION NOTIFICATION         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  RAW.TXT IS EMPTY                     ║\n"
            << "  ║  UPLOAD DATA AND TRY AGAIN            ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        return smtptester();
    }

    successCount = 0;
    failCount = 0;
    totalTested = 0;

    std::ifstream inputFile(raw);
    if (!inputFile) {
        clearConsole(true);
        std::cerr
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║       ✘  CAUTION NOTIFICATION         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  RAW.TXT IS NOT ACCESSIBLE            ║\n"
            << "  ║  CHECK FILE AND TRY AGAIN             ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        return smtptester();
    }

    std::vector<SMTPCredential> smtps;
    std::string line;
    while (std::getline(inputFile, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        std::string host, portStr, user, pass, from;
        if (std::getline(ss, host, '|') &&
            std::getline(ss, portStr, '|') &&
            std::getline(ss, user, '|') &&
            std::getline(ss, pass, '|') &&
            std::getline(ss, from)) {
            try {
                smtps.push_back({ host, user, pass, from, std::stoi(portStr) });
            }
            catch (...) {
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║      ✘  INVALID SMTP SKIPPED          ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << "  SMTP: " << line << "\n"
                    << Color::reset;
                delay(2);
            }
        }
        else {
            std::cout
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║      ✘  INVALID SMTP SKIPPED          ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << "  SMTP: " << line << "\n"
                << Color::reset;
            delay(2);
        }
    }
    inputFile.close();

    if (smtps.empty()) {
        clearConsole(true);
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  NO VALID SMTP ENTRIES         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  CHECK RAW.TXT AND TRY AGAIN          ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        return false;
    }

    std::string recipient;
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║         SMTP TESTER IS READY          ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  SMTP(S) LOADED : " << smtps.size() << "\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  ENTER TEST EMAIL ADDRESS: " << Color::reset;
    std::cin >> recipient;

    size_t numThreads = 1;
    if (smtps.size() >= 10) {
        size_t maxThreads = std::thread::hardware_concurrency();
        if (maxThreads <= 2) maxThreads = 4;

        do {
            std::cout
                << Color::brightCyan
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║        MULTITHREADING AVAILABLE       ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  CPU THREADS : " << maxThreads << "\n"
                << "  ╚═══════════════════════════════════════╝\n\n"
                << "  SPECIFY THREADS (MIN 2, MAX " << maxThreads - 2 << "): " << Color::reset;
            std::cin >> numThreads;
            if (std::cin.fail() || numThreads < 2 || numThreads > maxThreads - 2) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║      ✘  INVALID THREADS CHOICE        ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  USE BETWEEN 2 AND " << maxThreads - 2 << " THREADS\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
                delay(2);
                clearConsole(true);
                numThreads = 0;
            }
        } while (numThreads < 2 || numThreads > maxThreads - 2);
    }

    std::ofstream liveFile(live, std::ios::app);
    std::ofstream failFile(fail, std::ios::app);
    if (!liveFile || !failFile) {
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║    ✘  FAILED TO OPEN OUTPUT FILES     ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║ CONFIRM YOUR FILES EXIST AND RETRY    ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        return false;
    }

    clearConsole(true);
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║         SMTP TESTER RUNNING           ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  USING " << numThreads << " THREAD(S)\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;

    Poco::Net::initializeSSL();
    Poco::Net::SSLManager::InvalidCertificateHandlerPtr ptrHandler(
        new Poco::Net::AcceptCertificateHandler(false));
    Poco::Net::Context::Ptr ptrContext(
        new Poco::Net::Context(Poco::Net::Context::CLIENT_USE, ""));
    Poco::Net::SSLManager::instance().initializeClient(nullptr, ptrHandler, ptrContext);

    std::vector<SMTPCredential> throttled;
    std::mutex throttledMutex;

    auto processCredentials = [&](const std::vector<SMTPCredential>& chunk, bool isRetry) {
        for (const auto& cred : chunk) {
            SMTPResult result;

            try {
                Poco::Net::MailMessage* msg = new Poco::Net::MailMessage();
                msg->setSender("ECHO MAIL <" + cred.customemail + ">");
                msg->addRecipient(Poco::Net::MailRecipient(
                    Poco::Net::MailRecipient::PRIMARY_RECIPIENT, recipient));
                msg->setSubject("SMTP CONNECTIVITY CONFIRMATION");
                msg->setContent(buildPlainBody(cred), Poco::Net::MailMessage::ENCODING_8BIT);

                try {
                    Poco::Net::SecureSMTPClientSession session(cred.host, cred.port);
                    session.setTimeout(Poco::Timespan(10, 0));
                    if (cred.port == 465) {
                        session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                            cred.username, cred.password);
                    }
                    else {
                        session.login();
                        session.startTLS();
                        session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                            cred.username, cred.password);
                    }
                    session.sendMessage(*msg);
                    session.close();
                    delete msg;
                    result = SMTPResult::SUCCESS;
                }
                catch (...) {
                    delete msg;
                    throw;
                }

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
                std::cout
                    << Color::brightGreen
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║  [" << idx << "]  ✔  SMTP IS ACTIVE\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  HOST : " << cred.host << "\n"
                    << "  ║  PORT : " << cred.port << "\n"
                    << "  ║  USER : " << cred.username << "\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
                {
                    std::lock_guard<std::mutex> l(liveMutex);
                    liveFile << cred.raw() << "\n";
                    liveFile.flush();
                }
                break;

            case SMTPResult::THROTTLED:
                if (isRetry) {
                    ++failCount;
                    std::cout
                        << Color::brightRed
                        << "  ╔═══════════════════════════════════════╗\n"
                        << "  ║  [" << idx << "] ✘  SMTP THROTTLED → DEAD\n"
                        << "  ╠═══════════════════════════════════════╣\n"
                        << "  ║  HOST : " << cred.host << "\n"
                        << "  ║  PORT : " << cred.port << "\n"
                        << "  ║  USER : " << cred.username << "\n"
                        << "  ╚═══════════════════════════════════════╝\n"
                        << Color::reset;
                    {
                        std::lock_guard<std::mutex> l(failMutex);
                        failFile << cred.raw() << "\n";
                        failFile.flush();
                    }
                }
                else {
                    std::cout
                        << Color::brightYellow
                        << "  ╔═══════════════════════════════════════╗\n"
                        << "  ║  [" << idx << "] ⚠  SMTP THROTTLED\n"
                        << "  ╠═══════════════════════════════════════╣\n"
                        << "  ║  QUEUED FOR RETRY                     ║\n"
                        << "  ║  HOST : " << cred.host << "\n"
                        << "  ║  USER : " << cred.username << "\n"
                        << "  ╚═══════════════════════════════════════╝\n"
                        << Color::reset;
                    {
                        std::lock_guard<std::mutex> l(throttledMutex);
                        throttled.push_back(cred);
                    }
                }
                break;

            case SMTPResult::DEAD:
            case SMTPResult::UNKNOWN:
                ++failCount;
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║  [" << idx << "] ✘  SMTP IS DEAD\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  HOST : " << cred.host << "\n"
                    << "  ║  PORT : " << cred.port << "\n"
                    << "  ║  USER : " << cred.username << "\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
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
        std::cout
            << Color::brightYellow
            << "\n\n"
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ⚠  RETESTING THROTTLED SMTPS     ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  " << throttled.size() << " QUEUED FOR RETEST\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(3);
        std::vector<SMTPCredential> retryList = throttled;
        runThreaded(retryList, true);
    }

    liveFile.close();
    failFile.close();

    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║        TOTAL SMTP TESTS SUMMARY       ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  LIVE  : " << successCount << "\n"
        << "  ║  DEAD  : " << failCount << "\n"
        << "  ║  TOTAL : " << totalTested << "\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;

    std::cout << Color::brightCyan << "  PRESS ENTER TO CONTINUE..." << Color::reset;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    clearConsole(true);
    return successCount > 0;
}

