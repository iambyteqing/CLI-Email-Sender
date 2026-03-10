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

    fs::path
        leads = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "leads.txt",
        letter = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "letter.txt",
        sendernames = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "sendernames.txt",
        subjects = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "subjects.txt",
        smtpfile = fs::path(parent) / "EMAIL SENDER" / type / "ACTIVE" / "smtp.txt",
        sentleads = fs::path(parent) / "EMAIL SENDER" / type / "SENT" / "sentleads.txt",
        failedleads = fs::path(parent) / "EMAIL SENDER" / type / "JUNK" / "failedleads.txt",
        failedsmtp = fs::path(parent) / "EMAIL SENDER" / type / "JUNK" / "failedsmtp.txt";

    if (isFileEmpty(leads) || isFileEmpty(letter) ||
        isFileEmpty(sendernames) || isFileEmpty(subjects) || isFileEmpty(smtpfile)) {
        clearConsole();
        std::cerr
            << Color::brightRed << "[ERR] " << type << " EMAIL SESSION FILES ARE EMPTY\n"
            << Color::brightGreen << "[INF] CHECK YOUR FILES AND TRY AGAIN.\n" << Color::reset;
        delay(3);
        return false;
    }

    bool letterIsHTML = isHTML(letter);

    std::ifstream letterFile(letter);
    if (!letterFile) {
        std::cout << Color::brightRed << "[ERR] FAILED TO READ LETTER FILE\n" << Color::reset;
        return false;
    }
    std::string letterContent((std::istreambuf_iterator<char>(letterFile)),
        std::istreambuf_iterator<char>());
    letterFile.close();

    if (type == "VARIABLE") {
        if (letterContent.find("{user_email}") == std::string::npos) {
            std::cout << Color::brightRed
                << "[ERR] VARIABLE FLAG {user_email} NOT FOUND IN LETTER\n"
                << "[INF] ADD {user_email} TO YOUR LETTER AND TRY AGAIN\n"
                << Color::reset;
            delay(3);
            return false;
        }
    }

    std::vector<std::string> senderNameList, subjectList, leadList;

    if (!fillContainer(senderNameList, sendernames) ||
        !fillContainer(subjectList, subjects) ||
        !fillContainer(leadList, leads)) {
        std::cout << Color::brightRed << "[ERR] FAILED TO LOAD SESSION FILES\n" << Color::reset;
        return false;
    }

    std::vector<SMTPCredential> smtpList;
    {
        std::ifstream file(smtpfile);
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            std::istringstream ss(line);
            std::string host, portStr, user, pass;
            if (std::getline(ss, host, '|') &&
                std::getline(ss, portStr, '|') &&
                std::getline(ss, user, '|') &&
                std::getline(ss, pass)) {
                try {
                    smtpList.push_back({ host, user, pass, std::stoi(portStr) });
                }
                catch (...) {
                    std::cout << Color::brightRed
                        << "[ERR] SKIPPING INVALID SMTP: " << line << "\n"
                        << Color::reset;
                }
            }
        }
    }

    if (smtpList.empty()) {
        std::cout << Color::brightRed << "[ERR] NO VALID SMTPS FOUND\n" << Color::reset;
        return false;
    }

    std::cout << Color::brightGreen
        << "[INF] " << leadList.size() << " LEADS LOADED\n"
        << "[INF] " << smtpList.size() << " SMTP(S) LOADED\n"
        << "[INF] " << subjectList.size() << " SUBJECT(S) LOADED\n"
        << "[INF] " << senderNameList.size() << " SENDER NAME(S) LOADED\n"
        << Color::reset;

    size_t maxThreads = std::thread::hardware_concurrency();
    if (maxThreads == 0) maxThreads = 2;
    size_t numThreads = 2;

    do {
        std::cout << Color::brightGreen
            << "[INF] YOUR CPU SUPPORTS UP TO " << maxThreads << " THREADS.\n"
            << "SPECIFY NUMBER OF THREADS (MIN 2, MAX " << maxThreads << "): " << Color::reset;
        std::cin >> numThreads;
        if (std::cin.fail() || numThreads < 2 || numThreads > maxThreads) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << Color::brightRed
                << "[ERR] INVALID INPUT. USE BETWEEN 2 AND " << maxThreads << " THREADS.\n"
                << Color::reset;
            delay(2);
            numThreads = 0;
        }
    } while (numThreads < 2 || numThreads > maxThreads);

    if (numThreads == maxThreads) {
        std::cout << Color::brightYellow
            << "[WARN] YOU ARE USING ALL AVAILABLE THREADS.\n"
            << "[WARN] THIS MAY AFFECT SYSTEM PERFORMANCE.\n"
            << "[WARN] IT IS RECOMMENDED TO SPARE AT LEAST 1 THREAD.\n"
            << Color::reset;
        delay(2);
    }

    size_t rotateEvery = 0;
    if (smtpList.size() > 1) {
        do {
            std::cout << Color::brightGreen
                << "[INF] " << smtpList.size() << " SMTP(S) FOUND, ROTATION IS AVAILABLE.\n"
                << "ROTATE SMTP EVERY HOW MANY SENDS: " << Color::reset;
            std::cin >> rotateEvery;
            if (std::cin.fail() || rotateEvery < 1) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                std::cout << Color::brightRed
                    << "[ERR] INVALID INPUT, ENTER A NUMBER GREATER THAN 0\n"
                    << Color::reset;
                delay(2);
                rotateEvery = 0;
            }
        } while (rotateEvery < 1);
    }

    clearConsole();
    std::cout << Color::brightGreen
        << "[INF] STARTING SENDER WITH " << numThreads << " THREAD(S)\n"
        << "[INF] LETTER FORMAT : " << (letterIsHTML ? "HTML" : "PLAIN TEXT") << "\n"
        << "[INF] SEND TYPE     : " << type << "\n"
        << "[INF] TOTAL LEADS   : " << leadList.size() << "\n"
        << "[INF] TOTAL SMTP(S) : " << smtpList.size() << "\n";
    if (smtpList.size() > 1)
        std::cout << "[INF] ROTATE EVERY  : " << rotateEvery << " SENDS\n";
    std::cout << "[INF] PRESS Q OR ESC TO INTERRUPT\n\n" << Color::reset;
    delay(2);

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
        std::cout << Color::brightRed << "[ERR] FAILED TO OPEN OUTPUT FILES\n" << Color::reset;
        return false;
    }

    std::thread keyListener([&]() {
        while (!stopRequested) {
#ifdef _WIN32
            if (GetAsyncKeyState('Q') & 0x8000 ||
                GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
                stopRequested = true;
            }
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
            if (ch == 'q' || ch == 'Q' || ch == 27) {
                stopRequested = true;
            }
#endif
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        });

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
                    std::lock_guard<std::mutex> leadLock(leadMutex);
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

            try {
                Poco::Net::MailMessage message;
                message.setSender(senderName + " <" + cred.username + ">");
                message.addRecipient(Poco::Net::MailRecipient(
                    Poco::Net::MailRecipient::PRIMARY_RECIPIENT, lead));
                message.setSubject(subject);
                if (letterIsHTML)
                    message.setContentType("text/html; charset=UTF-8");
                message.setContent(currentLetter, Poco::Net::MailMessage::ENCODING_8BIT);

                Poco::Net::SecureSMTPClientSession session(cred.host, cred.port);
                session.setTimeout(Poco::Timespan(10, 0));
                session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                    cred.username, cred.password);
                session.sendMessage(message);
                session.close();
                success = true;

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
                    printSentResult(sentCount, lead, senderName, subject, cred.username);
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
                    std::cout << Color::brightRed
                        << "┌─────────────────────────────────────────────\n"
                        << "│ [SMTP DEAD] BENCHING: " << cred.username << "\n"
                        << "│ TIME : " << getTimestamp() << "\n"
                        << "└─────────────────────────────────────────────\n"
                        << Color::reset;
                }

                if (allDead) {
                    {
                        std::lock_guard<std::mutex> pLock(printMutex);
                        std::cout << Color::brightRed
                            << "┌─────────────────────────────────────────────\n"
                            << "│ [ERR] ALL SMTPS ARE DEAD, STOPPING SENDER\n"
                            << "│ TIME : " << getTimestamp() << "\n"
                            << "└─────────────────────────────────────────────\n"
                            << Color::reset;
                    }
                    stopRequested = true;
                    {
                        std::lock_guard<std::mutex> leadLock(leadMutex);
                        remainingLeads.push_back(lead);
                    }

                }
                else if (hasNext) {
                    bool retrySuccess = false;
                    try {
                        Poco::Net::MailMessage message;
                        message.setSender(senderName + " <" + nextCred.username + ">");
                        message.addRecipient(Poco::Net::MailRecipient(
                            Poco::Net::MailRecipient::PRIMARY_RECIPIENT, lead));
                        message.setSubject(subject);
                        if (letterIsHTML)
                            message.setContentType("text/html; charset=UTF-8");
                        message.setContent(currentLetter,
                            Poco::Net::MailMessage::ENCODING_8BIT);

                        Poco::Net::SecureSMTPClientSession session(nextCred.host, nextCred.port);
                        session.setTimeout(Poco::Timespan(10, 0));
                        session.login(Poco::Net::SMTPClientSession::AUTH_LOGIN,
                            nextCred.username, nextCred.password);
                        session.sendMessage(message);
                        session.close();
                        retrySuccess = true;

                    }
                    catch (...) {}

                    if (retrySuccess) {
                        ++sentCount;
                        {
                            std::lock_guard<std::mutex> lock(smtpMutex);
                            ++sendsSinceRotation;
                        }
                        {
                            std::lock_guard<std::mutex> sLock(sentMutex);
                            sentFile << lead << "\n";
                            sentFile.flush();
                        }
                        {
                            std::lock_guard<std::mutex> pLock(printMutex);
                            printSentResult(sentCount, lead, senderName, subject, nextCred.username);
                        }
                    }
                    else {
                        ++failedCount;
                        {
                            std::lock_guard<std::mutex> fLock(failedMutex);
                            failFile << lead << "\n";
                            failFile.flush();
                        }
                        {
                            std::lock_guard<std::mutex> pLock(printMutex);
                            printFailedResult(failedCount, lead, senderName, subject, nextCred.username);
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
                    printFailedResult(failedCount, lead, senderName, subject, cred.username);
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

    runThreaded(leadList);

    stopRequested = true;
    if (keyListener.joinable()) keyListener.join();

    sentFile.close();
    failFile.close();
    deadFile.close();

    if (!remainingLeads.empty()) {
        std::cout << Color::brightYellow
            << "[INF] WRITING " << remainingLeads.size()
            << " REMAINING LEADS BACK TO LEADS FILE\n" << Color::reset;
        extractContainer(remainingLeads, leads);
    }
    else {
        std::ofstream clearLeads(leads, std::ios::trunc);
    }

    std::cout << Color::brightGreen
        << "\n=============================="
        << " EMAIL SENDER COMPLETE\n"
        << "\n==============================\n"
        << " [SENT]         : " << sentCount << "\n"
        << " [FAILED]       : " << failedCount << "\n"
        << " [DEAD SMTPS]   : " << deadSmtpCount << "\n"
        << " [ACTIVE SMTPS] : " << smtpList.size() << "\n"
        << "==============================\n"
        << Color::reset;

    return sentCount > 0;
}

bool microsoftSender(){}