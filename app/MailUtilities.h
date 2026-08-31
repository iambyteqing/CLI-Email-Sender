#pragma once
#include "../modules/utilities.h"
#include <Poco/Exception.h>
#include <Poco/Net/MailMessage.h>
#include <Poco/Net/NetException.h>
#include <Poco/Net/FilePartSource.h>
#include <Poco/Net/StringPartSource.h>
#include <Poco/Net/SMTPClientSession.h>
#include <Poco/Net/SecureSMTPClientSession.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Net/AcceptCertificateHandler.h>
#include <Poco/Net/Context.h>
#include <Poco/Net/PrivateKeyPassphraseHandler.h>
#include <Poco/Net/MailRecipient.h>
#include <Poco/Timespan.h>
#include <set>
#include <ctime>
#include <queue>
#include <mutex>
#include <regex>
#include <limits>
#include <thread>
#include <vector>
#include <variant>
#include <iostream>
#include <unordered_set>
#include <unordered_map>
#ifndef MAIL_H
#define MAIL_H

inline std::mutex mtx;
struct SMTPCredential {
    std::string host, username, password, customemail;
    int port;
    std::string raw() const {
        return host + "|" + std::to_string(port) + "|" + username + "|" + password + "|" + customemail;
    }
};
enum class SMTPResult { SUCCESS, DEAD, THROTTLED, UNKNOWN };
inline std::string buildPlainBody(const SMTPCredential& cred) {
    return
        "HELLO FRIEND,\n\n"
        "THIS IS A RESPONSE CONNECTIVITY TEST FOR SMTP:\n\n"
        "SERVER   : " + cred.host + "\n" +
        "PORT NO    : " + std::to_string(cred.port) + "\n" +
        "USERNAME : " + cred.username + "\n" +
        "PASSWORD : " + cred.password + "\n\n"
        "TG: ECHOVSL\n"
        "BEST REGARDS,\n";
}
bool smtptester();
bool sorter();
bool extractor();
bool sender(const std::string& type);
inline bool preparesorterfiles() {
    if (!makedirectory(parent, "SORTER")) {
        std::cerr << Color::brightRed << "[ERR] SORTER FOLDER FAILED TO INITIALIZE\n";
        return false;
    }
    fs::path sorterDirectory = fs::path(parent) / "SORTER";

    if (!makeprogramfiles(sorterDirectory, { "raw.txt", "sorted.txt" })) {
        std::cerr << Color::brightRed << "[ERR] SORTER FILES FAILED TO INITIALIZE\n";
        return false;
    }
    return true;
}
inline bool prepareExtractorFiles() {
    if (!makedirectory(parent, "EXTRACTOR")) {
        std::cerr << Color::brightRed << "[ERR] EXTRACTOR FOLDER FAILED TO INITIALIZE\n";
        return false;
    }
    fs::path extractorDirectory = fs::path(parent) / "EXTRACTOR";

    if (!makeprogramfiles(extractorDirectory, { "raw.txt", "extracted.txt" })) {
        std::cerr << Color::brightRed << "[ERR] EXTRACTOR FILES FAILED TO INITIALIZE\n";
        return false;
    }
    return true;
}
inline bool prepareSmtpTesterFiles() {
    if (!makedirectory(parent, "SMTP TESTER")) {
        std::cerr << Color::brightRed << "[ERR] SMTP TESTER FOLDER FAILED TO INITIALIZE\n";
        return false;
    }
    fs::path smtpTesterDirectory = fs::path(parent) / "SMTP TESTER";

    if (!makeprogramfiles(smtpTesterDirectory, { "raw.txt", "live.txt", "testleads.txt","failed.txt" })) {
        std::cerr << Color::brightRed << "[ERR] SMTP TESTER FILES FAILED TO INITIALIZE\n";
        return false;
    }
    return true;
}
inline bool prepareEmailSenderFiles(const std::string& type) {
    if (!makedirectory(parent, "EMAIL SENDER")) {
        std::cerr << Color::brightRed << "[ERR] EMAIL SENDER FOLDER FAILED TO INITIALIZE\n";
        return false;
    }

    fs::path emailSenderDirectory = fs::path(parent) / "EMAIL SENDER";
    fs::path mainFolder = emailSenderDirectory / type;

    if (!makedirectory(emailSenderDirectory, type)) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FOLDER FAILED TO INITIALIZE\n";
        return false;
    }
    if (!makedirectory(mainFolder, "JUNK") || !makedirectory(mainFolder, "ACTIVE") || !makedirectory(mainFolder / "ACTIVE", "ATTACHMENTS")) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER SUBFOLDERS FAILED TO INITIALIZE\n";
        return false;
    }
    if (!makeprogramfiles(mainFolder / "ACTIVE", { "letter.txt", "leads.txt", "subjects.txt", "sendernames.txt", "smtps.txt", "sentleads.txt" })) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FILES FAILED TO INITIALIZE IN ACTIVE\n";
        return false;
    }

    if (!makeprogramfiles(mainFolder / "JUNK", { "deadsmtps.txt", "failedleads.txt" })) {
        std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FILES FAILED TO INITIALIZE IN JUNK\n";
        return false;
    }

    return true;
}
inline int countSmtps(const fs::path& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << Color::brightRed
            << "[ERR] SMTP COUNTER COULD NOT ACCESS FILE PATH, CHECK IF FILE EXIST\n"
            ;
        return 0;
    }

    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) ++count;
    }
    return count;
}
inline size_t countLines(const fs::path& path) {
    std::ifstream file(path);
    size_t count = 0;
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
        << "  ╔════════════════════════════════════════════════════════════╗\n"
        << "  ║               ✔  EMAIL OUTBOUND CONFIRMED                  ║\n"
        << "  ╠════════════════════════════════════════════════════════════╣\n"
        << "  ║  TO      : " << lead << "\n"
        << "  ║  FROM    : " << senderName << "\n"
        << "  ║  SUBJECT : " << subject << "\n"
        << "  ║  SMTP    : " << smtpUser << "\n"
        << "  ║  TIME    : " << getTimestamp() << "\n"
        << "  ╚════════════════════════════════════════════════════════════╝\n"
        << Color::reset;
}

inline void printFailedResult(int count, const std::string& lead, const std::string& senderName, const std::string& subject, const std::string& smtpUser) {
    std::cout
        << Color::brightRed
        << "  ╔════════════════════════════════════════════════════════════╗\n"
        << "  ║                 ✘  EMAIL OUTBOUND FAILED                   ║\n"
        << "  ╠════════════════════════════════════════════════════════════╣\n"
        << "  ║  TO      : " << lead << "\n"
        << "  ║  FROM    : " << senderName << "\n"
        << "  ║  SUBJECT : " << subject << "\n"
        << "  ║  SMTP    : " << smtpUser << "\n"
        << "  ║  TIME    : " << getTimestamp() << "\n"
        << "  ╚════════════════════════════════════════════════════════════╝\n";
}
#endif