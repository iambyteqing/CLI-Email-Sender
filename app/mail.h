#include <iostream>
#include "modules/consoleColorsNFormat.h"
#include "modules/utilities.h"
#ifndef MAIL_H
#define MAIL_H

class MailSystem {

    MailSystem() {
        std::cout << Color::brightGreen << "[INF] PLEASE WAIT, LOADING PROGRAM FILES..." << Color::reset;
        delay(2);
        clearConsole();
    }

    // # SORTER DIRECTORY
    static bool preparesorterfiles() {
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

    // # EXTRACTOR DIRECTORY
    static bool prepareExtractorFiles() {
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

    // # SMTP TESTER DIRECTORY
    static bool prepareSmtpTexterFiles() {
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

    // # EMAIL SENDER DIRECTORY
    static bool prepareEmailSenderFiles(const std::string& type) {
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
        if (!makeprogramfiles(mainFolder / "ACTIVE", { "leads.txt", "subjects.txt", "sendernames.txt", "smtps.txt" })) {
            std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FILES FAILED TO INITIALIZE IN ACTIVE\n" << Color::reset;
            return false;
        }

        if (!makeprogramfiles(mainFolder / "JUNK", { "deadsmtps.txt", "failedleads.txt" })) {
            std::cerr << Color::brightRed << "[ERR] " << type << " EMAIL SENDER FILES FAILED TO INITIALIZE IN JUNK\n" << Color::reset;
            return false;
        }

        return true;
    }
};


#endif