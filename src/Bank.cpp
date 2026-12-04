#include "Bank.h"
#include "CurrentAccount.h"
#include "InputValidator.h"
#include "SavingsAccount.h"

#include <algorithm>
#include <cctype>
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
