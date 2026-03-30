#pragma once
#include <ctime>
#include <string>

#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

inline const std::string SERVICE_NAME = "com.echomail.license";
inline const std::string ACCOUNT_NAME = "expiry";

#include <Security/Security.h>
#include <CoreFoundation/CoreFoundation.h>
#include <string>

inline bool saveExpiry(std::time_t expiry) {
    std::string value = std::to_string(expiry);

    CFStringRef service = CFStringCreateWithCString(nullptr, SERVICE_NAME.c_str(), kCFStringEncodingUTF8);
    CFStringRef account = CFStringCreateWithCString(nullptr, ACCOUNT_NAME.c_str(), kCFStringEncodingUTF8);
    CFDataRef data = CFDataCreate(nullptr, (const UInt8*)value.c_str(), value.size());

    CFMutableDictionaryRef query = CFDictionaryCreateMutable(nullptr, 0,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);

    CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(query, kSecAttrService, service);
    CFDictionarySetValue(query, kSecAttrAccount, account);
    CFDictionarySetValue(query, kSecAttrSynchronizable, kCFBooleanFalse);

    CFMutableDictionaryRef update = CFDictionaryCreateMutable(nullptr, 0,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);

    CFDictionarySetValue(update, kSecValueData, data);

    OSStatus status = SecItemUpdate(query, update);

    if (status == errSecItemNotFound) {
        CFDictionarySetValue(query, kSecValueData, data);
        status = SecItemAdd(query, nullptr);
    }

    CFRelease(service);
    CFRelease(account);
    CFRelease(data);
    CFRelease(query);
    CFRelease(update);

    if (status == errSecUserCanceled || status == errSecAuthFailed) return false;

    return status == errSecSuccess;
}

inline bool loadExpiry(std::time_t& expiry) {
    CFStringRef service = CFStringCreateWithCString(nullptr, SERVICE_NAME.c_str(), kCFStringEncodingUTF8);
    CFStringRef account = CFStringCreateWithCString(nullptr, ACCOUNT_NAME.c_str(), kCFStringEncodingUTF8);

    CFMutableDictionaryRef query = CFDictionaryCreateMutable(nullptr, 0,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);

    CFDictionarySetValue(query, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(query, kSecAttrService, service);
    CFDictionarySetValue(query, kSecAttrAccount, account);
    CFDictionarySetValue(query, kSecAttrSynchronizable, kCFBooleanFalse);
    CFDictionarySetValue(query, kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(query, kSecMatchLimit, kSecMatchLimitOne);

    CFTypeRef result = nullptr;
    OSStatus status = SecItemCopyMatching(query, &result);

    CFRelease(service);
    CFRelease(account);
    CFRelease(query);

    if (status == errSecUserCanceled || status == errSecAuthFailed)
        return false;

    if (status != errSecSuccess || !result)
        return false;

    CFDataRef data = (CFDataRef)result;

    std::string value(
        reinterpret_cast<const char*>(CFDataGetBytePtr(data)),
        CFDataGetLength(data)
    );

    CFRelease(result);

    try {
        expiry = static_cast<std::time_t>(std::stoll(value));
        return true;
    }
    catch (...) {
        return false;
    }
}

#elif defined(__linux__)
#include <fstream>
#include <filesystem>
#include <cstdlib>
namespace fs = std::filesystem;

inline fs::path getLinuxLicensePath() {
    return fs::path(getenv("HOME")) / ".config" / ".echomail" / ".license";
}

inline bool saveExpiry(std::time_t expiry) {
    fs::path path = getLinuxLicensePath();
    fs::create_directories(path.parent_path());
    std::ofstream file(path);
    if (!file) return false;
    file << std::to_string(expiry);
    fs::permissions(path,
        fs::perms::owner_read | fs::perms::owner_write,
        fs::perm_options::replace);
    return true;
}

inline bool loadExpiry(std::time_t& expiry) {
    fs::path path = getLinuxLicensePath();
    if (!fs::exists(path)) return false;
    std::ifstream file(path);
    if (!file) return false;
    std::string value;
    std::getline(file, value);
    try { expiry = std::stoll(value); return true; }
    catch (...) { return false; }
}

#elif defined(_WIN32)
#include <windows.h>
#include <wincred.h>
#pragma comment(lib, "Credui.lib")

inline const std::wstring TARGET_NAME = L"EchoMailLicense";

inline bool saveExpiry(std::time_t expiry) {
    std::string value = std::to_string(expiry);
    CREDENTIALW cred = {};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = const_cast<LPWSTR>(TARGET_NAME.c_str());
    cred.CredentialBlobSize = (DWORD)value.size();
    cred.CredentialBlob = (LPBYTE)value.c_str();
    cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&cred, 0);
}

inline bool loadExpiry(std::time_t& expiry) {
    PCREDENTIALW cred = nullptr;
    if (!CredReadW(TARGET_NAME.c_str(), CRED_TYPE_GENERIC, 0, &cred))
        return false;
    std::string value(
        reinterpret_cast<char*>(cred->CredentialBlob),
        cred->CredentialBlobSize);
    CredFree(cred);
    try { expiry = std::stoll(value); return true; }
    catch (...) { return false; }
}

#endif


inline unsigned int daysRemaining(std::time_t expiry) {
    std::time_t currentTime = std::time(nullptr);
    if (expiry <= currentTime)  return 0;
    constexpr std::time_t SECONDS_PER_DAY = 86400;
    std::time_t secondsLeft = expiry - currentTime;
    return static_cast<unsigned int>((secondsLeft + SECONDS_PER_DAY - 1) / SECONDS_PER_DAY);
}

inline signed int checkLicense() {
    std::time_t expiry;
    if (!loadExpiry(expiry)) {
        expiry = std::time(nullptr) + (90 * 24 * 60 * 60);
        if (!saveExpiry(expiry)) return -1;
    }
    return daysRemaining(expiry);
}