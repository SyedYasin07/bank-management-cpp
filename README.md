# Bank Management System (C++17)

A clean, console-based Bank Management System written in original C++17 with CMake, smart pointers, integer-paise money representation, and plain-text persistence.

## Features

- **Role-Based Login (`Admin` & `User`):**
  - On first run (when no users exist), creates a dummy Admin login (`admin` / `admin123`) and announces it.
  - `Admin` has full client, transaction, total-balance, and login-log access.
  - `User` can access only their own linked account (view balance, deposit, withdraw, transfer out, and view their own history).
- **Client Management (Admin):** Add (with linked `User` login), view all, search (by ID, name, or account number), update, and delete clients.
- **Polymorphic Accounts & Transactions:**
  - `SavingsAccount`: enforces a minimum balance of `Rs. 500.00` (`50000` paise).
  - `CurrentAccount`: allows an overdraft limit up to `Rs. 1,000.00` (`-100000` paise).
  - Deposit, withdraw (`virtual withdraw()`), and pre-validated transfers (balance overflow and insufficient-balance checks run before mutating balances).
  - Throws `InsufficientBalanceException` when a withdrawal or transfer exceeds allowed funds.
- **Total Bank Balance:** Sums balances across all accounts in exact integer paise (`std::int64_t`).
- **History & Audit Logs:** Records every `Deposit`, `Withdraw`, `TransferOut`, and `TransferIn`, plus every `SUCCESS` and `FAILED` login attempt.
- **Plain-Text File Persistence (`data/*.txt`):**
  - Loads `users.txt`, `clients.txt`, `transactions.txt`, and `login_logs.txt` at startup and saves after every login or change via `.tmp` files.
  - Skips missing or corrupted lines without crashing, warns the user, and backs up existing `.txt` files into `data/backup_<timestamp>/` before overwriting.

## Folder Structure

```text
BankManagementSystem/
├── .gitignore
├── CMakeLists.txt
├── README.md
├── data/
│   └── .gitkeep
├── include/
│   ├── Account.h
│   ├── Bank.h
│   ├── Client.h
│   ├── ConsoleMenu.h
│   ├── CurrentAccount.h
│   ├── Exceptions.h
│   ├── FileStorage.h
│   ├── InputValidator.h
│   ├── SavingsAccount.h
│   ├── Transaction.h
│   └── User.h
├── src/
│   ├── Account.cpp
│   ├── Bank.cpp
│   ├── Client.cpp
│   ├── ConsoleMenu.cpp
│   ├── CurrentAccount.cpp
│   ├── FileStorage.cpp
│   ├── InputValidator.cpp
│   ├── SavingsAccount.cpp
│   ├── Transaction.cpp
│   ├── User.cpp
│   └── main.cpp
└── tests/
    └── test_bank.cpp
```

## Class Diagram

```mermaid
classDiagram
    class Account {
        <<abstract>>
        -string accountNumber_
        -int64_t balancePaise_
        +deposit(int64_t amountPaise)
        +withdraw(int64_t amountPaise)*
        +getAccountType()* string
        +getAccountNumber() string
        +getBalancePaise() int64_t
    }

    class SavingsAccount {
        +kMinBalancePaise = 50000
        +withdraw(int64_t amountPaise)
        +getAccountType() string
    }

    class CurrentAccount {
        +kOverdraftLimitPaise = 100000
        +withdraw(int64_t amountPaise)
        +getAccountType() string
    }

    class Client {
        -string clientId_
        -string name_
        -string phone_
        -string email_
        -unique_ptr~Account~ account_
        +getAccount() Account*
    }

    class User {
        -string username_
        -string password_
        -UserRole role_
        -string linkedClientId_
        +verifyPassword(string candidate) bool
    }

    class Transaction {
        -string transactionId_
        -TransactionType type_
        -string accountNumber_
        -string relatedAccountNumber_
        -int64_t amountPaise_
        -int64_t balanceAfterPaise_
        -string timestamp_
    }

    class LoginLogEntry {
        +string timestamp
        +string username
        +string role
        +bool success
    }

    class Bank {
        -unordered_map~string, unique_ptr~Client~~ clientsById_
        -unordered_map~string, string~ accountToClientId_
        -unordered_map~string, User~ usersByUsername_
        -vector~Transaction~ transactions_
        -vector~LoginLogEntry~ loginLogs_
        +addClient(...)
        +updateClient(...)
        +deleteClient(...)
        +searchClients(...)
        +deposit(...)
        +withdraw(...)
        +transfer(...)
        +authenticate(...)
        +getTotalBalancePaise() int64_t
    }

    class FileStorage {
        -path dataDirectory_
        +saveAll(Bank)
        +loadAll(Bank) LoadReport
        +backupExistingFiles() path
    }

    class InputValidator {
        +trim(string)$ string
        +isValidPhone(string)$ bool
        +isValidEmail(string)$ bool
        +parseRupeesToPaise(string)$ int64_t
        +formatPaise(int64_t)$ string
    }

    class InsufficientBalanceException {
        -int64_t requestedPaise_
        -int64_t availablePaise_
    }

    Account <|-- SavingsAccount
    Account <|-- CurrentAccount
    Client *-- Account : owns 1
    Bank *-- Client : owns
    Bank *-- User : stores
    Bank *-- Transaction : records
    Bank *-- LoginLogEntry : records
    FileStorage ..> Bank : saves / loads
    SavingsAccount ..> InsufficientBalanceException : throws
    CurrentAccount ..> InsufficientBalanceException : throws
```

## Build & Run on a Fresh Windows Machine

### Prerequisites
- **C++17 compiler:** MinGW-w64 (`g++` 9+ or `clang++`) or Visual Studio 2019/2022 Build Tools (`cl.exe`)
- **CMake:** 3.16 or newer
- **Build tool:** Ninja, MinGW Make, or MSBuild (bundled with Visual Studio)

*(Tip: Install MinGW-w64 to a folder path without spaces, such as `C:\mingw64`, to avoid Windows `ld.exe` linker issues with `default-manifest.o`.)*

### Build & Run Steps
Open a terminal in the project root directory (`BankManagementSystem`):

```powershell
# 1. Configure
cmake -S . -B build

# 2. Build app and tests
cmake --build build

# 3. Run the console app from the project root directory
.\build\bank_app.exe
```

*(If using Visual Studio's multi-config generator instead of Ninja/Make, the executables will be at `.\build\Debug\bank_app.exe` or pass `--config Release`.)*

## How to Run Tests

Tests run in isolated OS temporary folders and never touch `data/`.

```powershell
# Run via CTest
ctest --test-dir build --output-on-failure

# Or run the test executable directly
.\build\bank_tests.exe
```

## Sample Output

```text
=== Bank Management System ===
First run detected: created dummy Admin account.
  Username: admin
  Password: admin123

--- Main Menu ---
1. Login
0. Exit
Choose option: 1
Username: admin
Password: admin123
Welcome, admin (Admin)!

--- Admin Menu (admin) ---
1. Add Client
2. View All Clients
3. Search Clients
4. Update Client
5. Delete Client
6. Deposit
7. Withdraw
8. Transfer
9. View All Transactions
10. View Account Transactions
11. View Total Bank Balance
12. View Login Logs
0. Logout
Choose option: 1
Client ID: C001
Full Name: Alice Sharma
Phone (10-15 digits): 9876543210
Email: alice@example.com
Account Number: ACC1001
Account Type (Savings/Current): Savings
Initial Balance (Rs.): 1000.00
Login Username for Client: alice
Login Dummy Password for Client: alice123
Client and User login added and saved.

Choose option: 11
Total Bank Balance (1 accounts): Rs. 1000.00

Choose option: 0
Logged out.

--- Main Menu ---
1. Login
0. Exit
Choose option: 1
Username: alice
Password: alice123
Welcome, alice (User)!

--- User Menu (alice | Account: ACC1001) ---
1. View My Account & Balance
2. Deposit to My Account
3. Withdraw from My Account
4. Transfer from My Account
5. View My Transaction History
0. Logout
Choose option: 1
  C001 | Alice Sharma | 9876543210 | alice@example.com | ACC1001 (Savings) | Rs. 1000.00

Choose option: 0
Logged out.

--- Main Menu ---
1. Login
0. Exit
Choose option: 0
Goodbye!
```

## Limitations

- **Plain-text passwords and data storage:** Passwords, client profiles, transactions, and login logs are stored as plain-text `|`-delimited lines in `data/*.txt` with no hashing or encryption. Use dummy passwords only—this is not secure for real-world data.
- **Default admin credentials:** On first run, the application creates a predictable dummy Admin (`admin` / `admin123`), and there is no in-app password-change flow.
- **Single user only:** Designed for a single interactive console session at a time; there is no file locking or concurrency control if multiple instances run simultaneously.
- **Four files are not saved as one transaction:** `FileStorage::saveAll()` updates `users.txt`, `clients.txt`, `transactions.txt`, and `login_logs.txt` one by one via individual `.tmp` files. An I/O error partway through can leave earlier files updated while later files are not.
- **Must run from the project folder:** The application opens `"data"` as a relative path, so `bank_app.exe` must be launched from the project root directory (not from inside `build\`).
