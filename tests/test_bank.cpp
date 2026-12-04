#include "Bank.h"
#include "Client.h"
#include "ConsoleMenu.h"
#include "CurrentAccount.h"
#include "Exceptions.h"
#include "FileStorage.h"
#include "InputValidator.h"
#include "SavingsAccount.h"
#include "Transaction.h"
#include "User.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Test failed: " + message);
    }
}

template <typename ExceptionType, typename Func>
void expectThrows(Func fn, const std::string& message) {
    bool threw = false;
    try {
        fn();
    } catch (const ExceptionType&) {
        threw = true;
    }
    expect(threw, message);
}

void testInputValidator() {
    expect(InputValidator::trim("  hello  ") == "hello", "trim removes spaces");
    expect(InputValidator::isNonEmpty("  a "), "isNonEmpty true for non-space");
    expect(!InputValidator::isNonEmpty("   "), "isNonEmpty false for spaces");

    expect(InputValidator::isValidPhone("9876543210"), "10-digit phone valid");
    expect(InputValidator::isValidPhone("+919876543210"), "+country code phone valid");
    expect(!InputValidator::isValidPhone("12345"), "short phone invalid");

    expect(InputValidator::isValidEmail("user@example.com"), "valid email");
    expect(!InputValidator::isValidEmail("bad-email"), "missing @ invalid");
    expect(!InputValidator::isValidEmail("a@b"), "missing dot after @ invalid");

    expect(InputValidator::parseRupeesToPaise("150") == 15000, "parse whole rupees");
    expect(InputValidator::parseRupeesToPaise("150.5") == 15050, "parse 1 decimal");
    expect(InputValidator::parseRupeesToPaise("150.75") == 15075, "parse 2 decimals");
    expect(InputValidator::parseRupeesToPaise("0.05") == 5, "parse 5 paise");

    expectThrows<std::invalid_argument>(
        [] { InputValidator::parseRupeesToPaise("-10.00"); }, "reject negative amount");
    expectThrows<std::invalid_argument>(
        [] { InputValidator::parseRupeesToPaise("10.123"); }, "reject >2 decimals");
    expectThrows<std::invalid_argument>(
        [] { InputValidator::parseRupeesToPaise("abc"); }, "reject non-numeric");
    expectThrows<std::invalid_argument>(
        [] { InputValidator::parseRupeesToPaise(".50"); }, "reject missing rupee digits");
    expectThrows<std::invalid_argument>(
        [] { InputValidator::parseRupeesToPaise("10."); }, "reject trailing decimal without digits");
    expectThrows<std::invalid_argument>(
        [] { InputValidator::parseRupeesToPaise("99999999999999999"); },
        "reject amount that overflows int64 paise");

    expect(InputValidator::formatPaise(15075) == "Rs. 150.75", "format positive paise");
    expect(InputValidator::formatPaise(-5000) == "-Rs. 50.00", "format negative paise");
}

void testAccountsAndPolymorphism() {
    expectThrows<std::invalid_argument>(
        [] { SavingsAccount("SAV001", 40000); },
        "SavingsAccount requires Rs. 500 minimum opening balance");

    std::unique_ptr<Account> sav = std::make_unique<SavingsAccount>("SAV001", 100000);
    expect(sav->getAccountType() == "Savings", "Savings type string");
    sav->deposit(25050);
    expect(sav->getBalancePaise() == 125050, "Savings deposit updates paise");

    sav->withdraw(75050);
    expect(sav->getBalancePaise() == 50000, "Savings withdraw down to minimum balance");

    bool caughtInsufficient = false;
    try {
        sav->withdraw(1);
    } catch (const InsufficientBalanceException& ex) {
        caughtInsufficient = true;
        expect(ex.getRequestedPaise() == 1, "exception records requested paise");
        expect(ex.getAvailablePaise() == 0, "exception records available withdrawable paise");
    }
    expect(caughtInsufficient, "Savings throws InsufficientBalanceException below min");

    std::unique_ptr<Account> cur = std::make_unique<CurrentAccount>("CUR001", 50000);
    expect(cur->getAccountType() == "Current", "Current type string");
    cur->withdraw(150000);
    expect(cur->getBalancePaise() == -100000, "Current allows overdraft up to Rs. 1000");

    expectThrows<InsufficientBalanceException>(
        [&] { cur->withdraw(1); }, "Current rejects overdraft beyond Rs. 1000");
    expectThrows<std::invalid_argument>(
        [&] { cur->deposit(0); }, "deposit rejects zero");
    expectThrows<std::invalid_argument>(
        [&] { cur->withdraw(-100); }, "withdraw rejects negative");
}

void testClientUserAndTransaction() {
    auto acc = std::make_unique<SavingsAccount>("SAV002", 60000);
    Client client("C001", "Alice", "9876543210", "alice@example.com", std::move(acc));
    expect(client.getClientId() == "C001", "Client ID stored");
    expect(client.getAccount() != nullptr, "Client owns one account");
    expect(client.getAccount()->getAccountNumber() == "SAV002", "Client account number");

    client.setName("Alice Sharma");
    expect(client.getName() == "Alice Sharma", "Client name updated");
    expectThrows<std::invalid_argument>(
        [&] { client.setEmail("invalid"); }, "Client validates email update");
    expectThrows<std::invalid_argument>(
        [] { Client("C002", "Bob", "9876543210", "bob@example.com", nullptr); },
        "Client rejects null account");

    User admin("admin", "admin123", UserRole::Admin);
    expect(admin.verifyPassword("admin123"), "Admin password matches");
    expect(!admin.verifyPassword("wrong"), "Admin wrong password fails");
    expect(User::roleToString(admin.getRole()) == "Admin", "Admin role string");
    expect(User::stringToRole("User") == UserRole::User, "User role parse");

    expectThrows<std::invalid_argument>(
        [] { User("u1", "pass123", UserRole::User, ""); },
        "User role requires linked client ID");

    Transaction tx("TXN1",
                   TransactionType::TransferOut,
                   "SAV002",
                   "CUR001",
                   10000,
                   50000,
                   "2026-12-04 10:55:00");
    expect(tx.getAmountPaise() == 10000, "Transaction amount stored");
    expect(Transaction::typeToString(tx.getType()) == "TransferOut", "Transaction type string");
    expect(Transaction::stringToType("TransferIn") == TransactionType::TransferIn,
           "Transaction type parse");
    expectThrows<std::invalid_argument>(
        [] {
            Transaction("TXN2", TransactionType::Deposit, "SAV002", "-", 0, 50000, "now");
        },
        "Transaction rejects zero amount");
}

void testBankClientManagement() {
    Bank bank;
    expect(bank.getClientCount() == 0, "new bank starts with 0 clients");
    expect(bank.getTotalBalancePaise() == 0, "new bank starts with 0 total balance");

    bank.addClient("C001", "Alice Sharma", "9876543210", "alice@example.com",
                   "ACC1001", AccountType::Savings, 100000);
    bank.addClient("C002", "Bob Verma", "9876543211", "bob@example.com",
                   "ACC1002", AccountType::Current, 50000);

    expect(bank.getClientCount() == 2, "client count is 2 after adds");
    expect(bank.getTotalBalancePaise() == 150000, "total balance sums both accounts");

    // Lookup by client ID and account number index
    const Client* alice = bank.findClientById("C001");
    expect(alice != nullptr && alice->getName() == "Alice Sharma", "findClientById finds C001");
    const Client* bobByAcc = bank.findClientByAccountNumber("ACC1002");
    expect(bobByAcc != nullptr && bobByAcc->getClientId() == "C002",
           "findClientByAccountNumber resolves via ID index");

    // Client not found cases
    expect(bank.findClientById("C999") == nullptr, "unknown client ID returns nullptr");
    expect(bank.findClientByAccountNumber("ACC9999") == nullptr,
           "unknown account number returns nullptr");
    expectThrows<std::out_of_range>(
        [&] { bank.updateClient("C999", "Nobody", "9876543210", "no@example.com"); },
        "updateClient throws when client not found");
    expectThrows<std::out_of_range>(
        [&] { bank.deleteClient("C999"); },
        "deleteClient throws when client not found");

    // Duplicate client ID and duplicate account number
    expectThrows<std::invalid_argument>(
        [&] {
            bank.addClient("C001", "Fake Alice", "9876543299", "fake@example.com",
                           "ACC9001", AccountType::Savings, 60000);
        },
        "addClient rejects duplicate client ID");
    expectThrows<std::invalid_argument>(
        [&] {
            bank.addClient("C003", "Charlie", "9876543299", "charlie@example.com",
                           "ACC1001", AccountType::Savings, 60000);
        },
        "addClient rejects duplicate account number");
    expect(bank.getClientCount() == 2, "failed adds leave client count unchanged");

    // View all & search
    auto all = bank.getAllClients();
    expect(all.size() == 2 && all[0]->getClientId() == "C001" && all[1]->getClientId() == "C002",
           "getAllClients returns sorted clients");

    auto byName = bank.searchClients("sharma");
    expect(byName.size() == 1 && byName[0]->getClientId() == "C001",
           "searchClients matches name case-insensitively");
    auto byAcc = bank.searchClients("acc1002");
    expect(byAcc.size() == 1 && byAcc[0]->getClientId() == "C002",
           "searchClients matches account number");
    expect(bank.searchClients("   ").empty(), "empty search query returns empty vector");

    // Update client (valid and atomic invalid rejection)
    bank.updateClient("C001", "Alice Rao", "9111222333", "alice.rao@example.com");
    expect(bank.findClientById("C001")->getName() == "Alice Rao", "updateClient updates name");
    expect(bank.findClientById("C001")->getPhone() == "9111222333", "updateClient updates phone");

    expectThrows<std::invalid_argument>(
        [&] { bank.updateClient("C001", "Temp Name", "9111222333", "bad-email"); },
        "updateClient rejects invalid email");
    expect(bank.findClientById("C001")->getName() == "Alice Rao",
           "failed updateClient does not partially overwrite name");

    // Delete client cleans both client map and account index
    bank.deleteClient("C001");
    expect(bank.getClientCount() == 1, "deleteClient decrements client count");
    expect(bank.findClientById("C001") == nullptr, "deleted client ID is gone");
    expect(bank.findClientByAccountNumber("ACC1001") == nullptr,
           "deleted client account number is removed from index");
    expect(bank.getTotalBalancePaise() == 50000, "total balance updates after delete");
}

void testBankTransactions() {
    Bank bank;
    bank.addClient("C001", "Alice", "9876543210", "alice@example.com",
                   "ACC1001", AccountType::Savings, 100000); // Rs. 1000.00 (min Rs. 500.00)
    bank.addClient("C002", "Bob", "9876543211", "bob@example.com",
                   "ACC1002", AccountType::Current, 50000);  // Rs. 500.00 (overdraft Rs. 1000.00)

    // 1. Valid deposit & withdraw
    bank.deposit("ACC1001", 25000); // Alice = 125000
    expect(bank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == 125000,
           "deposit increases account balance");
    expect(bank.getTransactions().size() == 1, "deposit records 1 history entry");

    bank.withdraw("ACC1002", 80000); // Bob = -30000 (within overdraft)
    expect(bank.findClientByAccountNumber("ACC1002")->getAccount()->getBalancePaise() == -30000,
           "withdraw updates CurrentAccount into overdraft");
    expect(bank.getTransactions().size() == 2, "withdraw records 2nd history entry");

    // 2. Deposit/withdraw failure cases -> no balance change & no history entry
    expectThrows<std::invalid_argument>(
        [&] { bank.deposit("ACC1001", 0); }, "deposit rejects zero");
    expectThrows<std::invalid_argument>(
        [&] { bank.deposit("ACC1001", -500); }, "deposit rejects negative");
    expectThrows<std::out_of_range>(
        [&] { bank.deposit("UNKNOWN", 1000); }, "deposit rejects unknown account");

    expectThrows<std::invalid_argument>(
        [&] { bank.withdraw("ACC1001", 0); }, "withdraw rejects zero");
    expectThrows<std::invalid_argument>(
        [&] { bank.withdraw("ACC1001", -100); }, "withdraw rejects negative");
    expectThrows<std::out_of_range>(
        [&] { bank.withdraw("UNKNOWN", 1000); }, "withdraw rejects unknown account");
    expectThrows<InsufficientBalanceException>(
        [&] { bank.withdraw("ACC1001", 80000); }, // leaves 45000 < 50000 min
        "withdraw rejects insufficient balance");

    expect(bank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == 125000,
           "failed deposit/withdraw leaves Alice balance unchanged");
    expect(bank.getTransactions().size() == 2, "failed deposit/withdraw adds no history entry");

    // 3. Valid transfer
    bank.transfer("ACC1001", "ACC1002", 50000); // Alice: 75000, Bob: +20000
    expect(bank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == 75000,
           "transfer debits source account");
    expect(bank.findClientByAccountNumber("ACC1002")->getAccount()->getBalancePaise() == 20000,
           "transfer credits destination account");
    expect(bank.getTransactions().size() == 4, "valid transfer adds TransferOut + TransferIn");

    auto aliceTxs = bank.getTransactionsForAccount("ACC1001");
    auto bobTxs = bank.getTransactionsForAccount("ACC1002");
    expect(aliceTxs.size() == 2 && aliceTxs[1].getType() == TransactionType::TransferOut,
           "Alice history includes TransferOut");
    expect(bobTxs.size() == 2 && bobTxs[1].getType() == TransactionType::TransferIn,
           "Bob history includes TransferIn");

    // 4. Failed transfers: both balances unchanged & no history entry added
    const std::int64_t aliceBefore = 75000;
    const std::int64_t bobBefore = 20000;
    const std::size_t txCountBefore = bank.getTransactions().size();

    // 4a. Insufficient balance
    expectThrows<InsufficientBalanceException>(
        [&] { bank.transfer("ACC1001", "ACC1002", 30000); }, // leaves 45000 < 50000 min
        "transfer rejects insufficient balance");
    // 4b. Unknown source or destination account
    expectThrows<std::out_of_range>(
        [&] { bank.transfer("NO_SRC", "ACC1002", 1000); },
        "transfer rejects unknown source account");
    expectThrows<std::out_of_range>(
        [&] { bank.transfer("ACC1001", "NO_DST", 1000); },
        "transfer rejects unknown destination account");
    // 4c. Same-account transfer
    expectThrows<std::invalid_argument>(
        [&] { bank.transfer("ACC1001", "ACC1001", 1000); },
        "transfer rejects same-account transfer");
    // 4d. Zero or negative amount
    expectThrows<std::invalid_argument>(
        [&] { bank.transfer("ACC1001", "ACC1002", 0); },
        "transfer rejects zero amount");
    expectThrows<std::invalid_argument>(
        [&] { bank.transfer("ACC1001", "ACC1002", -500); },
        "transfer rejects negative amount");

    expect(bank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == aliceBefore,
           "failed transfers leave source balance unchanged");
    expect(bank.findClientByAccountNumber("ACC1002")->getAccount()->getBalancePaise() == bobBefore,
           "failed transfers leave destination balance unchanged");
    expect(bank.getTransactions().size() == txCountBefore,
           "failed transfers add zero history entries");

    // 4e. Destination balance overflow leaves source, destination, and history unchanged
    const std::int64_t nearMaxBalance = std::numeric_limits<std::int64_t>::max() - 1000;
    bank.addClient("C003", "Rich", "9876543212", "rich@example.com",
                   "ACC1003", AccountType::Savings, nearMaxBalance);

    expectThrows<std::overflow_error>(
        [&] { bank.transfer("ACC1001", "ACC1003", 5000); },
        "transfer rejects destination balance overflow");
    expect(bank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == aliceBefore,
           "overflow transfer leaves source balance unchanged");
    expect(bank.findClientByAccountNumber("ACC1003")->getAccount()->getBalancePaise() == nearMaxBalance,
           "overflow transfer leaves destination balance unchanged");
    expect(bank.getTransactions().size() == txCountBefore,
           "overflow transfer adds zero history entries");

    expectThrows<std::overflow_error>(
        [&] { bank.deposit("ACC1003", 5000); },
        "direct deposit also rejects balance overflow");
    expect(bank.findClientByAccountNumber("ACC1003")->getAccount()->getBalancePaise() == nearMaxBalance,
           "overflow deposit leaves balance unchanged");
    expect(bank.getTransactions().size() == txCountBefore,
           "overflow deposit adds zero history entries");
}

struct TempDirGuard {
    std::filesystem::path path;

    explicit TempDirGuard(const std::string& folderName)
        : path(std::filesystem::temp_directory_path() / folderName) {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
        std::filesystem::create_directories(path);
    }

    ~TempDirGuard() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

void testFileStorage() {
    TempDirGuard tempDir("bank_system_phase4_tests");
    FileStorage storage(tempDir.path);

    // 1. Missing files load cleanly without crashing
    {
        Bank emptyBank;
        std::vector<User> users;
        std::vector<LoginLogEntry> logs;
        LoadReport report = storage.loadAll(emptyBank, users, logs);
        expect(report.usersLoaded == 0 && report.clientsLoaded == 0 &&
                   report.transactionsLoaded == 0 && report.loginLogsLoaded == 0 &&
                   report.skippedCorruptedLines == 0,
               "missing files produce empty load report without crashing");
    }

    // 2. Save via temp file and round-trip reload
    Bank bank;
    bank.addClient("C001", "Alice Sharma", "9876543210", "alice@example.com",
                   "ACC1001", AccountType::Savings, 100000);
    bank.addClient("C002", "Bob Verma", "9876543211", "bob@example.com",
                   "ACC1002", AccountType::Current, 50000);
    bank.withdraw("ACC1002", 80000); // Bob now at -30000 (overdraft)
    bank.transfer("ACC1001", "ACC1002", 25000); // Alice 75000, Bob -5000; TXN0001..TXN0003

    std::vector<User> users = {
        User("admin", "admin123", UserRole::Admin),
        User("alice", "alice123", UserRole::User, "C001")
    };
    std::vector<LoginLogEntry> logs = {
        {"2026-12-04 11:10:00", "admin", "Admin", true},
        {"2026-12-04 11:10:05", "alice", "User", false}
    };

    storage.saveAll(bank, users, logs);
    // Save a second time to verify replacing existing .txt files via .tmp works cleanly
    storage.saveAll(bank, users, logs);

    expect(!std::filesystem::exists(tempDir.path / "users.txt.tmp"),
           "no leftover users.txt.tmp");
    expect(!std::filesystem::exists(tempDir.path / "clients.txt.tmp"),
           "no leftover clients.txt.tmp");
    expect(!std::filesystem::exists(tempDir.path / "transactions.txt.tmp"),
           "no leftover transactions.txt.tmp");
    expect(!std::filesystem::exists(tempDir.path / "login_logs.txt.tmp"),
           "no leftover login_logs.txt.tmp");

    Bank reloadedBank;
    std::vector<User> reloadedUsers;
    std::vector<LoginLogEntry> reloadedLogs;
    LoadReport report = storage.loadAll(reloadedBank, reloadedUsers, reloadedLogs);

    expect(report.usersLoaded == 2 && report.clientsLoaded == 2 &&
               report.transactionsLoaded == 3 && report.loginLogsLoaded == 2 &&
               report.skippedCorruptedLines == 0,
           "round-trip loads exact counts with 0 skipped lines");
    expect(reloadedUsers[0].getUsername() == "admin" &&
               reloadedUsers[0].getLinkedClientId().empty(),
           "admin with empty linkedClientId reloads cleanly");
    expect(reloadedBank.findClientById("C002")->getAccount()->getBalancePaise() == -5000,
           "overdraft CurrentAccount balance reloads cleanly");
    expect(reloadedBank.getNextTransactionNumber() == 4,
           "next transaction number restored after loading TXN0001..TXN0003");
    expect(reloadedLogs[0].success && !reloadedLogs[1].success,
           "login log statuses reload accurately");

    // 3. Reject delimiter '|' inside fields (and preserve existing files on disk)
    Bank badBank;
    badBank.addClient("C009", "Bad|Name", "9876543219", "bad@example.com",
                      "ACC1009", AccountType::Savings, 60000);
    expectThrows<std::invalid_argument>(
        [&] { storage.saveAll(badBank, users, logs); },
        "saveAll rejects delimiter '|' inside client name");

    std::vector<User> badUsers = {User("ad|min", "pass123", UserRole::Admin)};
    expectThrows<std::invalid_argument>(
        [&] { storage.saveUsers(badUsers); },
        "saveUsers rejects delimiter '|' inside username");

    std::vector<LoginLogEntry> badLogs = {{"2026-12-04", "user|x", "User", true}};
    expectThrows<std::invalid_argument>(
        [&] { storage.saveLoginLogs(badLogs); },
        "saveLoginLogs rejects delimiter '|' inside username");

    // 4. Corrupted lines are skipped without crashing, and TXN counter restores from max valid ID
    {
        std::ofstream uOut(tempDir.path / "users.txt", std::ios::trunc);
        uOut << "admin|admin123|Admin|\n"
             << "corrupted_only_two|fields\n"
             << "bob|bob123|UnknownRole|C002\n"
             << "alice|alice123|User|C001\n";

        std::ofstream cOut(tempDir.path / "clients.txt", std::ios::trunc);
        cOut << "C001|Alice|9876543210|alice@example.com|ACC1001|Savings|100000\n"
             << "C001|DupId|9876543219|dup@example.com|ACC9999|Savings|100000\n"
             << "C009|DupAcc|9876543219|dup2@example.com|ACC1001|Savings|100000\n"
             << "C002|LowSav|9876543211|low@example.com|ACC1002|Savings|100\n"
             << "C003|BadNum|9876543212|bad@example.com|ACC1003|Current|123abc\n"
             << "BAD_COL_COUNT|only|three\n";

        std::ofstream tOut(tempDir.path / "transactions.txt", std::ios::trunc);
        tOut << "TXN0002|Deposit|ACC1001|-|10000|110000|2026-12-04 11:00:00\n"
             << "TXN0009|Withdraw|ACC1001|-|5000|105000|2026-12-04 11:01:00\n"
             << "TXN0010|Deposit|ACC1001|-|0|105000|2026-12-04 11:02:00\n"
             << "corrupted_txn_line\n";

        std::ofstream lOut(tempDir.path / "login_logs.txt", std::ios::trunc);
        lOut << "2026-12-04 11:00:00|admin|Admin|SUCCESS\n"
             << "2026-12-04 11:01:00|admin|Admin|MAYBE\n"
             << "bad_log_line\n";
    }

    Bank corruptBank;
    std::vector<User> corruptUsers;
    std::vector<LoginLogEntry> corruptLogs;
    LoadReport corruptReport = storage.loadAll(corruptBank, corruptUsers, corruptLogs);

    expect(corruptReport.usersLoaded == 2, "loads 2 valid users, skips 2 corrupted");
    expect(corruptReport.clientsLoaded == 1, "loads 1 valid client, skips 5 corrupted/duplicate");
    expect(corruptReport.transactionsLoaded == 2, "loads 2 valid transactions, skips 2 corrupted");
    expect(corruptReport.loginLogsLoaded == 1, "loads 1 valid login log, skips 2 corrupted");
    expect(corruptReport.skippedCorruptedLines == 11, "counts all 11 corrupted/duplicate lines");
    expect(corruptBank.getNextTransactionNumber() == 10,
           "next transaction number restored to 10 after TXN0009");

    corruptBank.deposit("ACC1001", 1000);
    expect(corruptBank.getTransactions().back().getTransactionId() == "TXN0010",
           "next generated transaction ID after reload is TXN0010");
}

void testPhase5LoginMenusAndRecovery() {
    // 1. Unit tests for auth, access control, login logs, and deleteClient user cleanup
    {
        Bank bank;
        expect(bank.ensureDefaultAdmin(), "first call creates default admin");
        expect(!bank.ensureDefaultAdmin(), "second call does not recreate admin");

        bank.addClient("C001", "Alice", "9876543210", "alice@example.com",
                       "ACC1001", AccountType::Savings, 100000);
        bank.addClient("C002", "Bob", "9876543211", "bob@example.com",
                       "ACC1002", AccountType::Current, 50000);
        User alice("alice", "alice123", UserRole::User, "C001");
        bank.addUser(alice);

        const User* adminPtr = bank.authenticate("admin", "admin123");
        expect(adminPtr != nullptr && adminPtr->getRole() == UserRole::Admin,
               "admin authenticates with dummy password");
        expect(bank.authenticate("admin", "wrong") == nullptr,
               "wrong password returns nullptr");
        expect(bank.authenticate("nobody", "pass") == nullptr,
               "unknown user returns nullptr");

        expect(bank.getLoginLogs().size() == 3, "all 3 login attempts are logged");
        expect(bank.getLoginLogs()[0].success && !bank.getLoginLogs()[1].success &&
                   !bank.getLoginLogs()[2].success,
               "login logs record true/false accurately");

        expect(bank.canAccessAccount(*adminPtr, "ACC1001"), "admin can access ACC1001");
        expect(bank.canAccessAccount(*adminPtr, "ACC1002"), "admin can access ACC1002");
        expect(bank.canAccessAccount(alice, "ACC1001"), "user can access own ACC1001");
        expect(!bank.canAccessAccount(alice, "ACC1002"), "user cannot access Bob's ACC1002");

        bank.deleteClient("C001");
        expect(bank.findUserByUsername("alice") == nullptr,
               "deleting client removes linked user login");
    }

    // 2. Console flow: first run dummy admin, invalid inputs, Admin creates clients, save on every change
    TempDirGuard tempDir("bank_system_phase5_tests");
    FileStorage storage(tempDir.path);

    {
        Bank bank;
        std::istringstream in(
            "99\n"          // invalid main menu choice
            "1\n"           // login
            "admin\n"       // username
            "wrongpass\n"   // failed login
            "1\n"           // login
            "admin\n"       // username
            "admin123\n"    // success
            "xyz\n"         // invalid admin menu choice
            "1\n"           // add client C001 + user alice
            "C001\nAlice Sharma\n9876543210\nalice@example.com\nACC1001\nSavings\n1000.00\nalice\nalice123\n"
            "1\n"           // add client C002 + user bob
            "C002\nBob Verma\n9876543211\nbob@example.com\nACC1002\nCurrent\n500.00\nbob\nbob123\n"
            "11\n"          // total bank balance
            "12\n"          // view login logs
            "0\n"           // logout
            "0\n"           // exit
        );
        std::ostringstream out;
        runConsoleApp(bank, storage, in, out);

        std::string text = out.str();
        expect(text.find("Username: admin") != std::string::npos &&
                   text.find("Password: admin123") != std::string::npos,
               "first run announces dummy admin credentials");
        expect(text.find("Invalid choice") != std::string::npos,
               "invalid menu input is handled cleanly");
        expect(text.find("Rs. 1500.00") != std::string::npos,
               "admin sees total balance Rs. 1500.00");
        expect(text.find("FAILED") != std::string::npos &&
                   text.find("SUCCESS") != std::string::npos,
               "admin views login logs");
    }

    // 3. User menu scoped to own account + clean exit on EOF (no infinite loop)
    {
        Bank bank;
        std::istringstream in(
            "1\n"           // login
            "alice\n"       // user role
            "alice123\n"
            "9\n"           // invalid user menu choice
            "1\n"           // view own account
            "2\n"           // deposit to own account
            "200.00\n"
            "4\n"           // transfer from own account to ACC1002
            "ACC1002\n"
            "100.00\n"
            "5\n"           // view own transaction history
            // End-of-input (EOF) right here without typing 0!
        );
        std::ostringstream out;
        runConsoleApp(bank, storage, in, out);

        std::string text = out.str();
        expect(text.find("User Menu (alice | Account: ACC1001)") != std::string::npos,
               "user menu locked to alice's ACC1001");
        expect(text.find("End of input detected. Exiting.") != std::string::npos,
               "EOF exits cleanly without looping forever");

        // Reload from disk to confirm every change was saved before EOF
        Bank verifyBank;
        storage.loadAll(verifyBank);
        expect(verifyBank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == 110000,
               "alice balance Rs. 1100.00 saved immediately");
        expect(verifyBank.findClientByAccountNumber("ACC1002")->getAccount()->getBalancePaise() == 60000,
               "bob balance Rs. 600.00 saved immediately");
    }

    // 4. Corrupted lines trigger warning and backup BEFORE any save overwrites files
    {
        TempDirGuard corruptDir("bank_system_phase5_backup_test");
        FileStorage corruptStorage(corruptDir.path);

        {
            std::ofstream uOut(corruptDir.path / "users.txt", std::ios::trunc);
            uOut << "admin|admin123|Admin|\n";

            std::ofstream cOut(corruptDir.path / "clients.txt", std::ios::trunc);
            cOut << "C001|Alice|9876543210|alice@example.com|ACC1001|Savings|100000\n"
                 << "CORRUPT_LINE_SHOULD_BE_BACKED_UP\n";
        }

        Bank bank;
        std::istringstream in(
            "1\nadmin\nadmin123\n"
            "6\nACC1001\n50.00\n" // deposit triggers saveAll()
            "0\n0\n");
        std::ostringstream out;
        runConsoleApp(bank, corruptStorage, in, out);

        std::string text = out.str();
        expect(text.find("WARNING: Skipped 1 corrupted line(s)") != std::string::npos,
               "warns user when corrupted lines are skipped");
        expect(text.find("Original data files backed up to:") != std::string::npos,
               "announces backup directory");

        std::filesystem::path foundBackup;
        for (const auto& entry : std::filesystem::directory_iterator(corruptDir.path)) {
            if (entry.is_directory() &&
                entry.path().filename().string().rfind("backup_", 0) == 0) {
                foundBackup = entry.path();
                break;
            }
        }
        expect(!foundBackup.empty(), "backup folder created before saving");

        std::ifstream backupClients(foundBackup / "clients.txt");
        std::string backupContent((std::istreambuf_iterator<char>(backupClients)),
                                  std::istreambuf_iterator<char>());
        expect(backupContent.find("CORRUPT_LINE_SHOULD_BE_BACKED_UP") != std::string::npos,
               "backup preserved original corrupted file before overwrite");
    }

    // 5. Admin full CRUD/search/transactions & User withdraw error handling in console flow
    {
        Bank bank;
        std::istringstream in(
            "1\nadmin\nadmin123\n"
            "2\n"           // view clients (Alice & Bob from step 3)
            "3\nbob\n"      // search 'bob'
            "4\nC002\nBob Kumar\n9998887776\nbob.kumar@example.com\n" // update C002
            "2\n"           // view updated clients (shows Bob Kumar)
            "1\nC003\nBadDupUser\n9876543213\ndup@example.com\nACC1003\nSavings\n600.00\nalice\npass123\n" // duplicate username rejected
            "7\nACC1002\n100.00\n"  // admin withdraw from Bob (600 -> 500)
            "8\nACC1001\nACC1002\n50.00\n" // admin transfer Alice -> Bob (1100 -> 1050, 500 -> 550)
            "9\n"           // view all transactions
            "10\nACC1001\n" // view ACC1001 transactions
            "5\nC002\n"     // delete C002 (also removes bob login)
            "0\n"           // logout
            "1\nbob\nbob123\n" // deleted client's user can no longer log in
            "1\nalice\nalice123\n"
            "3\n1000.00\n"  // fails: Savings min Rs. 500 leaves only Rs. 550 withdrawable
            "3\n50.00\n"    // succeeds: Alice 1050 -> 1000
            "0\n0\n");
        std::ostringstream out;
        runConsoleApp(bank, storage, in, out);

        std::string text = out.str();
        expect(text.find("Bob Kumar") != std::string::npos, "admin updated C002 name");
        expect(text.find("Username already exists: alice") != std::string::npos,
               "duplicate username rejected cleanly without adding C003");
        expect(text.find("Insufficient balance") != std::string::npos,
               "user insufficient-balance withdraw handled without crashing");

        Bank verifyBank;
        storage.loadAll(verifyBank);
        expect(verifyBank.findClientById("C003") == nullptr,
               "failed duplicate-username add did not create orphan client");
        expect(verifyBank.findClientById("C002") == nullptr, "C002 deletion persisted");
        expect(verifyBank.findUserByUsername("bob") == nullptr, "bob user deleted with C002");
        expect(verifyBank.findClientByAccountNumber("ACC1001")->getAccount()->getBalancePaise() == 100000,
               "Alice final balance Rs. 1000.00 persisted");
    }

    // 6. Corrupted users.txt leaving 0 valid users still backs up BEFORE creating default admin
    {
        TempDirGuard badUsersDir("bank_system_phase6_corrupt_users_backup");
        FileStorage badUsersStorage(badUsersDir.path);
        {
            std::ofstream uOut(badUsersDir.path / "users.txt", std::ios::trunc);
            uOut << "CORRUPTED_USER_FILE_HEADER\n";
        }

        Bank bank;
        std::istringstream in("0\n");
        std::ostringstream out;
        runConsoleApp(bank, badUsersStorage, in, out);

        std::filesystem::path foundBackup;
        for (const auto& entry : std::filesystem::directory_iterator(badUsersDir.path)) {
            if (entry.is_directory() &&
                entry.path().filename().string().rfind("backup_", 0) == 0) {
                foundBackup = entry.path();
                break;
            }
        }
        expect(!foundBackup.empty(), "backup created before writing default admin");
        std::ifstream backupUsers(foundBackup / "users.txt");
        std::string backupContent((std::istreambuf_iterator<char>(backupUsers)),
                                  std::istreambuf_iterator<char>());
        expect(backupContent.find("CORRUPTED_USER_FILE_HEADER") != std::string::npos,
               "corrupted users.txt preserved in backup before default admin overwrite");
        expect(bank.findUserByUsername("admin") != nullptr,
               "default admin created after backing up corrupted users.txt");
    }
}

} // namespace

int main() {
    testInputValidator();
    testAccountsAndPolymorphism();
    testClientUserAndTransaction();
    testBankClientManagement();
    testBankTransactions();
    testFileStorage();
    testPhase5LoginMenusAndRecovery();
    std::cout << "All Phase 1-6 tests passed!\n";
    return 0;
}
