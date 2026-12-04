#ifndef BANK_H
#define BANK_H

#include "Client.h"
#include "Transaction.h"
#include "User.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

enum class AccountType {
    Savings,
    Current
};

class Bank {
public:
    void addClient(const std::string& clientId,
                   const std::string& name,
                   const std::string& phone,
                   const std::string& email,
                   const std::string& accountNumber,
                   AccountType accountType,
                   std::int64_t initialBalancePaise);

    const Client* findClientById(const std::string& clientId) const;
    const Client* findClientByAccountNumber(const std::string& accountNumber) const;

    std::vector<const Client*> getAllClients() const;
    std::vector<const Client*> searchClients(const std::string& query) const;

    void updateClient(const std::string& clientId,
                      const std::string& newName,
                      const std::string& newPhone,
                      const std::string& newEmail);

    void deleteClient(const std::string& clientId);

    std::size_t getClientCount() const noexcept;
    std::int64_t getTotalBalancePaise() const noexcept;

    void deposit(const std::string& accountNumber, std::int64_t amountPaise);
    void withdraw(const std::string& accountNumber, std::int64_t amountPaise);
    void transfer(const std::string& fromAccountNumber,
                  const std::string& toAccountNumber,
                  std::int64_t amountPaise);

    const std::vector<Transaction>& getTransactions() const noexcept;
    std::vector<Transaction> getTransactionsForAccount(const std::string& accountNumber) const;

    // User, authentication, authorization, and login log management
    void addUser(const User& user);
    const User* findUserByUsername(const std::string& username) const;
    std::vector<User> getAllUsers() const;
    const User* authenticate(const std::string& username, const std::string& password);
    bool ensureDefaultAdmin();

    bool canAccessAccount(const User& user, const std::string& accountNumber) const;
    const Client* getClientForUser(const User& user) const;
    const std::vector<LoginLogEntry>& getLoginLogs() const noexcept;

    void clear() noexcept;
    void restoreTransaction(const Transaction& tx);
    void restoreUser(const User& user);
    void restoreLoginLog(const LoginLogEntry& entry);
    std::size_t getNextTransactionNumber() const noexcept;

    static std::string accountTypeToString(AccountType type);
    static AccountType stringToAccountType(const std::string& text);
    static std::string currentTimestamp();

private:
    std::unordered_map<std::string, std::unique_ptr<Client>> clientsById_;
    std::unordered_map<std::string, std::string> accountToClientId_;
    std::vector<Transaction> transactions_;
    std::unordered_map<std::string, User> usersByUsername_;
    std::vector<LoginLogEntry> loginLogs_;
    std::size_t nextTransactionNumber_ = 1;

    Client* getMutableClientByAccountOrThrow(const std::string& accountNumber);
    static std::size_t parseTransactionNumber(const std::string& transactionId);
    static std::string formatTransactionId(std::size_t number);
};

#endif // BANK_H
