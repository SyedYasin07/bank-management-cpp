#include "Bank.h"
#include "Exceptions.h"
#include "InputValidator.h"

#include <iostream>

int main() {
    std::cout << "=== Bank Management System (Phase 3 Transactions Demo) ===\n\n";

    Bank bank;
    bank.addClient("C001", "Alice Sharma", "9876543210", "alice@example.com",
                   "ACC1001", AccountType::Savings, InputValidator::parseRupeesToPaise("1000.00"));
    bank.addClient("C002", "Bob Verma", "9876543211", "bob@example.com",
                   "ACC1002", AccountType::Current, InputValidator::parseRupeesToPaise("500.00"));

    bank.deposit("ACC1001", InputValidator::parseRupeesToPaise("500.00"));
    bank.withdraw("ACC1002", InputValidator::parseRupeesToPaise("700.00"));
    bank.transfer("ACC1001", "ACC1002", InputValidator::parseRupeesToPaise("300.00"));

    try {
        bank.transfer("ACC1001", "ACC1002", InputValidator::parseRupeesToPaise("900.00"));
    } catch (const InsufficientBalanceException& ex) {
        std::cout << "Blocked failed transfer: " << ex.what() << "\n\n";
    }

    std::cout << "Final Balances:\n";
    for (const Client* client : bank.getAllClients()) {
        std::cout << "  " << client->getName() << " (" << client->getAccount()->getAccountNumber()
                  << "): " << InputValidator::formatPaise(client->getAccount()->getBalancePaise())
                  << "\n";
    }
    std::cout << "Total Bank Balance: "
              << InputValidator::formatPaise(bank.getTotalBalancePaise()) << "\n\n";

    std::cout << "Transaction History (" << bank.getTransactions().size() << " entries):\n";
    for (const Transaction& tx : bank.getTransactions()) {
        std::cout << "  " << tx.getTransactionId()
                  << " | " << Transaction::typeToString(tx.getType())
                  << " | " << tx.getAccountNumber()
                  << " -> " << tx.getRelatedAccountNumber()
                  << " | " << InputValidator::formatPaise(tx.getAmountPaise())
                  << " | Bal: " << InputValidator::formatPaise(tx.getBalanceAfterPaise())
                  << " | " << tx.getTimestamp() << "\n";
    }

    return 0;
}
