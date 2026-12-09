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
    clearConsole();
    std::cerr
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║          ✘  WARNING ALERT             ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  RAW.TXT IS EMPTY.                    ║\n"
        << "  ║  UPLOAD DATA AND TRY AGAIN.           ║\n"
        << "  ║  RESTARTING CURRENT PROGRAM...        ║\n"
        << "  ╚═══════════════════════════════════════╝\n";
    delay(2);
    return sorter();
  }
  int x;
  clearConsole();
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
    std::cout << Color::brightCyan << "  [OPT] DO YOU WANT DATA SORTED ALPHABETICAL ORDER? (Y/N)\n ";
    std::cin >> c;
    clearConsole();
    std::variant<std::set<std::string>, std::unordered_set<std::string>> container;
    if (c == 'y' || c == 'Y') {
      container = std::set<std::string>{};
    } else {
      container = std::unordered_set<std::string>{};
    }

    // FILL THE CHOSEN CONTAINER WITH DATA FROM RAW.TXT AND THEN EXTRACT UNIQUE VALUES TO SORTED.TXT
    if (!std::visit([&](auto& col) -> bool {
          return fillContainer(col, raw);
        },
                    container)) {
      return false;
    }
    size_t sizeAfter = std::visit([](auto& col) -> size_t { return col.size(); }, container);
    size_t totalLines = countLines(raw);
    size_t duplicatesRemoved = totalLines > sizeAfter ? totalLines - sizeAfter : 0;
    std::visit([&](auto& col) { extractContainer(col, sort); }, container);
    clearConsole();
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║            SORTING SUMMARY            ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  DUPLICATES      : " << duplicatesRemoved << "\n"
        << "  ║  CLEAN EMAILS    : " << sizeAfter << "\n"
        << "  ║  EMAILS SCANNED  : " << totalLines << "\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    std::cout << Color::brightCyan << "PRESS ENTER TO CONTINUE...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    clearConsole();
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
      size_t firstDot = domain.find('.');
      if (firstDot != std::string::npos) {
        domain = domain.substr(0, firstDot);
      }
      std::transform(domain.begin(), domain.end(), domain.begin(), ::tolower);
      domainMap[domain].push_back(line);
    }
    inFile.close();

    size_t numThreads = 2;
    size_t fileSize = fs::file_size(raw);

    if (fileSize > 2 * 1024 * 1024) {
      size_t maxThreads = std::thread::hardware_concurrency();
      if (maxThreads <= 1) maxThreads = 2;

      do {
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║       MULTITHREADING RECOMMENDED      ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  DATA SIZE IS ABOVE 2MB               ║\n"
            << "  ║  TOTAL CPU THREADS : " << maxThreads << "\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  CHOOSE THREADS TO USE: " << Color::reset;
        std::cin >> numThreads;
        if (std::cin.fail() || numThreads < 1) {
          std::cin.clear();
          std::cin.ignore(10000, '\n');
          std::cout
              << Color::brightRed
              << "  ╔═══════════════════════════════════════╗\n"
              << "  ║      ✘  INVALID THREADS CHOICE        ║\n"
              << "  ╚═══════════════════════════════════════╝\n"
              << Color::reset;
          delay(2);
          clearConsole();
          numThreads = 0;
        }
      } while (std::cin.fail() || numThreads < 1);
    }

    fs::path sorterDir = fs::path(parent) / "SORTER" / "DOMAINS";
    fs::create_directories(sorterDir);

    clearConsole();
    std::cout
        << Color::brightCyan
        << "  ╔════════════════════════════════════════╗\n"
        << "  ║  EMAIL GROUPING BY DOMAIN IN PROGRESS  ║\n"
        << "  ╚════════════════════════════════════════╝\n"
        << Color::reset;
    delay(2);

    std::vector<std::pair<std::string, std::vector<std::string>>> domainList(
        domainMap.begin(), domainMap.end());

    std::atomic<size_t> domainCount(0);
    std::atomic<size_t> totalLines(0);

    numThreads = std::min(numThreads, domainList.size());

    auto writeWorker = [&](const std::vector<std::pair<std::string, std::vector<std::string>>>& chunk) {
      for (const auto& [domain, entries] : chunk) {
        fs::path domainFile = sorterDir / (domain + ".txt");
        std::ofstream outFile(domainFile, std::ios::app);
        for (const auto& entry : entries) {
          outFile << entry << "\n";
        }
        domainCount++;
        totalLines += entries.size();
      }
    };

    size_t chunkSize = domainList.size() / numThreads;
    std::vector<std::thread> threads;
    for (size_t i = 0; i < numThreads; ++i) {
      size_t start = i * chunkSize;
      size_t end = (i == numThreads - 1) ? domainList.size() : start + chunkSize;
      std::vector<std::pair<std::string, std::vector<std::string>>> chunk(
          domainList.begin() + start, domainList.begin() + end);
      threads.emplace_back(writeWorker, std::move(chunk));
    }
    for (auto& t : threads) t.join();

    clearConsole();
    std::cout
        << Color::brightCyan
        << "  ╔════════════════════════════════════════╗\n"
        << "  ║      EMAIL DOMAIN GROUPING SUMMARY     ║\n"
        << "  ╠════════════════════════════════════════╣\n"
        << "  ║ TOTAL EMAILS  : " << totalLines << "\n"
        << "  ║ TOTAL DOMAINS : " << domainCount << "\n"
        << "  ╚════════════════════════════════════════╝\n"
        << Color::reset;

    std::cout << Color::brightCyan << "  PRESS ENTER TO CONTINUE..." << Color::reset;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    clearConsole();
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
  clearConsole();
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
    clearConsole();
    std::cerr
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║          ✘  WARNING ALERT             ║\n"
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
  clearConsole();
  size_t numThreads = 2;

  if (fileSize > 2 * 1024 * 1024) {
    size_t maxThreads = std::thread::hardware_concurrency();
    if (maxThreads <= 1) maxThreads = 2;

    do {
      std::cout
          << Color::brightCyan
          << "  ╔═══════════════════════════════════════╗\n"
          << "  ║       MULTITHREADING RECOMMENDED      ║\n"
          << "  ╠═══════════════════════════════════════╣\n"
          << "  ║  DATA SIZE IS ABOVE 2MB                \n"
          << "  ║  TOTAL CPU THREADS : " << maxThreads << "\n"
          << "  ╚═══════════════════════════════════════╝\n"
          << "\n"
          << "CHOOSE THREADS TO USE: ";
      std::cin >> numThreads;
      if (std::cin.fail() || numThreads < 1 || numThreads > maxThreads) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << Color::brightRed << "\n[ERR] INVALID THREAD(S) CHOICE.\n";
        delay(2);
        clearConsole();
        numThreads = 0;
      }
    } while (std::cin.fail() || numThreads < 1);
  }

  clearConsole();
  std::cout
      << Color::brightCyan
      << "  ╔═══════════════════════════════════════╗\n"
      << "  ║           EXTRACTOR RUNNING           ║\n"
      << "  ╠═══════════════════════════════════════╣\n"
      << "  ║  " << numThreads << " THREADS ARE CURRENTLY IN USE       ║\n"
      << "  ╚═══════════════════════════════════════╝\n"
      << "\n";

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
  clearConsole();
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
  clearConsole();
  return true;
}
bool smtptester() {
  if (!prepareSmtpTesterFiles()) return false;
  fs::path raw = fs::path(parent) / "SMTP TESTER" / "raw.txt";
  fs::path live = fs::path(parent) / "SMTP TESTER" / "live.txt";
  fs::path fail = fs::path(parent) / "SMTP TESTER" / "failed.txt";
  fs::path leads = fs::path(parent) / "SMTP TESTER" / "testleads.txt";
  bool useHTML = false;
  clearConsole();
  char ch;
  std::cout
      << Color::brightCyan
      << "  ╔═══════════════════════════════════════╗\n"
      << "  ║     SMTP TESTER FILE COMFIRMATION     ║\n"
      << "  ╠═══════════════════════════════════════╣\n"
      << "  ║ CONFIRM RAW.TXT FILE IS NOT EMPTY     ║\n"
      << "  ╚═══════════════════════════════════════╝\n"
      << "\n"
      << "  DO YOU WANT TO PROCEED? (Y/N): ";
  std::cin >> ch;
  if (ch != 'y' && ch != 'Y') return true;
  clearConsole();
  std::cout
      << Color::brightCyan
      << "  ╔═══════════════════════════════════════╗\n"
      << "  ║       USE HTML SMTP TEXT LETTER?      ║\n"
      << "  ╚═══════════════════════════════════════╝\n"
      << "\n"
      << "  PROCEED? (Y/N): ";
  std::cin >> ch;
  useHTML = (ch != 'y' && ch != 'Y') ? false : true;

  if (isFileEmpty(raw) || isFileEmpty(leads)) {
    clearConsole();
    std::cerr
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║          ✘  WARNING ALERT             ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  RAW.TXT OR TESTLEADS.TXT IS EMPTY    ║\n"
        << "  ║  UPLOAD DATA AND TRY AGAIN            ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    delay(2);
    return smtptester();
  }

  successCount = 0;
  failCount = 0;
  totalTested = 0;

  std::ifstream inputFile(raw);
  if (!inputFile) {
    clearConsole();
    std::cerr
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║          ✘  WARNING ALERT             ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  RAW.TXT IS NOT ACCESSIBLE            ║\n"
        << "  ║  CHECK FILE AND TRY AGAIN             ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    return smtptester();
  }

  clearConsole();
  std::vector<SMTPCredential> smtps;
  std::string line;
  while (std::getline(inputFile, line)) {
    if (line.empty()) continue;
    std::istringstream ss(line);
    std::string host, portStr, user, pass, from, norep;
    if (std::getline(ss, host, '|') &&
        std::getline(ss, portStr, '|') &&
        std::getline(ss, user, '|') &&
        std::getline(ss, pass, '|') &&
        std::getline(ss, from, '|') &&
        std::getline(ss, norep)) {
      try {
        smtps.push_back({host, user, pass, from, norep, std::stoi(portStr)});
      } catch (...) {
        std::cout << Color::brightRed
                  << "SKIPPED SMTP: " << line << "\n"
                  << "BECAUSE OF INVALID PORT.\n"
                  << Color::reset;
        delay(1);
      }
    } else {
      std::cout << Color::brightRed
                << "SKIPPED SMTP: " << line << "\n"
                << "BECAUSE OF INVALID SMTP FORMAT.\n"
                << Color::reset;
      delay(1);
    }
  }
  inputFile.close();

  std::vector<std::string> testLeads;
  if (!fillContainer(testLeads, leads)) {
    clearConsole();
    std::cout
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║      ✘  FAILED TO LOAD TESTLEADS      ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  CHECK TESTLEADS.TXT AND TRY AGAIN    ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    delay(2);
    return false;
  }

  clearConsole();
  if (smtps.empty()) {
    std::cout
        << Color::brightRed
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║      ✘  NO VALID SMTP ENTRIES         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║  CHECK SMTP FORMATS AND TRY AGAIN     ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    delay(2);
    return false;
  }

  std::cout
      << Color::brightCyan
      << "  ╔═══════════════════════════════════════╗\n"
      << "  ║         SMTP TESTER IS READY          ║\n"
      << "  ╠═══════════════════════════════════════╣\n"
      << "  ║  SMTP(S) LOADED      : " << smtps.size() << "\n"
      << "  ║  TEST LEADS LOADED   : " << testLeads.size() << "\n"
      << "  ╚═══════════════════════════════════════╝\n"
      << Color::reset;
  delay(2);

  size_t numThreads = 1;
  if (smtps.size() >= 10) {
    size_t maxThreads = std::thread::hardware_concurrency();
    if (maxThreads == 0) maxThreads = 1;
    do {
      std::cout
          << Color::brightCyan
          << "  ╔═══════════════════════════════════════╗\n"
          << "  ║       RECOMMENDING MULTITHREADING     ║\n"
          << "  ╠═══════════════════════════════════════╣\n"
          << "  ║  CPU THREADS : " << maxThreads << "\n"
          << "  ╚═══════════════════════════════════════╝\n\n"
          << "  SPECIFY HOW MANY THREADS TO USE: ";
      std::cin >> numThreads;
      if (std::cin.fail() || numThreads < 1) {
        clearConsole();
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  INVALID THREADS CHOICE        ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        clearConsole();
        numThreads = 1;
      }
    } while (std::cin.fail() || numThreads < 1);
  }

  clearConsole();
  std::ofstream liveFile(live, std::ios::app);
  std::ofstream failFile(fail, std::ios::app);
  // if (!liveFile || !failFile) {
  //   std::cout
  //       << Color::brightRed
  //       << "  ╔═══════════════════════════════════════════╗\n"
  //       << "  ║ CONFIRM THESE FILES EXIST AND TRY AGAIN   ║\n"
  //       << "  ╠═══════════════════════════════════════════╣\n"
  //       << "  ║  1. live.txt                              ║\n"
  //       << "  ║  2. failed.txt                            ║\n"
  //       << "  ╚═══════════════════════════════════════════╝\n"
  //       << Color::reset;
  //   std::cout << Color::brightCyan << "  PRESS ENTER TO CONTINUE..." << Color::reset;
  //   std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  //   std::cin.get();
  //   return smtptester();
  // }

  clearConsole();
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
  static thread_local std::mt19937 rng{std::random_device{}()};
  auto processCredentials = [&](const std::vector<SMTPCredential>& chunk, bool isRetry) {
    for (const auto& cred : chunk) {
      SMTPResult result = SMTPResult::DEAD;

      for (const auto& recipient : testLeads) {
        try {
          Poco::Net::MailMessage* msg = new Poco::Net::MailMessage();
          msg->setSender("ECHOMAIL <" + cred.sendermail + ">");
          msg->addRecipient(Poco::Net::MailRecipient(Poco::Net::MailRecipient::PRIMARY_RECIPIENT, recipient));
          msg->setSubject("SMTP CONNECTIVITY CONFIRMATION");
          msg->setDate(Poco::Timestamp());
          msg->set(Poco::Net::MailMessage::HEADER_MIME_VERSION, "1.0");
          msg->set("Reply-To", cred.noreply);
          {
            auto at = cred.sendermail.find('@');
            std::string domain = (at == std::string::npos) ? "localhost" : cred.sendermail.substr(at + 1);

            std::string uid = Poco::UUIDGenerator::defaultGenerator().createRandom().toString();
            const std::string& ua = UAgents[std::uniform_int_distribution<std::size_t>(0, UAgents.size() - 1)(rng)];
            std::string cleanUid;
            cleanUid.reserve(uid.size());
            for (char ch : uid)
              if (ch != '-') cleanUid += ch;
            msg->set("Message-Id", "<" + cleanUid + "@" + domain + ">");
            msg->set("X-Mailer", ua);
          }
          if (useHTML) {
            msg->setContentType("text/html; charset=UTF-8");
            msg->setContent(buildHtmlBody(cred), Poco::Net::MailMessage::ENCODING_8BIT);
          } else {
            msg->setContentType("text/plain; charset=UTF-8");
            msg->setContent(buildPlainBody(cred), Poco::Net::MailMessage::ENCODING_8BIT);
          }
          try {
            Poco::Net::SecureSMTPClientSession session(cred.host, cred.port);
            session.setTimeout(Poco::Timespan(10, 0));
            if (cred.port == 465) {
              session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                            cred.username, cred.password);
            } else {
              session.login();
              session.startTLS();
              session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                            cred.username, cred.password);
            }
            session.sendMessage(*msg);
            session.close();
            delete msg;
            result = SMTPResult::SUCCESS;
          } catch (...) {
            delete msg;
            throw;
          }

        } catch (Poco::Net::SMTPException& e) {
          int code = e.code();
          result = (code == 421 || code == 450 || code == 451 || code == 452) ? SMTPResult::THROTTLED : SMTPResult::DEAD;
          break;
        } catch (Poco::TimeoutException&) {
          result = SMTPResult::DEAD;
          break;
        } catch (Poco::Net::ConnectionRefusedException&) {
          result = SMTPResult::DEAD;
          break;
        } catch (Poco::Net::NetException&) {
          result = SMTPResult::DEAD;
          break;
        } catch (...) {
          result = SMTPResult::UNKNOWN;
          break;
        }
      }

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
          } else {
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
      << "  ║     SMTP CONNECTIVITY TEST SUMMARY    ║\n"
      << "  ╠═══════════════════════════════════════╣\n"
      << "  ║  LIVE  : " << successCount << "\n"
      << "  ║  DEAD  : " << failCount << "\n"
      << "  ║  TOTAL : " << totalTested << "\n"
      << "  ╚═══════════════════════════════════════╝\n"
      << Color::reset;

  std::cout << Color::brightCyan << "  PRESS ENTER TO CONTINUE..." << Color::reset;
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  std::cin.get();
  clearConsole();
  return successCount > 0;
}
