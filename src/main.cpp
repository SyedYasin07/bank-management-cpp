#include "Bank.h"
#include "InputValidator.h"

#include <iostream>

namespace {

void printClients(const std::vector<const Client*>& clients) {
    for (const Client* client : clients) {
        const Account* acc = client->getAccount();
        std::cout << "  " << client->getClientId()
                  << " | " << client->getName()
                  << " | " << acc->getAccountNumber()
                  << " (" << acc->getAccountType() << ")"
                  << " | " << InputValidator::formatPaise(acc->getBalancePaise()) << "\n";
    }
}

} // namespace

int main() {
    std::cout << "=== Bank Management System (Phase 2 Client Management Demo) ===\n\n";

    Bank bank;
    bank.addClient("C001", "Alice Sharma", "9876543210", "alice@example.com",
                   "ACC1001", AccountType::Savings, InputValidator::parseRupeesToPaise("1000.00"));
    bank.addClient("C002", "Bob Verma", "9876543211", "bob@example.com",
                   "ACC1002", AccountType::Current, InputValidator::parseRupeesToPaise("500.00"));
    bank.addClient("C003", "Charlie Rao", "9876543212", "charlie@example.com",
                   "ACC1003", AccountType::Savings, InputValidator::parseRupeesToPaise("2500.50"));

    std::cout << "All clients (" << bank.getClientCount() << "):\n";
    printClients(bank.getAllClients());
    std::cout << "Total balance: " << InputValidator::formatPaise(bank.getTotalBalancePaise()) << "\n\n";

    bank.updateClient("C002", "Bob V. Kumar", "9998887776", "bob.kumar@example.com");
    std::cout << "Search for 'kumar':\n";
    printClients(bank.searchClients("kumar"));

    bank.deleteClient("C001");
    std::cout << "\nAfter deleting C001, remaining clients (" << bank.getClientCount() << "):\n";
    printClients(bank.getAllClients());
    std::cout << "New total balance: " << InputValidator::formatPaise(bank.getTotalBalancePaise()) << "\n";

    return 0;
}
