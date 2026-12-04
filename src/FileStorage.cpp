#include "FileStorage.h"
#include "InputValidator.h"

#include <array>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

FileStorage::FileStorage(std::filesystem::path dataDirectory)
    : dataDirectory_(std::move(dataDirectory)) {
    if (dataDirectory_.empty()) {
        throw std::invalid_argument("Data directory cannot be empty");
    }
}

const std::filesystem::path& FileStorage::getDataDirectory() const noexcept {
    return dataDirectory_;
}

void FileStorage::validateField(const std::string& field, const std::string& fieldName) {
    for (char ch : field) {
        if (ch == kDelimiter || ch == '\n' || ch == '\r') {
            throw std::invalid_argument(
                fieldName + " cannot contain delimiter '|' or newline characters");
        }
    }
}

void FileStorage::saveUsers(const std::vector<User>& users) const {
    auto lines = buildUserLines(users);
    writeLinesViaTempFile(dataDirectory_ / "users.txt", lines);
}

void FileStorage::saveClients(const Bank& bank) const {
    auto lines = buildClientLines(bank);
    writeLinesViaTempFile(dataDirectory_ / "clients.txt", lines);
}

void FileStorage::saveTransactions(const Bank& bank) const {
    auto lines = buildTransactionLines(bank);
    writeLinesViaTempFile(dataDirectory_ / "transactions.txt", lines);
}

void FileStorage::saveLoginLogs(const std::vector<LoginLogEntry>& logs) const {
    auto lines = buildLoginLogLines(logs);
    writeLinesViaTempFile(dataDirectory_ / "login_logs.txt", lines);
}

void FileStorage::saveAll(const Bank& bank,
                          const std::vector<User>& users,
                          const std::vector<LoginLogEntry>& logs) const {
    // Build and validate all lines first so a bad field does not leave partial files saved.
    // Limitation: the four .txt files are NOT saved as one atomic multi-file transaction;
    // an I/O failure partway through can update earlier files without updating later ones.
    auto userLines = buildUserLines(users);
    auto clientLines = buildClientLines(bank);
    auto txLines = buildTransactionLines(bank);
    auto logLines = buildLoginLogLines(logs);

    writeLinesViaTempFile(dataDirectory_ / "users.txt", userLines);
    writeLinesViaTempFile(dataDirectory_ / "clients.txt", clientLines);
    writeLinesViaTempFile(dataDirectory_ / "transactions.txt", txLines);
    writeLinesViaTempFile(dataDirectory_ / "login_logs.txt", logLines);
}

void FileStorage::saveAll(const Bank& bank) const {
    saveAll(bank, bank.getAllUsers(), bank.getLoginLogs());
}

std::vector<User> FileStorage::loadUsers(std::size_t& skippedCorruptedLines) const {
    std::vector<User> users;
    std::filesystem::path path = dataDirectory_ / "users.txt";
    if (!std::filesystem::exists(path)) {
        return users;
    }

    std::ifstream in(path);
    if (!in.is_open()) {
        return users;
    }

    std::unordered_set<std::string> seenUsernames;
    std::string line;
    while (std::getline(in, line)) {
        line = stripTrailingCarriageReturn(std::move(line));
        if (InputValidator::trim(line).empty()) {
            continue;
        }

        try {
            auto fields = splitFields(line);
            if (fields.size() != 4) {
                throw std::invalid_argument("Expected 4 fields in users.txt");
            }
            UserRole role = User::stringToRole(fields[2]);
            User user(fields[0], fields[1], role, fields[3]);
            if (!seenUsernames.insert(user.getUsername()).second) {
                throw std::invalid_argument("Duplicate username in users.txt");
            }
            users.push_back(std::move(user));
        } catch (const std::exception&) {
            ++skippedCorruptedLines;
        }
    }

    return users;
}

std::size_t FileStorage::loadClients(Bank& bank, std::size_t& skippedCorruptedLines) const {
    std::filesystem::path path = dataDirectory_ / "clients.txt";
    if (!std::filesystem::exists(path)) {
        return 0;
    }

    std::ifstream in(path);
    if (!in.is_open()) {
        return 0;
    }

    std::size_t loaded = 0;
    std::string line;
    while (std::getline(in, line)) {
        line = stripTrailingCarriageReturn(std::move(line));
        if (InputValidator::trim(line).empty()) {
            continue;
        }

        try {
            auto fields = splitFields(line);
            if (fields.size() != 7) {
                throw std::invalid_argument("Expected 7 fields in clients.txt");
            }
            AccountType accountType = Bank::stringToAccountType(fields[5]);
            std::int64_t balancePaise = parseExactInt64(fields[6]);
            bank.addClient(fields[0], fields[1], fields[2], fields[3],
                           fields[4], accountType, balancePaise);
            ++loaded;
        } catch (const std::exception&) {
            ++skippedCorruptedLines;
        }
    }

    return loaded;
}

std::size_t FileStorage::loadTransactions(Bank& bank, std::size_t& skippedCorruptedLines) const {
    std::filesystem::path path = dataDirectory_ / "transactions.txt";
    if (!std::filesystem::exists(path)) {
        return 0;
    }

    std::ifstream in(path);
    if (!in.is_open()) {
        return 0;
    }

    std::size_t loaded = 0;
    std::unordered_set<std::string> seenTxIds;
    std::string line;
    while (std::getline(in, line)) {
        line = stripTrailingCarriageReturn(std::move(line));
        if (InputValidator::trim(line).empty()) {
            continue;
        }

        try {
            auto fields = splitFields(line);
            if (fields.size() != 7) {
                throw std::invalid_argument("Expected 7 fields in transactions.txt");
            }
            TransactionType type = Transaction::stringToType(fields[1]);
            std::int64_t amountPaise = parseExactInt64(fields[4]);
            std::int64_t balanceAfterPaise = parseExactInt64(fields[5]);

            Transaction tx(fields[0], type, fields[2], fields[3],
                           amountPaise, balanceAfterPaise, fields[6]);
            if (!seenTxIds.insert(tx.getTransactionId()).second) {
                throw std::invalid_argument("Duplicate transaction ID in transactions.txt");
            }
            bank.restoreTransaction(tx);
            ++loaded;
        } catch (const std::exception&) {
            ++skippedCorruptedLines;
        }
    }

    return loaded;
}

std::vector<LoginLogEntry> FileStorage::loadLoginLogs(std::size_t& skippedCorruptedLines) const {
    std::vector<LoginLogEntry> logs;
    std::filesystem::path path = dataDirectory_ / "login_logs.txt";
    if (!std::filesystem::exists(path)) {
        return logs;
    }

    std::ifstream in(path);
    if (!in.is_open()) {
        return logs;
    }

    std::string line;
    while (std::getline(in, line)) {
        line = stripTrailingCarriageReturn(std::move(line));
        if (InputValidator::trim(line).empty()) {
            continue;
        }

        try {
            auto fields = splitFields(line);
            if (fields.size() != 4) {
                throw std::invalid_argument("Expected 4 fields in login_logs.txt");
            }
            if (!InputValidator::isNonEmpty(fields[0]) ||
                !InputValidator::isNonEmpty(fields[1]) ||
                !InputValidator::isNonEmpty(fields[2])) {
                throw std::invalid_argument("Empty field in login_logs.txt");
            }

            bool success = false;
            std::string status = InputValidator::trim(fields[3]);
            if (status == "SUCCESS") {
                success = true;
            } else if (status == "FAILED") {
                success = false;
            } else {
                throw std::invalid_argument("Invalid login status in login_logs.txt");
            }

            logs.push_back(LoginLogEntry{
                InputValidator::trim(fields[0]),
                InputValidator::trim(fields[1]),
                InputValidator::trim(fields[2]),
                success
            });
        } catch (const std::exception&) {
            ++skippedCorruptedLines;
        }
    }

    return logs;
}

LoadReport FileStorage::loadAll(Bank& bank,
                                std::vector<User>& users,
                                std::vector<LoginLogEntry>& logs) const {
    bank.clear();
    users.clear();
    logs.clear();

    LoadReport report;
    users = loadUsers(report.skippedCorruptedLines);
    report.usersLoaded = users.size();
    report.clientsLoaded = loadClients(bank, report.skippedCorruptedLines);
    report.transactionsLoaded = loadTransactions(bank, report.skippedCorruptedLines);
    logs = loadLoginLogs(report.skippedCorruptedLines);
    report.loginLogsLoaded = logs.size();
    return report;
}

LoadReport FileStorage::loadAll(Bank& bank) const {
    std::vector<User> users;
    std::vector<LoginLogEntry> logs;
    LoadReport report = loadAll(bank, users, logs);

    for (const User& user : users) {
        bank.restoreUser(user);
    }
    for (const LoginLogEntry& entry : logs) {
        bank.restoreLoginLog(entry);
    }
    return report;
}

std::filesystem::path FileStorage::backupExistingFiles() const {
    std::time_t now = std::time(nullptr);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    char stamp[20];
    std::strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", &localTm);

    std::string baseName = std::string("backup_") + stamp;
    std::filesystem::path backupDir = dataDirectory_ / baseName;
    int suffix = 1;
    while (std::filesystem::exists(backupDir)) {
        backupDir = dataDirectory_ / (baseName + "_" + std::to_string(suffix++));
    }

    std::filesystem::create_directories(backupDir);

    const std::array<const char*, 4> fileNames = {
        "users.txt", "clients.txt", "transactions.txt", "login_logs.txt"
    };
    for (const char* name : fileNames) {
        std::filesystem::path src = dataDirectory_ / name;
        if (std::filesystem::exists(src)) {
            std::filesystem::copy_file(
                src, backupDir / name, std::filesystem::copy_options::overwrite_existing);
        }
    }

    return backupDir;
}

std::vector<std::string> FileStorage::buildUserLines(const std::vector<User>& users) const {
    std::vector<std::string> lines;
    lines.reserve(users.size());
    for (const User& user : users) {
        validateField(user.getUsername(), "Username");
        validateField(user.getPassword(), "Password");
        validateField(user.getLinkedClientId(), "Linked client ID");

        lines.push_back(
            user.getUsername() + kDelimiter +
            user.getPassword() + kDelimiter +
            User::roleToString(user.getRole()) + kDelimiter +
            user.getLinkedClientId());
    }
    return lines;
}

std::vector<std::string> FileStorage::buildClientLines(const Bank& bank) const {
    std::vector<const Client*> clients = bank.getAllClients();
    std::vector<std::string> lines;
    lines.reserve(clients.size());
    for (const Client* client : clients) {
        const Account* account = client->getAccount();
        validateField(client->getClientId(), "Client ID");
        validateField(client->getName(), "Client name");
        validateField(client->getPhone(), "Client phone");
        validateField(client->getEmail(), "Client email");
        validateField(account->getAccountNumber(), "Account number");

        lines.push_back(
            client->getClientId() + kDelimiter +
            client->getName() + kDelimiter +
            client->getPhone() + kDelimiter +
            client->getEmail() + kDelimiter +
            account->getAccountNumber() + kDelimiter +
            account->getAccountType() + kDelimiter +
            std::to_string(account->getBalancePaise()));
    }
    return lines;
}

std::vector<std::string> FileStorage::buildTransactionLines(const Bank& bank) const {
    const auto& transactions = bank.getTransactions();
    std::vector<std::string> lines;
    lines.reserve(transactions.size());
    for (const Transaction& tx : transactions) {
        validateField(tx.getTransactionId(), "Transaction ID");
        validateField(tx.getAccountNumber(), "Account number");
        validateField(tx.getRelatedAccountNumber(), "Related account number");
        validateField(tx.getTimestamp(), "Timestamp");

        lines.push_back(
            tx.getTransactionId() + kDelimiter +
            Transaction::typeToString(tx.getType()) + kDelimiter +
            tx.getAccountNumber() + kDelimiter +
            tx.getRelatedAccountNumber() + kDelimiter +
            std::to_string(tx.getAmountPaise()) + kDelimiter +
            std::to_string(tx.getBalanceAfterPaise()) + kDelimiter +
            tx.getTimestamp());
    }
    return lines;
}

std::vector<std::string> FileStorage::buildLoginLogLines(const std::vector<LoginLogEntry>& logs) const {
    std::vector<std::string> lines;
    lines.reserve(logs.size());
    for (const LoginLogEntry& entry : logs) {
        validateField(entry.timestamp, "Login log timestamp");
        validateField(entry.username, "Login log username");
        validateField(entry.role, "Login log role");

        lines.push_back(
            entry.timestamp + kDelimiter +
            entry.username + kDelimiter +
            entry.role + kDelimiter +
            (entry.success ? "SUCCESS" : "FAILED"));
    }
    return lines;
}

void FileStorage::writeLinesViaTempFile(const std::filesystem::path& targetPath,
                                        const std::vector<std::string>& lines) const {
    std::filesystem::create_directories(dataDirectory_);

    std::filesystem::path tempPath = targetPath;
    tempPath += ".tmp";

    {
        std::ofstream out(tempPath, std::ios::trunc);
        if (!out.is_open()) {
            throw std::runtime_error("Failed to open temporary file for writing: " +
                                     tempPath.string());
        }

        for (const std::string& line : lines) {
            out << line << '\n';
        }
        out.flush();
        if (!out.good()) {
            out.close();
            std::error_code ignored;
            std::filesystem::remove(tempPath, ignored);
            throw std::runtime_error("Failed while writing temporary file: " + tempPath.string());
        }
    }

    std::error_code renameErr;
    std::filesystem::rename(tempPath, targetPath, renameErr);
    if (renameErr) {
        std::error_code ignored;
        std::filesystem::remove(tempPath, ignored);
        throw std::runtime_error("Failed to replace target file '" + targetPath.string() +
                                 "': " + renameErr.message());
    }
}

std::vector<std::string> FileStorage::splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        std::size_t pos = line.find(kDelimiter, start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return fields;
}

std::int64_t FileStorage::parseExactInt64(const std::string& text) {
    std::string cleaned = InputValidator::trim(text);
    if (cleaned.empty()) {
        throw std::invalid_argument("Empty integer field");
    }
    std::size_t parsedChars = 0;
    long long value = std::stoll(cleaned, &parsedChars, 10);
    if (parsedChars != cleaned.size()) {
        throw std::invalid_argument("Unexpected characters in integer field: " + text);
    }
    return static_cast<std::int64_t>(value);
}

std::string FileStorage::stripTrailingCarriageReturn(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}
