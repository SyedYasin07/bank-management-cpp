#include "Bank.h"
#include "FileStorage.h"
#include "InputValidator.h"

#include <iostream>
#include <vector>

int main() {
    std::cout << "=== Bank Management System (Phase 4 FileStorage Demo) ===\n\n";

    Bank bank;
    bank.addClient("C001", "Alice Sharma", "9876543210", "alice@example.com",
                   "ACC1001", AccountType::Savings, InputValidator::parseRupeesToPaise("1000.00"));
    bank.addClient("C002", "Bob Verma", "9876543211", "bob@example.com",
                   "ACC1002", AccountType::Current, InputValidator::parseRupeesToPaise("500.00"));
    bank.transfer("ACC1001", "ACC1002", InputValidator::parseRupeesToPaise("250.00"));

    std::vector<User> users = {
        User("admin", "admin123", UserRole::Admin),
        User("alice", "alice123", UserRole::User, "C001")
    };
    std::vector<LoginLogEntry> logs = {
        {"2026-12-04 11:10:00", "admin", "Admin", true},
        {"2026-12-04 11:10:05", "alice", "User", true}
    };

    FileStorage storage("data");
    storage.saveAll(bank, users, logs);
    std::cout << "Saved state to data/*.txt via temporary files.\n";

    Bank reloadedBank;
    std::vector<User> reloadedUsers;
    std::vector<LoginLogEntry> reloadedLogs;
    LoadReport report = storage.loadAll(reloadedBank, reloadedUsers, reloadedLogs);

    std::cout << "Reloaded: " << report.usersLoaded << " users, "
              << report.clientsLoaded << " clients, "
              << report.transactionsLoaded << " transactions, "
              << report.loginLogsLoaded << " login logs ("
              << report.skippedCorruptedLines << " skipped).\n";
    std::cout << "Next transaction number restored to: TXN000"
              << reloadedBank.getNextTransactionNumber() << "\n";
    std::cout << "Total reloaded balance: "
              << InputValidator::formatPaise(reloadedBank.getTotalBalancePaise()) << "\n";

    return 0;
}
