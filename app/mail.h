#include <iostream>
#include "modules/consoleColorsNFormat.h"
#include "modules/utilities.h"
#ifndef MAIL_H
#define MAIL_H

class MailSystem {

    static std::string sorterDirectory, extractorDirectory, smtpTesterDirectory;

    static bool preparesorterfiles() {
        if (!makedirectory(parent, "SORTER")) {
            std::cerr << "[ERR] SORTER PROGRAM FOLDER FAILED TO INITIALIZE\n";
            return false;
        }
        fs::path sorterDirectory = fs::path(parent) / "SORTER";

        if (!makeprogramfiles(sorterDirectory, { "raw.txt", "sorted.txt" })) {
            std::cerr << "[ERR] SORTER PROGRAM FILES FAILED TO INITIALIZE\n";
            return false;
        }
        return true;
    }


    static bool prepareExtractorFiles() {
        if (!makedirectory(parent, "EXTRACTOR")) {
            std::cerr << "[ERR] EXTRACTOR PROGRAM FOLDER FAILED TO INITIALIZE\n";
            return false;
        }
        fs::path extractorDirectory = fs::path(parent) / "EXTRACTOR";

        if (!makeprogramfiles(extractorDirectory, { "raw.txt", "extracted.txt" })) {
            std::cerr << "[ERR] EXTRACTOR PROGRAM FILES FAILED TO INITIALIZE\n";
            return false;
        }
        return true;
    }

    static bool prepareSmtpTexterFiles() {
        if (!makedirectory(parent, "SMTP TESTER")) {
            std::cerr << "[ERR] SMTP TESTER PROGRAM FOLDER FAILED TO INITIALIZE\n";
            return false;
        }
        fs::path smtpTesterDirectory = fs::path(parent) / "SMTP TESTER";

        if (!makeprogramfiles(smtpTesterDirectory, { "raw.txt", "live.txt", "failed.txt" })) {
            std::cerr << "[ERR] SMTP TESTER PROGRAM FILES FAILED TO INITIALIZE\n";
            return false;
        }
        return true;
    }
};


#endif