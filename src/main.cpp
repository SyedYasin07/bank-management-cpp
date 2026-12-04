#include "Client.h"
#include "CurrentAccount.h"
#include "Exceptions.h"
#include "InputValidator.h"
#include "SavingsAccount.h"
#include "Transaction.h"
#include "User.h"

#include <iostream>
#include <memory>

int main() {
    std::cout << "=== Bank Management System (Phase 1 Smoke Demo) ===\n\n";

    auto savings = std::make_unique<SavingsAccount>(
        "ACC1001", InputValidator::parseRupeesToPaise("1000.00"));
    Client alice("C001", "Alice Sharma", "9876543210", "alice@example.com", std::move(savings));

    auto current = std::make_unique<CurrentAccount>(
        "ACC1002", InputValidator::parseRupeesToPaise("500.00"));
    Client bob("C002", "Bob Verma", "9876543211", "bob@example.com", std::move(current));

    std::cout << alice.getName() << " (" << alice.getAccount()->getAccountType() << ") "
              << "Balance: " << InputValidator::formatPaise(alice.getAccount()->getBalancePaise())
              << "\n";
    std::cout << bob.getName() << " (" << bob.getAccount()->getAccountType() << ") "
              << "Balance: " << InputValidator::formatPaise(bob.getAccount()->getBalancePaise())
              << "\n\n";

    alice.getAccount()->deposit(InputValidator::parseRupeesToPaise("250.50"));
    std::cout << "After Rs. 250.50 deposit, Alice: "
              << InputValidator::formatPaise(alice.getAccount()->getBalancePaise()) << "\n";

    bob.getAccount()->withdraw(InputValidator::parseRupeesToPaise("900.00"));
    std::cout << "After Rs. 900.00 overdraft withdrawal, Bob: "
              << InputValidator::formatPaise(bob.getAccount()->getBalancePaise()) << "\n";

    try {
        alice.getAccount()->withdraw(InputValidator::parseRupeesToPaise("800.00"));
    } catch (const InsufficientBalanceException& ex) {
        std::cout << "Caught expected exception: " << ex.what() << "\n";
    }

    User admin("admin", "admin123", UserRole::Admin);
    Transaction tx("TXN001",
                   TransactionType::Deposit,
                   alice.getAccount()->getAccountNumber(),
                   "-",
                   25050,
                   alice.getAccount()->getBalancePaise(),
                   "2026-12-04 10:55:00");
    std::cout << "\nAdmin user: " << admin.getUsername() << " ("
              << User::roleToString(admin.getRole()) << ")\n";
    std::cout << "Sample TX: " << tx.getTransactionId() << " | "
              << Transaction::typeToString(tx.getType()) << " | "
              << InputValidator::formatPaise(tx.getAmountPaise()) << "\n";

    return 0;
}
