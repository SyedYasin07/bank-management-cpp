#include "Client.h"
#include "CurrentAccount.h"
#include "Exceptions.h"
#include "InputValidator.h"
#include "SavingsAccount.h"
#include "Transaction.h"
#include "User.h"

#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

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

} // namespace

int main() {
    testInputValidator();
    testAccountsAndPolymorphism();
    testClientUserAndTransaction();
    std::cout << "All Phase 1 tests passed!\n";
    return 0;
}
