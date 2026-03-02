# 📧 ECHO MAIL SENDER (UNDER DEVELOPMEMT)

A fast, cross-platform email utility written in C++ for sending bulk emails, sorting lists, extracting addresses, and testing SMTP servers.

---

## Features

### ✉️ Email Sending

- **Constant mode** — Send the same email to all recipients
- **Variable mode** — Personalize each email with dynamic content per recipient

### 🗂️ Sorter

- **Remove duplicates** — Strip duplicate entries from your list, with optional alphabetical ordering
- **Sort by domain** — Group emails by domain and output a separate file per domain (e.g. `gmail.com.txt`, `yahoo.com.txt`)

### 🔍 Email Extractor

- Scan and extract email addresses from any file automatically

### 🛰️ SMTP Tester

- Test SMTP servers for liveness before sending to avoid failed deliveries

---

## Platform Support

| Platform | Supported |
| -------- | --------- |
| Windows  | ✅        |
| macOS    | ✅        |
| Linux    | ✅        |

---

## Getting Started

### Prerequisites

- C++17 or later
- A compatible SMTP server or credentials

### Build

```bash
git clone https://github.com/iambyteqing/CLI-Email-Sender.git
cd CLI-Email-Sender
mkdir build && cd build
cmake ..
make
```

### Run

```bash
./emailsender
```

---

## Usage

On launch, you'll be presented with a menu to choose your operation:

```
1  SEND EMAIL
2  SORTER
3  EXTRACT EMAILS
4  TEST SMTP
0  EXIT
```

### Sending Emails

Choose between **constant** (same message to all) or **variable** (personalized per recipient). Provide your recipient list, SMTP credentials, and message content when prompted.

### Sorter

Place your raw email list in `SORTER/raw.txt`. Then choose:

- **Remove duplicates** — outputs a clean deduplicated list to `SORTER/sorted.txt`
- **Sort by domain** — outputs one `.txt` file per domain inside `SORTER/domains/`

### Email Extractor

Point the extractor at any file and it will parse out all valid email addresses found within it.

### SMTP Tester

Enter your SMTP host and port to check if the server is live and reachable before running a send operation.

---

## File Structure

```
emailsender/
├── SORTER/
│   ├── raw.txt          # Your input email list
│   ├── sorted.txt       # Deduplicated output
│   └── domains/         # Per-domain sorted files
│       ├── gmail.com.txt
│       ├── yahoo.com.txt
│       └── ...
```

---

## License

MIT License. See `LICENSE` for details.
