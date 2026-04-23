#include "MailUtilities.h"
#if defined(__unix__) || defined(__APPLE__)
#include <termios.h>
#include <unistd.h>
#endif
#ifdef _WIN32
#include <windows.h>
#endif
#include <random>

bool sender(const std::string& type) {
    if (!prepareEmailSenderFiles(type)) return false;
    clearConsole(true);
    char c;
    std::cout
        << Color::brightYellow
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║      ⚠  SESSION FILES CHECK           ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║ CONFIRM " << type << " FILES ARE NOT EMPTY\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  DO YOU WANT TO CONTINUE? (Y/N): " << Color::reset;
    std::cin >> c;
    if (c != 'y' && c != 'Y') return true;

    fs::path
        leads = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "leads.txt",
        letter = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "letter.txt",
        sendernames = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "sendernames.txt",
        subjects = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "subjects.txt",
        smtpfile = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "smtps.txt",
        sentleads = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "sentleads.txt",
        failedleads = fs::path(parent) / "EMAIL SENDER" / type / "JUNK" / "failedleads.txt",
        failedsmtp = fs::path(parent) / "EMAIL SENDER" / type / "JUNK" / "failedsmtp.txt",
        attachments = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "ATTACHMENTS",
        attachmentfile = "";

    bool usingAttachment = false;

    if (isFileEmpty(leads) || isFileEmpty(letter) ||
        isFileEmpty(sendernames) || isFileEmpty(subjects) || isFileEmpty(smtpfile)) {
        clearConsole(true);
        std::cerr
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  SESSION FILES EMPTY           ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║ TYPE : " << type << "\n"
            << "  ║ CHECK YOUR FILES AND TRY AGAIN        ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(3);
        return sender(type);
    }

    bool letterIsHTML = isHTML(letter);

    std::ifstream letterFile(letter);
    if (!letterFile) {
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  FAILED TO READ LETTER         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  CHECK LETTER FILE AND TRY AGAIN      ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        return false;
    }
    std::string letterContent((std::istreambuf_iterator<char>(letterFile)),
        std::istreambuf_iterator<char>());
    letterFile.close();

    if (type == "VARIABLE") {
        if (letterContent.find("{user_email}") == std::string::npos) {
            std::cout
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║      ✘  VARIABLE FLAG MISSING         ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  {user_email} NOT FOUND IN LETTER     ║\n"
                << "  ║  ADD FLAG TO YOUR LETTER AND RETRY    ║\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
            delay(3);
            return sender(type);
        }
    }

    if (DetectedFile(attachments)) {
        clearConsole(true);
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║  FILE DETECTED IN ATTACHMENT FOLDER   ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  USING ATTACHMENT? (Y/N): " << Color::reset;
        std::cin >> c;

        if (c == 'y' || c == 'Y') {
            usingAttachment = true;
            clearConsole(true);

            std::vector<fs::path> files;
            if (!fillContainerForMedia(files, attachments)) return sender(type);

            int choice = 0;
            listFolderFiles(attachments);
            std::cout << Color::brightCyan << "  [OPT] CHOOSE ATTACHMENT FILE: " << Color::reset;
            std::cin >> choice;

            while (choice < 1 || choice >(int)files.size()) {
                std::cout
                    << Color::brightRed
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║      ✘  INVALID CHOICE                ║\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << Color::reset;
                delay(1);
                clearConsole(true);
                listFolderFiles(attachments);
                std::cout << Color::brightCyan << "  [OPT] CHOOSE ATTACHMENT FILE: " << Color::reset;
                std::cin >> choice;
            }

            attachmentfile = files[choice - 1];
            delay(1);
            clearConsole(true);
        }
    }

    std::vector<std::string> senderNameList, subjectList, leadList;
    if (!fillContainer(senderNameList, sendernames) ||
        !fillContainer(subjectList, subjects) ||
        !fillContainer(leadList, leads)) {
        clearConsole(true);
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  FAILED TO LOAD FILES          ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  SESSION FILES COULD NOT BE LOADED    ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        return false;
    }

    std::vector<SMTPCredential> smtpList;
    {
        std::ifstream file(smtpfile);
        std::string   line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            std::istringstream ss(line);
            std::string host, portStr, user, pass, from;
            if (std::getline(ss, host, '|') &&
                std::getline(ss, portStr, '|') &&
                std::getline(ss, user, '|') &&
                std::getline(ss, pass, '|') &&
                std::getline(ss, from)) {
                try {
                    smtpList.push_back({ host, user, pass, from, std::stoi(portStr) });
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
    }

    clearConsole(true);

    if (smtpList.empty()) {
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ✘  NO VALID SMTPS FOUND          ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  CHECK YOUR SMTP FILE AND TRY AGAIN   ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(2);
        return false;
    }

    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║           SESSION FILES LOADED        ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║ LEAD(S)       : " << leadList.size() << "\n"
        << "  ║ SMTP(S)       : " << smtpList.size() << "\n"
        << "  ║ SUBJECT(S)    : " << subjectList.size() << "\n"
        << "  ║ SENDERNAME(S) : " << senderNameList.size() << "\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << Color::reset;
    delay(1);

    size_t maxThreads = std::thread::hardware_concurrency();
    if (maxThreads == 0) maxThreads = 2;
    size_t numThreads = 2;

    do {
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║        THREAD(S) CONFIGURATION        ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║ YOUR DEVICE SUPPORTS UP TO " << maxThreads << " THREADS ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  CHOOSE THREADS (MIN 2, MAX " << maxThreads << "): ";
        std::cin >> numThreads;
        if (std::cin.fail() || numThreads < 2 || numThreads > maxThreads) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            clearConsole(true);
            std::cout
                << Color::brightRed
                << "  ╔═══════════════════════════════════════╗\n"
                << "  ║     ✘  INVALID THREAD(S) CHOICE       ║\n"
                << "  ╠═══════════════════════════════════════╣\n"
                << "  ║  USE BETWEEN 2 AND " << maxThreads << " THREADS\n"
                << "  ╚═══════════════════════════════════════╝\n"
                << Color::reset;
            delay(2);
            clearConsole(true);
            numThreads = 0;
        }
    } while (numThreads < 2 || numThreads > maxThreads);

    if (numThreads == maxThreads) {
        clearConsole(true);
        std::cout
            << Color::brightYellow
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║      ⚠  PERFORMANCE WARNING           ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  YOU ARE USING ALL AVAILABLE THREADS  ║\n"
            << "  ║  THIS MAY AFFECT SYSTEM PERFORMANCE   ║\n"
            << "  ║  SPARE AT LEAST 1 THREAD IF POSSIBLE  ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  DO YOU WANT TO CONTINUE? (Y/N): " << Color::reset;
        std::cin >> c;
        if (c != 'y' && c != 'Y') return sender(type);
        clearConsole(true);
    }

    size_t rotateEvery = 0;
    if (smtpList.size() > 1) {
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║         SMTP ROTATION AVAILABLE       ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║ " << smtpList.size() << " SMTP(S) DETECTED\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  DO YOU WANT TO USE SMTP ROTATION? (Y/N): " << Color::reset;
        std::cin >> c;

        if (c == 'y' || c == 'Y') {
            clearConsole(true);
            do {
                std::cout
                    << Color::brightCyan
                    << "  ╔═══════════════════════════════════════╗\n"
                    << "  ║         SMTP ROTATION AVAILABLE       ║\n"
                    << "  ╠═══════════════════════════════════════╣\n"
                    << "  ║  TOTAL OF " << smtpList.size() << " SMTPS FOUND\n"
                    << "  ╚═══════════════════════════════════════╝\n"
                    << "\n"
                    << "  ROTATE SMTP EVERY HOW MANY SENDS: " << Color::reset;
                std::cin >> rotateEvery;
                if (std::cin.fail() || rotateEvery < 1) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    clearConsole(true);
                    std::cout
                        << Color::brightRed
                        << "  ╔═══════════════════════════════════════╗\n"
                        << "  ║            ✘  INVALID INPUT           ║\n"
                        << "  ╠═══════════════════════════════════════╣\n"
                        << "  ║ ENTER A ROTATION VALUE GREATER THAN 0 ║\n"
                        << "  ╚═══════════════════════════════════════╝\n"
                        << Color::reset;
                    delay(1);
                    clearConsole(true);
                    rotateEvery = 0;
                }
            } while (rotateEvery < 1);
        }
    }

    size_t delaySeconds = 3;
    std::cout
        << Color::brightCyan
        << "  ╔═══════════════════════════════════════╗\n"
        << "  ║           DELAY CONFIGURATION         ║\n"
        << "  ╠═══════════════════════════════════════╣\n"
        << "  ║        SET DELAY SPEED (SECONDS)      ║\n"
        << "  ╚═══════════════════════════════════════╝\n"
        << "\n"
        << "  CHOOSE DELAY (MIN 2, MAX 10): ";
    std::cin >> delaySeconds;
    while (std::cin.fail() || delaySeconds < 2 || delaySeconds > 10) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout
            << Color::brightRed
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║     ✘  INVALID DELAY CHOICE           ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║  USE A DELAY BETWEEN 2 AND 10 SECONDS \n"
            << "  ╚═══════════════════════════════════════╝\n"
            << Color::reset;
        delay(3);
        clearConsole(true);
        std::cout
            << Color::brightCyan
            << "  ╔═══════════════════════════════════════╗\n"
            << "  ║           DELAY CONFIGURATION         ║\n"
            << "  ╠═══════════════════════════════════════╣\n"
            << "  ║        SET DELAY SPEED (SECONDS)      ║\n"
            << "  ╚═══════════════════════════════════════╝\n"
            << "\n"
            << "  CHOOSE DELAY (MIN 2, MAX 10): ";
        std::cin >> delaySeconds;
    }


    clearConsole(true);
    std::cout
        << Color::brightCyan
        << "  ╔═════════════════════════════════════════════╗\n"
        << "  ║         EMAIL SESSION CONFIGURATION         ║\n"
        << "  ╠═════════════════════════════════════════════╣\n"
        << "  ║ LEAD(S)          : " << leadList.size() << "\n"
        << "  ║ SMTP(S)          : " << smtpList.size() << "\n"
        << "  ║ LETTER TYPE      : " << (letterIsHTML ? "HTML" : "PLAIN TEXT") << "\n"
        << "  ║ SESSION TYPE     : " << type << "\n"
        << "  ║ ROTATE EVERY     : " << rotateEvery << " SENDS\n"
        << "  ║ THREADS IN USE   : " << numThreads << "\n"
        << "  ║ DELAY PER SEND   : " << delaySeconds << " SECONDS\n"
        << "  ╠═════════════════════════════════════════════╣\n"
        << "  ║   PRESS Q OR q OR ESC TO INTERRUPT          ║\n"
        << "  ╚═════════════════════════════════════════════╝\n\n"
        << Color::reset;

    std::cout << Color::brightCyan << "  PRESS ENTER TO START..." << Color::reset;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    clearConsole(true);

    std::cout
        << Color::brightCyan
        << "  ╔═════════════════════════════════════════════╗\n"
        << "  ║    EMAIL OUTBOUND SESSION IN PROGRESS...    ║\n"
        << "  ╚═════════════════════════════════════════════╝\n\n"
        << Color::reset;

    std::atomic<bool>   stopRequested(false);
    std::atomic<int>    sentCount(0);
    std::atomic<int>    failedCount(0);
    std::atomic<int>    deadSmtpCount(0);
    std::atomic<size_t> sendsSinceRotation(0);

    std::mutex smtpMutex, sentMutex, failedMutex,
        failedSmtpMutex, leadMutex, printMutex, rngMutex;
    std::vector<std::string> remainingLeads;
    size_t currentSmtpIndex = 0;

    std::mt19937 rng(std::random_device{}());
    auto randomPick = [&](const std::vector<std::string>& vec) -> std::string {
        std::uniform_int_distribution<size_t> dist(0, vec.size() - 1);
        return vec[dist(rng)];
        };

    std::ofstream sentFile(sentleads, std::ios::app);
    std::ofstream failFile(failedleads, std::ios::app);
    std::ofstream deadFile(failedsmtp, std::ios::app);

    if (!sentFile || !failFile || !deadFile) {
        std::cout
            << Color::brightRed
            << "  ╔══════════════════════════════════════════════════╗\n"
            << "  ║    ✘  SESSION FAILED TO ACCESS OUTPUT FILES      ║\n"
            << "  ╠══════════════════════════════════════════════════╣\n"
            << "  ║   CHECK SENTLEADS, FAILEDLEADS AND DEADSMTPS     ║\n"
            << "  ╚══════════════════════════════════════════════════╝\n"
            << Color::reset;
        return false;
    }

    Poco::Net::initializeSSL();
    Poco::Net::SSLManager::InvalidCertificateHandlerPtr ptrHandler(
        new Poco::Net::AcceptCertificateHandler(false));
    Poco::Net::Context::Ptr ptrContext(
        new Poco::Net::Context(Poco::Net::Context::CLIENT_USE, ""));
    Poco::Net::SSLManager::instance().initializeClient(nullptr, ptrHandler, ptrContext);

    auto startKeyListener = [&]() -> std::thread {
        return std::thread([&]() {
            while (!stopRequested) {
#ifdef _WIN32
                if (GetAsyncKeyState('Q') & 0x8000 ||
                    GetAsyncKeyState(VK_ESCAPE) & 0x8000)
                    stopRequested = true;
#elif defined(__unix__) || defined(__APPLE__)
                struct termios oldt, newt;
                tcgetattr(STDIN_FILENO, &oldt);
                newt = oldt;
                newt.c_lflag &= ~(ICANON | ECHO);
                newt.c_cc[VMIN] = 0;
                newt.c_cc[VTIME] = 1;
                tcsetattr(STDIN_FILENO, TCSANOW, &newt);
                char ch = 0;
                read(STDIN_FILENO, &ch, 1);
                tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
                if (ch == 'q' || ch == 'Q' || ch == 27)
                    stopRequested = true;
#endif
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            });
        };

    auto sendSession = [&](const SMTPCredential& c, Poco::Net::MailMessage& message) {
        if (c.port == 465) {
            Poco::Net::SecureSMTPClientSession session(c.host, c.port);
            session.setTimeout(Poco::Timespan(10, 0));
            session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                c.username, c.password);
            session.sendMessage(message);
            session.close();
        }
        else {
            Poco::Net::SecureSMTPClientSession session(c.host, c.port);
            session.setTimeout(Poco::Timespan(10, 0));
            session.login();
            session.startTLS();
            session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                c.username, c.password);
            session.sendMessage(message);
            session.close();
        }
        };

    auto sendWorker = [&](std::vector<std::string> chunk) {
        for (const auto& lead : chunk) {

            if (stopRequested) {
                std::lock_guard<std::mutex> lock(leadMutex);
                remainingLeads.push_back(lead);
                continue;
            }

            SMTPCredential cred;
            bool smtpEmpty = false;
            {
                std::lock_guard<std::mutex> lock(smtpMutex);
                if (smtpList.empty()) {
                    smtpEmpty = true;
                }
                else {
                    if (rotateEvery > 0 && sendsSinceRotation >= rotateEvery) {
                        currentSmtpIndex = (currentSmtpIndex + 1) % smtpList.size();
                        sendsSinceRotation = 0;
                    }
                    cred = smtpList[currentSmtpIndex];
                }
            }

            if (smtpEmpty) {
                stopRequested = true;
                {
                    std::lock_guard<std::mutex> lock(leadMutex);
                    remainingLeads.push_back(lead);
                }
                continue;
            }

            std::string subject, senderName;
            {
                std::lock_guard<std::mutex> lock(rngMutex);
                subject = randomPick(subjectList);
                senderName = randomPick(senderNameList);
            }

            std::string currentLetter = letterContent;
            if (type == "VARIABLE") {
                size_t pos = 0;
                while ((pos = currentLetter.find("{user_email}", pos)) != std::string::npos) {
                    currentLetter.replace(pos, 12, lead);
                    pos += lead.size();
                }
            }

            bool success = false;
            bool smtpDead = false;

            auto prepareMessage = [&](const SMTPCredential& c) -> Poco::Net::MailMessage* {
                Poco::Net::MailMessage* msg = new Poco::Net::MailMessage();
                msg->setSender(senderName + " <" + c.customemail + ">");
                msg->addRecipient(Poco::Net::MailRecipient(
                    Poco::Net::MailRecipient::PRIMARY_RECIPIENT, lead));
                msg->setSubject(subject);
                if (usingAttachment) {
                    if (letterIsHTML) {
                        msg->addContent(new Poco::Net::StringPartSource(
                            currentLetter, "text/html; charset=UTF-8"),
                            Poco::Net::MailMessage::ENCODING_8BIT);
                    }
                    else {
                        msg->addContent(new Poco::Net::StringPartSource(
                            currentLetter, "text/plain; charset=UTF-8"),
                            Poco::Net::MailMessage::ENCODING_8BIT);
                    }
                    msg->addAttachment(attachmentfile.filename().string(),
                        new Poco::Net::FilePartSource(attachmentfile.string()),
                        Poco::Net::MailMessage::ENCODING_BASE64);
                }
                else {
                    if (letterIsHTML)
                        msg->setContentType("text/html; charset=UTF-8");
                    msg->setContent(currentLetter, Poco::Net::MailMessage::ENCODING_8BIT);
                }
                return msg;
                };

            try {
                Poco::Net::MailMessage* msg = prepareMessage(cred);
                try {
                    sendSession(cred, *msg);
                    delete msg;
                    success = true;
                }
                catch (...) {
                    delete msg;
                    throw;
                }
            }
            catch (Poco::Net::SMTPException& e) {
                int code = e.code();
                if (code == 535 || code == 550 || code == 553 || code == 554)
                    smtpDead = true;
            }
            catch (Poco::TimeoutException&) { smtpDead = true; }
            catch (Poco::Net::ConnectionRefusedException&) { smtpDead = true; }
            catch (Poco::Net::NetException&) { smtpDead = true; }
            catch (...) { smtpDead = true; }

            if (success) {
                ++sentCount;
                {
                    std::lock_guard<std::mutex> lock(smtpMutex);
                    ++sendsSinceRotation;
                }
                {
                    std::lock_guard<std::mutex> lock(sentMutex);
                    sentFile << lead << "\n";
                    sentFile.flush();
                }
                {
                    std::lock_guard<std::mutex> lock(printMutex);
                    printSentResult(sentCount, lead, senderName, subject, cred.customemail);
                }
                
                for (size_t i = 0; i < delaySeconds * 10; ++i) {
                    if (stopRequested) break;
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }

            }
            else if (smtpDead) {

                SMTPCredential nextCred;
                bool hasNext = false;
                bool allDead = false;

                {
                    std::lock_guard<std::mutex> lock(smtpMutex);
                    if (!smtpList.empty() &&
                        currentSmtpIndex < smtpList.size() &&
                        smtpList[currentSmtpIndex].username == cred.username) {
                            {
                                std::lock_guard<std::mutex> dLock(failedSmtpMutex);
                                deadFile << cred.raw() << "\n";
                                deadFile.flush();
                            }
                            ++deadSmtpCount;
                            smtpList.erase(smtpList.begin() + currentSmtpIndex);

                            if (smtpList.empty()) {
                                allDead = true;
                            }
                            else {
                                currentSmtpIndex = currentSmtpIndex % smtpList.size();
                                sendsSinceRotation = 0;
                                nextCred = smtpList[currentSmtpIndex];
                                hasNext = true;
                            }
                    }
                }

                {
                    std::lock_guard<std::mutex> pLock(printMutex);
                    std::cout
                        << Color::brightRed
                        << "  ╔═══════════════════════════════════════════════════╗\n"
                        << "  ║            ✘ THIS SMTP IS DEAD AND BENCHED        ║\n"
                        << "  ╠═══════════════════════════════════════════════════╣\n"
                        << "  ║ TIME : " << getTimestamp() << "\n"
                        << "  ║ HOST : " << cred.host << "\n"
                        << "  ║ PORT : " << cred.port << "\n"
                        << "  ║ USER : " << cred.username << "\n"
                        << "  ╚═══════════════════════════════════════════════════╝\n"
                        << Color::reset;
                }

                if (allDead) {
                    {
                        std::lock_guard<std::mutex> pLock(printMutex);
                        std::cout
                            << Color::brightRed
                            << "  ╔═══════════════════════════════════════════════╗\n"
                            << "  ║            ✘  ALL SMTPS ARE DEAD              ║\n"
                            << "  ╠═══════════════════════════════════════════════╣\n"
                            << "  ║        ALL SMTPS DEAD, STOPPING SENDER        ║\n"
                            << "  ╚═══════════════════════════════════════════════╝\n"
                            << Color::reset;
                    }
                    stopRequested = true;
                    {
                        std::lock_guard<std::mutex> lock(leadMutex);
                        remainingLeads.push_back(lead);
                    }

                }
                else if (hasNext) {
                    bool retrySuccess = false;
                    try {
                        Poco::Net::MailMessage* msg = prepareMessage(nextCred);
                        try {
                            sendSession(nextCred, *msg);
                            delete msg;
                            retrySuccess = true;
                        }
                        catch (...) {
                            delete msg;
                        }
                    }
                    catch (...) {}

                    if (retrySuccess) {
                        ++sentCount;
                        {
                            std::lock_guard<std::mutex> lock(smtpMutex);
                            ++sendsSinceRotation;
                        }
                        {
                            std::lock_guard<std::mutex> lock(sentMutex);
                            sentFile << lead << "\n";
                            sentFile.flush();
                        }
                        {
                            std::lock_guard<std::mutex> pLock(printMutex);
                            printSentResult(sentCount, lead, senderName, subject, nextCred.customemail);
                        }
                    }
                    else {
                        ++failedCount;
                        {
                            std::lock_guard<std::mutex> lock(failedMutex);
                            failFile << lead << "\n";
                            failFile.flush();
                        }
                        {
                            std::lock_guard<std::mutex> pLock(printMutex);
                            printFailedResult(failedCount, lead, senderName, subject, nextCred.customemail);
                        }
                    }
                }

            }
            else {
                ++failedCount;
                {
                    std::lock_guard<std::mutex> lock(failedMutex);
                    failFile << lead << "\n";
                    failFile.flush();
                }
                {
                    std::lock_guard<std::mutex> lock(printMutex);
                    printFailedResult(failedCount, lead, senderName, subject, cred.customemail);
                }
            }
        }
        };

    auto runThreaded = [&](const std::vector<std::string>& list) {
        size_t count = std::min(numThreads, list.size());
        size_t chunkSize = list.size() / count;
        std::vector<std::thread> threads;
        for (size_t i = 0; i < count; ++i) {
            size_t start = i * chunkSize;
            size_t end = (i == count - 1) ? list.size() : start + chunkSize;
            std::vector<std::string> chunk(list.begin() + start, list.begin() + end);
            threads.emplace_back(sendWorker, std::move(chunk));
        }
        for (auto& t : threads) t.join();
        };

    std::thread keyListener = startKeyListener();
    runThreaded(leadList);
    stopRequested = true;
    if (keyListener.joinable()) keyListener.join();

    while (!remainingLeads.empty()) {
        std::cout
            << Color::brightYellow
            << "  ╔══════════════════════════════════════════════════╗\n"
            << "  ║       ⚠  STOP SIGNAL DETECTED IN SESSION         ║\n"
            << "  ╠══════════════════════════════════════════════════╣\n"
            << "  ║  OUTBOUND SESSION HAS BEEN INTERCEPTED           ║\n"
            << "  ║  REMAINING LEADS : " << remainingLeads.size() << "\n"
            << "  ╚══════════════════════════════════════════════════╝\n"
            << "\n"
            << "  DO YOU WANT TO RESUME? (Y/N): " << Color::reset;

        char rc;
        std::cin >> rc;

        if (rc == 'y' || rc == 'Y') {
            std::vector<std::string> resumeLeads;
            {
                std::lock_guard<std::mutex> lock(leadMutex);
                resumeLeads = remainingLeads;
                remainingLeads.clear();
            }
            stopRequested = false;
            clearConsole(true);
            std::cout
                << Color::brightCyan
                << "  ╔══════════════════════════════════════════════════╗\n"
                << "  ║   ✔  RESUMING OUTBOUND SESSION, PLEASE WAIT...   ║\n"
                << "  ╚══════════════════════════════════════════════════╝\n"
                << Color::reset;
            delay(1);

            std::thread resumeListener = startKeyListener();
            runThreaded(resumeLeads);
            stopRequested = true;
            if (resumeListener.joinable()) resumeListener.join();

        }
        else {
            clearConsole(true);
            std::cout
                << Color::brightRed
                << "  ╔══════════════════════════════════════════════════╗\n"
                << "  ║   ✘  SESSION OUTBOUND STOPPED, PLEASE WAIT...    ║\n"
                << "  ╚══════════════════════════════════════════════════╝\n"
                << Color::reset;
            delay(1);
            break;
        }
    }

    sentFile.close();
    failFile.close();
    deadFile.close();

    if (!remainingLeads.empty()) {
        std::cout
            << Color::brightCyan
            << "  ╔═════════════════════════════════════════════════════╗\n"
            << "  ║            REMAINING LEADS NOTIFICATION             ║\n"
            << "  ╠═════════════════════════════════════════════════════╣\n"
            << "  ║ WRITING " << remainingLeads.size() << " LEADS BACK TO LEADS FILE\n"
            << "  ╚═════════════════════════════════════════════════════╝\n"
            << Color::reset;
        extractContainer(remainingLeads, leads);
    }
    else {
        std::ofstream clearLeads(leads, std::ios::trunc);
    }

    std::cout
        << Color::brightCyan
        << "  ╔════════════════════════════════════════════════════╗\n"
        << "  ║           MAIL OUTBOUND SESSION OVERVIEW           ║\n"
        << "  ╠════════════════════════════════════════════════════╣\n"
        << "  ║ SENT         : " << sentCount << "\n"
        << "  ║ FAILED       : " << failedCount << "\n"
        << "  ║ DEAD SMTPS   : " << deadSmtpCount << "\n"
        << "  ║ ACTIVE SMTPS : " << smtpList.size() << "\n"
        << "  ╚════════════════════════════════════════════════════╝\n"
        << Color::reset;

    std::cout << Color::brightCyan << "  PRESS ENTER TO CONTINUE..." << Color::reset;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
    return sentCount > 0;
}
