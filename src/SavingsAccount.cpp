#include "SavingsAccount.h"
#include "Exceptions.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

SavingsAccount::SavingsAccount(std::string accountNumber, std::int64_t initialBalancePaise)
    : Account(std::move(accountNumber), initialBalancePaise) {
    if (initialBalancePaise < kMinBalancePaise) {
        throw std::invalid_argument(
            "Savings account requires at least 50000 paise (Rs. 500.00) initial balance");
    }
}

void SavingsAccount::withdraw(std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw std::invalid_argument("Withdrawal amount must be positive");
    }

    std::int64_t availableToWithdraw = std::max<std::int64_t>(0, getBalancePaise() - kMinBalancePaise);
    if (amountPaise > availableToWithdraw) {
        throw InsufficientBalanceException(amountPaise, availableToWithdraw);
    }

    setBalancePaise(getBalancePaise() - amountPaise);
}

std::string SavingsAccount::getAccountType() const {
    return "Savings";
}
