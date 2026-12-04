#include "Bank.h"
#include "CurrentAccount.h"
#include "InputValidator.h"
#include "SavingsAccount.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

std::string toLowerCopy(const std::string& text) {
    std::string result = text;
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

bool containsCaseInsensitive(const std::string& text, const std::string& lowerQuery) {
    return toLowerCopy(text).find(lowerQuery) != std::string::npos;
}

} // namespace

void Bank::addClient(const std::string& clientId,
                     const std::string& name,
                     const std::string& phone,
                     const std::string& email,
                     const std::string& accountNumber,
                     AccountType accountType,
                     std::int64_t initialBalancePaise) {
    std::string cleanClientId = InputValidator::trim(clientId);
    std::string cleanAccNum = InputValidator::trim(accountNumber);

    if (cleanClientId.empty()) {
        throw std::invalid_argument("Client ID cannot be empty");
    }
    if (cleanAccNum.empty()) {
        throw std::invalid_argument("Account number cannot be empty");
    }
    if (clientsById_.find(cleanClientId) != clientsById_.end()) {
        throw std::invalid_argument("Duplicate client ID: " + cleanClientId);
    }
    if (accountToClientId_.find(cleanAccNum) != accountToClientId_.end()) {
        throw std::invalid_argument("Duplicate account number: " + cleanAccNum);
    }

    std::unique_ptr<Account> account;
    if (accountType == AccountType::Savings) {
        account = std::make_unique<SavingsAccount>(cleanAccNum, initialBalancePaise);
    } else {
        account = std::make_unique<CurrentAccount>(cleanAccNum, initialBalancePaise);
    }

    auto client = std::make_unique<Client>(
        cleanClientId, name, phone, email, std::move(account));

    clientsById_.emplace(cleanClientId, std::move(client));
    accountToClientId_.emplace(cleanAccNum, cleanClientId);
}

const Client* Bank::findClientById(const std::string& clientId) const {
    std::string cleanId = InputValidator::trim(clientId);
    auto it = clientsById_.find(cleanId);
    if (it == clientsById_.end()) {
        return nullptr;
    }
    return it->second.get();
}

const Client* Bank::findClientByAccountNumber(const std::string& accountNumber) const {
    std::string cleanAccNum = InputValidator::trim(accountNumber);
    auto indexIt = accountToClientId_.find(cleanAccNum);
    if (indexIt == accountToClientId_.end()) {
        return nullptr;
    }
    return findClientById(indexIt->second);
}

std::vector<const Client*> Bank::getAllClients() const {
    std::vector<const Client*> result;
    result.reserve(clientsById_.size());
    for (const auto& entry : clientsById_) {
        result.push_back(entry.second.get());
    }
    std::sort(result.begin(), result.end(), [](const Client* a, const Client* b) {
        return a->getClientId() < b->getClientId();
    });
    return result;
}

std::vector<const Client*> Bank::searchClients(const std::string& query) const {
    std::string cleanQuery = InputValidator::trim(query);
    if (cleanQuery.empty()) {
        return {};
    }

    std::string lowerQuery = toLowerCopy(cleanQuery);
    std::vector<const Client*> matches;
    for (const auto& entry : clientsById_) {
        const Client* client = entry.second.get();
        if (containsCaseInsensitive(client->getClientId(), lowerQuery) ||
            containsCaseInsensitive(client->getName(), lowerQuery) ||
            containsCaseInsensitive(client->getAccount()->getAccountNumber(), lowerQuery)) {
            matches.push_back(client);
        }
    }

    std::sort(matches.begin(), matches.end(), [](const Client* a, const Client* b) {
        return a->getClientId() < b->getClientId();
    });
    return matches;
}

void Bank::updateClient(const std::string& clientId,
                        const std::string& newName,
                        const std::string& newPhone,
                        const std::string& newEmail) {
    std::string cleanId = InputValidator::trim(clientId);
    auto it = clientsById_.find(cleanId);
    if (it == clientsById_.end()) {
        throw std::out_of_range("Client not found: " + cleanId);
    }

    if (!InputValidator::isNonEmpty(newName)) {
        throw std::invalid_argument("Client name cannot be empty");
    }
    if (!InputValidator::isValidPhone(newPhone)) {
        throw std::invalid_argument("Invalid phone number");
    }
    if (!InputValidator::isValidEmail(newEmail)) {
        throw std::invalid_argument("Invalid email address");
    }

    it->second->setName(newName);
    it->second->setPhone(newPhone);
    it->second->setEmail(newEmail);
}

void Bank::deleteClient(const std::string& clientId) {
    std::string cleanId = InputValidator::trim(clientId);
    auto it = clientsById_.find(cleanId);
    if (it == clientsById_.end()) {
        throw std::out_of_range("Client not found: " + cleanId);
    }

    std::string accNum = it->second->getAccount()->getAccountNumber();
    accountToClientId_.erase(accNum);
    clientsById_.erase(it);

    for (auto userIt = usersByUsername_.begin(); userIt != usersByUsername_.end();) {
        if (userIt->second.getRole() == UserRole::User &&
            userIt->second.getLinkedClientId() == cleanId) {
            userIt = usersByUsername_.erase(userIt);
        } else {
            ++userIt;
        }
    }
}

std::size_t Bank::getClientCount() const noexcept {
    return clientsById_.size();
}

std::int64_t Bank::getTotalBalancePaise() const noexcept {
    std::int64_t total = 0;
    for (const auto& entry : clientsById_) {
        total += entry.second->getAccount()->getBalancePaise();
    }
    return total;
}

void Bank::deposit(const std::string& accountNumber, std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw std::invalid_argument("Deposit amount must be positive");
    }

    Client* client = getMutableClientByAccountOrThrow(accountNumber);
    Account* account = client->getAccount();
    account->deposit(amountPaise);

    transactions_.emplace_back(formatTransactionId(nextTransactionNumber_),
                               TransactionType::Deposit,
                               account->getAccountNumber(),
                               "-",
                               amountPaise,
                               account->getBalancePaise(),
                               currentTimestamp());
    ++nextTransactionNumber_;
}

void Bank::withdraw(const std::string& accountNumber, std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw std::invalid_argument("Withdrawal amount must be positive");
    }

    Client* client = getMutableClientByAccountOrThrow(accountNumber);
    Account* account = client->getAccount();
    account->withdraw(amountPaise);

    transactions_.emplace_back(formatTransactionId(nextTransactionNumber_),
                               TransactionType::Withdraw,
                               account->getAccountNumber(),
                               "-",
                               amountPaise,
                               account->getBalancePaise(),
                               currentTimestamp());
    ++nextTransactionNumber_;
}

void Bank::transfer(const std::string& fromAccountNumber,
                    const std::string& toAccountNumber,
                    std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw std::invalid_argument("Transfer amount must be positive");
    }

    std::string cleanFrom = InputValidator::trim(fromAccountNumber);
    std::string cleanTo = InputValidator::trim(toAccountNumber);

    if (cleanFrom == cleanTo) {
        throw std::invalid_argument("Cannot transfer to the same account");
    }

    // Validate both accounts exist before modifying either balance.
    Client* fromClient = getMutableClientByAccountOrThrow(cleanFrom);
    Client* toClient = getMutableClientByAccountOrThrow(cleanTo);

    Account* fromAcc = fromClient->getAccount();
    Account* toAcc = toClient->getAccount();

    // Prevent destination overflow so deposit() cannot fail after withdraw().
    if (toAcc->getBalancePaise() > std::numeric_limits<std::int64_t>::max() - amountPaise) {
        throw std::overflow_error("Destination account balance overflow");
    }

    // Pre-reserve history slots and build metadata before mutating balances.
    // Limitation: only an extreme out-of-memory std::bad_alloc copying strings inside
    // Transaction::Transaction() could fail after deposit().
    transactions_.reserve(transactions_.size() + 2);
    std::string timestamp = currentTimestamp();
    std::string txOutId = formatTransactionId(nextTransactionNumber_);
    std::string txInId = formatTransactionId(nextTransactionNumber_ + 1);

    // Withdraw first; if this throws InsufficientBalanceException, nothing changes.
    fromAcc->withdraw(amountPaise);
    toAcc->deposit(amountPaise);

    transactions_.emplace_back(std::move(txOutId),
                               TransactionType::TransferOut,
                               fromAcc->getAccountNumber(),
                               toAcc->getAccountNumber(),
                               amountPaise,
                               fromAcc->getBalancePaise(),
                               timestamp);
    transactions_.emplace_back(std::move(txInId),
                               TransactionType::TransferIn,
                               toAcc->getAccountNumber(),
                               fromAcc->getAccountNumber(),
                               amountPaise,
                               toAcc->getBalancePaise(),
                               std::move(timestamp));
    nextTransactionNumber_ += 2;
}

const std::vector<Transaction>& Bank::getTransactions() const noexcept {
    return transactions_;
}

std::vector<Transaction> Bank::getTransactionsForAccount(const std::string& accountNumber) const {
    std::string cleanAcc = InputValidator::trim(accountNumber);
    std::vector<Transaction> result;
    for (const Transaction& tx : transactions_) {
        if (tx.getAccountNumber() == cleanAcc) {
            result.push_back(tx);
        }
    }
    return result;
}

void Bank::addUser(const User& user) {
    if (usersByUsername_.find(user.getUsername()) != usersByUsername_.end()) {
        throw std::invalid_argument("Duplicate username: " + user.getUsername());
    }
    if (user.getRole() == UserRole::User &&
        findClientById(user.getLinkedClientId()) == nullptr) {
        throw std::out_of_range("Linked client not found: " + user.getLinkedClientId());
    }
    usersByUsername_.emplace(user.getUsername(), user);
}

const User* Bank::findUserByUsername(const std::string& username) const {
    std::string cleanName = InputValidator::trim(username);
    auto it = usersByUsername_.find(cleanName);
    if (it == usersByUsername_.end()) {
        return nullptr;
    }
    return &it->second;
}

std::vector<User> Bank::getAllUsers() const {
    std::vector<User> result;
    result.reserve(usersByUsername_.size());
    for (const auto& entry : usersByUsername_) {
        result.push_back(entry.second);
    }
    std::sort(result.begin(), result.end(), [](const User& a, const User& b) {
        return a.getUsername() < b.getUsername();
    });
    return result;
}

const User* Bank::authenticate(const std::string& username, const std::string& password) {
    std::string cleanName = InputValidator::trim(username);
    auto it = usersByUsername_.find(cleanName);
    if (it == usersByUsername_.end()) {
        loginLogs_.push_back(LoginLogEntry{
            currentTimestamp(),
            cleanName.empty() ? "(empty)" : cleanName,
            "-",
            false
        });
        return nullptr;
    }

    bool ok = it->second.verifyPassword(password);
    loginLogs_.push_back(LoginLogEntry{
        currentTimestamp(),
        it->second.getUsername(),
        User::roleToString(it->second.getRole()),
        ok
    });
    return ok ? &it->second : nullptr;
}

bool Bank::ensureDefaultAdmin() {
    if (!usersByUsername_.empty()) {
        return false;
    }
    usersByUsername_.emplace("admin", User("admin", "admin123", UserRole::Admin));
    return true;
}

bool Bank::canAccessAccount(const User& user, const std::string& accountNumber) const {
    if (user.getRole() == UserRole::Admin) {
        return true;
    }
    const Client* client = getClientForUser(user);
    if (client == nullptr) {
        return false;
    }
    return client->getAccount()->getAccountNumber() == InputValidator::trim(accountNumber);
}

const Client* Bank::getClientForUser(const User& user) const {
    if (user.getRole() != UserRole::User) {
        return nullptr;
    }
    return findClientById(user.getLinkedClientId());
}

const std::vector<LoginLogEntry>& Bank::getLoginLogs() const noexcept {
    return loginLogs_;
}

void Bank::clear() noexcept {
    clientsById_.clear();
    accountToClientId_.clear();
    transactions_.clear();
    usersByUsername_.clear();
    loginLogs_.clear();
    nextTransactionNumber_ = 1;
}

void Bank::restoreTransaction(const Transaction& tx) {
    transactions_.push_back(tx);
    std::size_t parsedNum = parseTransactionNumber(tx.getTransactionId());
    if (parsedNum >= nextTransactionNumber_) {
        nextTransactionNumber_ = parsedNum + 1;
    }
}

void Bank::restoreUser(const User& user) {
    usersByUsername_.emplace(user.getUsername(), user);
}

void Bank::restoreLoginLog(const LoginLogEntry& entry) {
    loginLogs_.push_back(entry);
}

std::size_t Bank::getNextTransactionNumber() const noexcept {
    return nextTransactionNumber_;
}

std::string Bank::accountTypeToString(AccountType type) {
    return (type == AccountType::Savings) ? "Savings" : "Current";
}

AccountType Bank::stringToAccountType(const std::string& text) {
    std::string cleaned = InputValidator::trim(text);
    if (cleaned == "Savings") {
        return AccountType::Savings;
    }
    if (cleaned == "Current") {
        return AccountType::Current;
    }
    throw std::invalid_argument("Unknown account type: " + text);
}

Client* Bank::getMutableClientByAccountOrThrow(const std::string& accountNumber) {
    std::string cleanAccNum = InputValidator::trim(accountNumber);
    auto indexIt = accountToClientId_.find(cleanAccNum);
    if (indexIt == accountToClientId_.end()) {
        throw std::out_of_range("Account not found: " + cleanAccNum);
    }

    auto clientIt = clientsById_.find(indexIt->second);
    if (clientIt == clientsById_.end()) {
        throw std::out_of_range("Client not found for account: " + cleanAccNum);
    }
    return clientIt->second.get();
}

std::size_t Bank::parseTransactionNumber(const std::string& transactionId) {
    if (transactionId.size() <= 3 || transactionId.compare(0, 3, "TXN") != 0) {
        return 0;
    }
    for (std::size_t i = 3; i < transactionId.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(transactionId[i]))) {
            return 0;
        }
    }
    try {
        return static_cast<std::size_t>(std::stoull(transactionId.substr(3)));
    } catch (const std::exception&) {
        return 0;
    }
}

std::string Bank::formatTransactionId(std::size_t number) {
    std::ostringstream oss;
    oss << "TXN" << std::setw(4) << std::setfill('0') << number;
    return oss.str();
}

std::string Bank::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    char buffer[20];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &localTm);
    return std::string(buffer);
}
