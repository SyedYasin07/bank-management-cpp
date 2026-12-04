#include "CurrentAccount.h"
#include "Exceptions.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

CurrentAccount::CurrentAccount(std::string accountNumber, std::int64_t initialBalancePaise)
    : Account(std::move(accountNumber), initialBalancePaise) {
    if (initialBalancePaise < -kOverdraftLimitPaise) {
        throw std::invalid_argument("Initial balance exceeds current account overdraft limit");
    }
}

void CurrentAccount::withdraw(std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw std::invalid_argument("Withdrawal amount must be positive");
    }

    std::int64_t availableToWithdraw =
        std::max<std::int64_t>(0, getBalancePaise() + kOverdraftLimitPaise);
    if (amountPaise > availableToWithdraw) {
        throw InsufficientBalanceException(amountPaise, availableToWithdraw);
    }

    setBalancePaise(getBalancePaise() - amountPaise);
}

std::string CurrentAccount::getAccountType() const {
    return "Current";
}
