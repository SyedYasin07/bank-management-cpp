#ifndef BANK_H
#define BANK_H

#include "Client.h"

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

private:
    std::unordered_map<std::string, std::unique_ptr<Client>> clientsById_;
    std::unordered_map<std::string, std::string> accountToClientId_;
};

#endif // BANK_H
