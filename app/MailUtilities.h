#include <Poco/Exception.h>
#include <Poco/Net/SMTPClientSession.h>
#include <Poco/Net/SecureSMTPClientSession.h>
#include <Poco/Net/MailMessage.h>
#include <Poco/Net/NetException.h>
#include <iostream>
#include <set>
#include <ctime>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <regex>
#include <unordered_set>
#include <variant>
#include "../modules/consoleColorsNFormat.h"
#include "../modules/utilities.h"
#ifndef MAIL_H
#define MAIL_H

inline std::mutex mtx;
struct SMTPCredential {
    std::string host, username, password;
    int port;
    std::string raw() const {
        return host + "|" + std::to_string(port) + "|" + username + "|" + password;
    }
};
enum class SMTPResult { SUCCESS, DEAD, THROTTLED, UNKNOWN };
inline std::string buildPlainBody(const SMTPCredential& cred) {
    return
        "HELLO FRIEND,\n\n"
        "THIS IS A SUCCESSFUL CONNECTIVITY TEST FOR SMTP INFO:\n\n"
        "SERVER   : " + cred.host + "\n" +
        "PORT NO    : " + std::to_string(cred.port) + "\n" +
        "USERNAME : " + cred.username + "\n" +
        "PASSWORD : " + cred.password + "\n\n"
        "TG: ECHOVSL\n"
        "OUR REGARDS,\n";
}

bool smtptester();
bool sorter();
bool extractor();
bool sender(const std::string& type);
// bool constantMailer();
// bool variableMailer();
inline bool preparesorterfiles() {
    if (!makedirectory(parent, "SORTER")) {
        std::cerr << Color::brightRed << "[ERR] SORTER FOLDER FAILED TO INITIALIZE\n";
        return false;
    }
    fs::path sorterDirectory = fs::path(parent) / "SORTER";

    if (!makeprogramfiles(sorterDirectory, { "raw.txt", "sorted.txt" })) {
        std::cerr << Color::brightRed << "[ERR] SORTER FILES FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    return true;
}
inline bool prepareExtractorFiles() {
    if (!makedirectory(parent, "EXTRACTOR")) {
        std::cerr << Color::brightRed << "[ERR] EXTRACTOR FOLDER FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    fs::path extractorDirectory = fs::path(parent) / "EXTRACTOR";

    if (!makeprogramfiles(extractorDirectory, { "raw.txt", "extracted.txt" })) {
        std::cerr << Color::brightRed << "[ERR] EXTRACTOR FILES FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    return true;
}
inline bool prepareSmtpTesterFiles() {
    if (!makedirectory(parent, "SMTP TESTER")) {
        std::cerr << Color::brightRed << "[ERR] SMTP TESTER FOLDER FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    fs::path smtpTesterDirectory = fs::path(parent) / "SMTP TESTER";

    if (!makeprogramfiles(smtpTesterDirectory, { "raw.txt", "live.txt", "failed.txt" })) {
        std::cerr << Color::brightRed << "[ERR] SMTP TESTER FILES FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    return true;
}
inline bool prepareEmailSenderFiles(const std::string& type) {
    if (!makedirectory(parent, "EMAIL SENDER")) {
        std::cerr << Color::brightRed << "[ERR] EMAIL SENDER FOLDER FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }

    fs::path emailSenderDirectory = fs::path(parent) / "EMAIL SENDER";
    fs::path mainFolder = emailSenderDirectory / type;

    if (!makedirectory(emailSenderDirectory, type)) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FOLDER FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    if (!makedirectory(mainFolder, "JUNK") || !makedirectory(mainFolder, "ACTIVE")) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER SUBFOLDERS FAILED TO INITIALIZE\n" << Color::reset;
        return false;
    }
    if (!makeprogramfiles(mainFolder / "ACTIVE", { "letter.txt", "leads.txt", "subjects.txt", "sendernames.txt", "smtps.txt" })) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FILES FAILED TO INITIALIZE IN ACTIVE\n" << Color::reset;
        return false;
    }

    if (!makeprogramfiles(mainFolder / "JUNK", { "deadsmtps.txt", "failedleads.txt" })) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FILES FAILED TO INITIALIZE IN JUNK\n" << Color::reset;
        return false;
    }

    return true;
}
inline int countSmtps(const fs::path& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << Color::brightRed
            << "[ERR] SMTP COUNTER COULD NOT ACCESS FILE PATH, CHECK IF FILE EXIST\n"
            << Color::reset;
        return 0;
    }

    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) ++count;
    }
    return count;
}

inline std::string getTimestamp() {
    std::time_t now = std::time(nullptr);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&now));
    return std::string(buf);
}

inline void printSentResult(int count, const std::string& lead, const std::string& senderName, const std::string& subject, const std::string& smtpUser) {
    std::cout
        << Color::brightGreen
        << "┌──────────────────────────────────────────────────────────\n"
        << "│ [INF] SENT SUCCESSFULLY\n"
        << "├──────────────────────────────────────────────────────────\n"
        << "│ " << Color::brightYellow << "TO      : " << lead << "\n"
        << "│ " << Color::brightYellow << "FROM    : " << senderName << "\n"
        << "│ " << Color::brightYellow << "SUBJECT : " << subject << "\n"
        << "│ " << Color::brightYellow << "SMTP    : " << smtpUser << "\n"
        << "│ " << Color::brightYellow << "TIME    : " << getTimestamp() << "\n" << Color::brightGreen
        << "└──────────────────────────────────────────────────────────\n"
        << Color::reset;
}

inline void printFailedResult(int count, const std::string& lead, const std::string& senderName, const std::string& subject, const std::string& smtpUser) {
    std::cout
        << Color::brightRed
        << "┌──────────────────────────────────────────────────────────\n"
        << "│ [WAR] FAILED ATTEMPT\n"
        << "├──────────────────────────────────────────────────────────\n"
        << "│  " << Color::brightYellow << "TO      : " << lead << "\n"
        << "│  " << Color::brightYellow << "FROM    : " << senderName << "\n"
        << "│  " << Color::brightYellow << "SUBJECT : " << subject << "\n"
        << "│  " << Color::brightYellow << "SMTP    : " << smtpUser << "\n"
        << "│  " << Color::brightYellow << "TIME    : " << getTimestamp() << "\n" << Color::brightRed
        << "└──────────────────────────────────────────────────────────\n"
        << Color::reset;
}
#endif