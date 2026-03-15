# ECHO MAIL — CLI Email Utility

A fast, cross-platform CLI email utility written in C++ for sending bulk emails, sorting lists, extracting addresses, and testing SMTP servers.

---

## Features

### Email Sender

- Constant and variable sending modes
- Multithreaded for high performance
- SMTP rotation and auto failover
- Session resume on interruption

### Sorter

- Duplicate removal with optional alphabetical ordering
- Domain-based sorting with summary report

### Email Extractor

- Extract valid email addresses from any file
- Multithreaded for large files

### SMTP Tester

- Batch test SMTP servers for liveness
- Automatic retry on throttled servers

---

## Platform Support

| Platform | Supported   |
| -------- | ----------- |
| macOS    | ✅          |
| Linux    | ✅          |
| Windows  | ⚠️ Untested |

---

## Installation

```bash
curl -fsSL https://raw.githubusercontent.com/iambyteqing/CLI-Email-Sender/main/req.sh | bash
```

> Your system password will be prompted during installation.

---

## Contact

Telegram: [@ECHOVSL](https://t.me/ECHOVSL)

---

## License

MIT License. See `LICENSE` for details.
