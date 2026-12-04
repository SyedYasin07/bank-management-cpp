#ifndef CURRENT_ACCOUNT_H
#define CURRENT_ACCOUNT_H

#include "Account.h"

class CurrentAccount : public Account {
public:
    static constexpr std::int64_t kOverdraftLimitPaise = 100000; // Rs. 1000.00

    CurrentAccount(std::string accountNumber, std::int64_t initialBalancePaise);

    void withdraw(std::int64_t amountPaise) override;
    std::string getAccountType() const override;
};

#endif // CURRENT_ACCOUNT_H
