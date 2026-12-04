#ifndef FILE_STORAGE_H
#define FILE_STORAGE_H

#include "Bank.h"
#include "User.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

struct LoadReport {
    std::size_t usersLoaded = 0;
    std::size_t clientsLoaded = 0;
    std::size_t transactionsLoaded = 0;
    std::size_t loginLogsLoaded = 0;
    std::size_t skippedCorruptedLines = 0;
};

class FileStorage {
public:
    static constexpr char kDelimiter = '|';

    explicit FileStorage(std::filesystem::path dataDirectory);

    const std::filesystem::path& getDataDirectory() const noexcept;

    void saveUsers(const std::vector<User>& users) const;
    void saveClients(const Bank& bank) const;
    void saveTransactions(const Bank& bank) const;
    void saveLoginLogs(const std::vector<LoginLogEntry>& logs) const;

    // Note: Each of the four .txt files is replaced individually via its own .tmp file;
    // the four files are NOT saved together as a single atomic multi-file transaction.
    void saveAll(const Bank& bank,
                 const std::vector<User>& users,
                 const std::vector<LoginLogEntry>& logs) const;
    void saveAll(const Bank& bank) const;

    std::vector<User> loadUsers(std::size_t& skippedCorruptedLines) const;
    std::size_t loadClients(Bank& bank, std::size_t& skippedCorruptedLines) const;
    std::size_t loadTransactions(Bank& bank, std::size_t& skippedCorruptedLines) const;
    std::vector<LoginLogEntry> loadLoginLogs(std::size_t& skippedCorruptedLines) const;

    LoadReport loadAll(Bank& bank,
                       std::vector<User>& users,
                       std::vector<LoginLogEntry>& logs) const;
    LoadReport loadAll(Bank& bank) const;

    // Copies any existing .txt data files into a timestamped backup folder before overwriting.
    std::filesystem::path backupExistingFiles() const;

    static void validateField(const std::string& field, const std::string& fieldName);

private:
    std::filesystem::path dataDirectory_;

    std::vector<std::string> buildUserLines(const std::vector<User>& users) const;
    std::vector<std::string> buildClientLines(const Bank& bank) const;
    std::vector<std::string> buildTransactionLines(const Bank& bank) const;
    std::vector<std::string> buildLoginLogLines(const std::vector<LoginLogEntry>& logs) const;

    void writeLinesViaTempFile(const std::filesystem::path& targetPath,
                               const std::vector<std::string>& lines) const;

    static std::vector<std::string> splitFields(const std::string& line);
    static std::int64_t parseExactInt64(const std::string& text);
    static std::string stripTrailingCarriageReturn(std::string line);
};

#endif // FILE_STORAGE_H
