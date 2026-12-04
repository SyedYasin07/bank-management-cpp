#include "ConsoleMenu.h"
#include "Exceptions.h"
#include "InputValidator.h"

#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

bool readLine(std::istream& in, std::ostream& out, const std::string& prompt, std::string& value) {
    out << prompt;
    if (!std::getline(in, value)) {
        return false;
    }
    if (!value.empty() && value.back() == '\r') {
        value.pop_back();
    }
    value = InputValidator::trim(value);
    return true;
}

void printClientRow(std::ostream& out, const Client* client) {
    const Account* acc = client->getAccount();
    out << "  " << client->getClientId()
        << " | " << client->getName()
        << " | " << client->getPhone()
        << " | " << client->getEmail()
        << " | " << acc->getAccountNumber()
        << " (" << acc->getAccountType() << ")"
        << " | " << InputValidator::formatPaise(acc->getBalancePaise()) << "\n";
}

void printTransactions(std::ostream& out, const std::vector<Transaction>& txs) {
    if (txs.empty()) {
        out << "  No transactions found.\n";
        return;
    }
    for (const Transaction& tx : txs) {
        out << "  " << tx.getTransactionId()
            << " | " << Transaction::typeToString(tx.getType())
            << " | " << tx.getAccountNumber()
            << " -> " << tx.getRelatedAccountNumber()
            << " | " << InputValidator::formatPaise(tx.getAmountPaise())
            << " | Bal: " << InputValidator::formatPaise(tx.getBalanceAfterPaise())
            << " | " << tx.getTimestamp() << "\n";
    }
}

void printLoginLogs(std::ostream& out, const std::vector<LoginLogEntry>& logs) {
    if (logs.empty()) {
        out << "  No login logs recorded.\n";
        return;
    }
    for (const LoginLogEntry& entry : logs) {
        out << "  " << entry.timestamp
            << " | " << entry.username
            << " | " << entry.role
            << " | " << (entry.success ? "SUCCESS" : "FAILED") << "\n";
    }
}

bool handleAdminAddClient(Bank& bank,
                          const FileStorage& storage,
                          std::istream& in,
                          std::ostream& out) {
    std::string clientId, name, phone, email, accNum, typeText, amountText, username, password;
    if (!readLine(in, out, "Client ID: ", clientId) ||
        !readLine(in, out, "Full Name: ", name) ||
        !readLine(in, out, "Phone (10-15 digits): ", phone) ||
        !readLine(in, out, "Email: ", email) ||
        !readLine(in, out, "Account Number: ", accNum) ||
        !readLine(in, out, "Account Type (Savings/Current): ", typeText) ||
        !readLine(in, out, "Initial Balance (Rs.): ", amountText) ||
        !readLine(in, out, "Login Username for Client: ", username) ||
        !readLine(in, out, "Login Dummy Password for Client: ", password)) {
        return false;
    }

    try {
        FileStorage::validateField(clientId, "Client ID");
        FileStorage::validateField(name, "Name");
        FileStorage::validateField(phone, "Phone");
        FileStorage::validateField(email, "Email");
        FileStorage::validateField(accNum, "Account Number");
        FileStorage::validateField(username, "Username");
        FileStorage::validateField(password, "Password");

        if (!InputValidator::isNonEmpty(username)) {
            throw std::invalid_argument("Username cannot be empty");
        }
        if (!InputValidator::isNonEmpty(password)) {
            throw std::invalid_argument("Password cannot be empty");
        }
        if (bank.findUserByUsername(username) != nullptr) {
            throw std::invalid_argument("Username already exists: " + username);
        }

        AccountType accType = Bank::stringToAccountType(typeText);
        std::int64_t initialPaise = InputValidator::parseRupeesToPaise(amountText);

        bank.addClient(clientId, name, phone, email, accNum, accType, initialPaise);
        try {
            bank.addUser(User(username, password, UserRole::User, clientId));
        } catch (...) {
            bank.deleteClient(clientId);
            throw;
        }

        storage.saveAll(bank);
        out << "Client and User login added and saved.\n";
    } catch (const std::exception& ex) {
        out << "Error: " << ex.what() << "\n";
    }
    return true;
}

bool handleAdminUpdateClient(Bank& bank,
                             const FileStorage& storage,
                             std::istream& in,
                             std::ostream& out) {
    std::string clientId, newName, newPhone, newEmail;
    if (!readLine(in, out, "Client ID to update: ", clientId) ||
        !readLine(in, out, "New Name: ", newName) ||
        !readLine(in, out, "New Phone: ", newPhone) ||
        !readLine(in, out, "New Email: ", newEmail)) {
        return false;
    }

    try {
        FileStorage::validateField(newName, "Name");
        FileStorage::validateField(newPhone, "Phone");
        FileStorage::validateField(newEmail, "Email");

        bank.updateClient(clientId, newName, newPhone, newEmail);
        storage.saveAll(bank);
        out << "Client updated and saved.\n";
    } catch (const std::exception& ex) {
        out << "Error: " << ex.what() << "\n";
    }
    return true;
}

bool handleAdminDeleteClient(Bank& bank,
                             const FileStorage& storage,
                             std::istream& in,
                             std::ostream& out) {
    std::string clientId;
    if (!readLine(in, out, "Client ID to delete: ", clientId)) {
        return false;
    }

    try {
        bank.deleteClient(clientId);
        storage.saveAll(bank);
        out << "Client deleted and saved.\n";
    } catch (const std::exception& ex) {
        out << "Error: " << ex.what() << "\n";
    }
    return true;
}

bool handleDeposit(Bank& bank,
                   const FileStorage& storage,
                   const std::string& accountNumber,
                   std::istream& in,
                   std::ostream& out) {
    std::string amountText;
    if (!readLine(in, out, "Amount to deposit (Rs.): ", amountText)) {
        return false;
    }

    try {
        std::int64_t amountPaise = InputValidator::parseRupeesToPaise(amountText);
        bank.deposit(accountNumber, amountPaise);
        storage.saveAll(bank);
        const Client* client = bank.findClientByAccountNumber(accountNumber);
        out << "Deposit successful. New balance: "
            << InputValidator::formatPaise(client->getAccount()->getBalancePaise()) << "\n";
    } catch (const std::exception& ex) {
        out << "Error: " << ex.what() << "\n";
    }
    return true;
}

bool handleWithdraw(Bank& bank,
                    const FileStorage& storage,
                    const std::string& accountNumber,
                    std::istream& in,
                    std::ostream& out) {
    std::string amountText;
    if (!readLine(in, out, "Amount to withdraw (Rs.): ", amountText)) {
        return false;
    }

    try {
        std::int64_t amountPaise = InputValidator::parseRupeesToPaise(amountText);
        bank.withdraw(accountNumber, amountPaise);
        storage.saveAll(bank);
        const Client* client = bank.findClientByAccountNumber(accountNumber);
        out << "Withdrawal successful. New balance: "
            << InputValidator::formatPaise(client->getAccount()->getBalancePaise()) << "\n";
    } catch (const InsufficientBalanceException& ex) {
        out << "Error: " << ex.what() << "\n";
    } catch (const std::exception& ex) {
        out << "Error: " << ex.what() << "\n";
    }
    return true;
}

bool handleTransfer(Bank& bank,
                    const FileStorage& storage,
                    const std::string& fromAccountNumber,
                    std::istream& in,
                    std::ostream& out) {
    std::string toAccountNumber, amountText;
    if (!readLine(in, out, "Destination Account Number: ", toAccountNumber) ||
        !readLine(in, out, "Amount to transfer (Rs.): ", amountText)) {
        return false;
    }

    try {
        std::int64_t amountPaise = InputValidator::parseRupeesToPaise(amountText);
        bank.transfer(fromAccountNumber, toAccountNumber, amountPaise);
        storage.saveAll(bank);
        const Client* fromClient = bank.findClientByAccountNumber(fromAccountNumber);
        out << "Transfer successful. Your new balance: "
            << InputValidator::formatPaise(fromClient->getAccount()->getBalancePaise()) << "\n";
    } catch (const InsufficientBalanceException& ex) {
        out << "Error: " << ex.what() << "\n";
    } catch (const std::exception& ex) {
        out << "Error: " << ex.what() << "\n";
    }
    return true;
}

bool runAdminMenu(Bank& bank,
                  const FileStorage& storage,
                  const std::string& username,
                  std::istream& in,
                  std::ostream& out) {
    while (true) {
        out << "\n--- Admin Menu (" << username << ") ---\n"
            << "1. Add Client\n"
            << "2. View All Clients\n"
            << "3. Search Clients\n"
            << "4. Update Client\n"
            << "5. Delete Client\n"
            << "6. Deposit\n"
            << "7. Withdraw\n"
            << "8. Transfer\n"
            << "9. View All Transactions\n"
            << "10. View Account Transactions\n"
            << "11. View Total Bank Balance\n"
            << "12. View Login Logs\n"
            << "0. Logout\n";

        std::string choice;
        if (!readLine(in, out, "Choose option: ", choice)) {
            return false;
        }

        if (choice == "0") {
            out << "Logged out.\n";
            return true;
        } else if (choice == "1") {
            if (!handleAdminAddClient(bank, storage, in, out)) return false;
        } else if (choice == "2") {
            auto clients = bank.getAllClients();
            if (clients.empty()) {
                out << "  No clients found.\n";
            } else {
                for (const Client* c : clients) {
                    printClientRow(out, c);
                }
            }
        } else if (choice == "3") {
            std::string query;
            if (!readLine(in, out, "Search query (ID, name, or account): ", query)) return false;
            auto matches = bank.searchClients(query);
            if (matches.empty()) {
                out << "  No matching clients.\n";
            } else {
                for (const Client* c : matches) {
                    printClientRow(out, c);
                }
            }
        } else if (choice == "4") {
            if (!handleAdminUpdateClient(bank, storage, in, out)) return false;
        } else if (choice == "5") {
            if (!handleAdminDeleteClient(bank, storage, in, out)) return false;
        } else if (choice == "6") {
            std::string accNum;
            if (!readLine(in, out, "Account Number: ", accNum)) return false;
            if (!handleDeposit(bank, storage, accNum, in, out)) return false;
        } else if (choice == "7") {
            std::string accNum;
            if (!readLine(in, out, "Account Number: ", accNum)) return false;
            if (!handleWithdraw(bank, storage, accNum, in, out)) return false;
        } else if (choice == "8") {
            std::string fromAcc;
            if (!readLine(in, out, "Source Account Number: ", fromAcc)) return false;
            if (!handleTransfer(bank, storage, fromAcc, in, out)) return false;
        } else if (choice == "9") {
            printTransactions(out, bank.getTransactions());
        } else if (choice == "10") {
            std::string accNum;
            if (!readLine(in, out, "Account Number: ", accNum)) return false;
            printTransactions(out, bank.getTransactionsForAccount(accNum));
        } else if (choice == "11") {
            out << "Total Bank Balance (" << bank.getClientCount() << " accounts): "
                << InputValidator::formatPaise(bank.getTotalBalancePaise()) << "\n";
        } else if (choice == "12") {
            printLoginLogs(out, bank.getLoginLogs());
        } else {
            out << "Invalid choice. Please enter 0-12.\n";
        }
    }
}

bool runUserMenu(Bank& bank,
                 const FileStorage& storage,
                 const User& user,
                 std::istream& in,
                 std::ostream& out) {
    const Client* client = bank.getClientForUser(user);
    if (client == nullptr) {
        out << "Error: No linked client account found for user '" << user.getUsername() << "'.\n";
        return true;
    }

    const std::string myAccount = client->getAccount()->getAccountNumber();

    while (true) {
        out << "\n--- User Menu (" << user.getUsername()
            << " | Account: " << myAccount << ") ---\n"
            << "1. View My Account & Balance\n"
            << "2. Deposit to My Account\n"
            << "3. Withdraw from My Account\n"
            << "4. Transfer from My Account\n"
            << "5. View My Transaction History\n"
            << "0. Logout\n";

        std::string choice;
        if (!readLine(in, out, "Choose option: ", choice)) {
            return false;
        }

        if (choice == "0") {
            out << "Logged out.\n";
            return true;
        } else if (choice == "1") {
            const Client* current = bank.findClientByAccountNumber(myAccount);
            if (current != nullptr) {
                printClientRow(out, current);
            }
        } else if (choice == "2") {
            if (!handleDeposit(bank, storage, myAccount, in, out)) return false;
        } else if (choice == "3") {
            if (!handleWithdraw(bank, storage, myAccount, in, out)) return false;
        } else if (choice == "4") {
            if (!handleTransfer(bank, storage, myAccount, in, out)) return false;
        } else if (choice == "5") {
            printTransactions(out, bank.getTransactionsForAccount(myAccount));
        } else {
            out << "Invalid choice. Please enter 0-5.\n";
        }
    }
}

} // namespace

void runConsoleApp(Bank& bank,
                   const FileStorage& storage,
                   std::istream& in,
                   std::ostream& out) {
    out << "=== Bank Management System ===\n";

    LoadReport report = storage.loadAll(bank);
    if (report.skippedCorruptedLines > 0) {
        out << "WARNING: Skipped " << report.skippedCorruptedLines
            << " corrupted line(s) while loading data files.\n";
        std::filesystem::path backupDir = storage.backupExistingFiles();
        out << "Original data files backed up to: " << backupDir.string() << "\n";
    }

    if (bank.ensureDefaultAdmin()) {
        storage.saveAll(bank);
        out << "First run detected: created dummy Admin account.\n"
            << "  Username: admin\n"
            << "  Password: admin123\n";
    }

    while (true) {
        out << "\n--- Main Menu ---\n"
            << "1. Login\n"
            << "0. Exit\n";

        std::string choice;
        if (!readLine(in, out, "Choose option: ", choice)) {
            out << "\nEnd of input detected. Exiting.\n";
            break;
        }

        if (choice == "0") {
            out << "Goodbye!\n";
            break;
        }

        if (choice != "1") {
            out << "Invalid choice. Please enter 0 or 1.\n";
            continue;
        }

        std::string username;
        std::string password;
        if (!readLine(in, out, "Username: ", username) ||
            !readLine(in, out, "Password: ", password)) {
            out << "\nEnd of input detected. Exiting.\n";
            break;
        }

        const User* loggedIn = bank.authenticate(username, password);
        storage.saveAll(bank);

        if (loggedIn == nullptr) {
            out << "Invalid username or password.\n";
            continue;
        }

        User sessionUser = *loggedIn;
        out << "Welcome, " << sessionUser.getUsername()
            << " (" << User::roleToString(sessionUser.getRole()) << ")!\n";

        bool keepRunning = true;
        if (sessionUser.getRole() == UserRole::Admin) {
            keepRunning = runAdminMenu(bank, storage, sessionUser.getUsername(), in, out);
        } else {
            keepRunning = runUserMenu(bank, storage, sessionUser, in, out);
        }

        if (!keepRunning) {
            out << "\nEnd of input detected. Exiting.\n";
            break;
        }
    }
}
