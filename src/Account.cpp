#include "Account.h"
#include "InputValidator.h"

#include <limits>
#include <stdexcept>
#include <utility>

Account::Account(std::string accountNumber, std::int64_t initialBalancePaise)
    : accountNumber_(InputValidator::trim(accountNumber)),
      balancePaise_(initialBalancePaise) {
    if (accountNumber_.empty()) {
        throw std::invalid_argument("Account number cannot be empty");
    }
}

void Account::deposit(std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw std::invalid_argument("Deposit amount must be positive");
    }
    if (balancePaise_ > std::numeric_limits<std::int64_t>::max() - amountPaise) {
        throw std::overflow_error("Account balance overflow");
    }
    balancePaise_ += amountPaise;
}

const std::string& Account::getAccountNumber() const noexcept {
    return accountNumber_;
}

std::int64_t Account::getBalancePaise() const noexcept {
    return balancePaise_;
}

void Account::setBalancePaise(std::int64_t newBalancePaise) noexcept {
    balancePaise_ = newBalancePaise;
}
