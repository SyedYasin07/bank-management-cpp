#ifndef SAVINGS_ACCOUNT_H
#define SAVINGS_ACCOUNT_H

#include "Account.h"

class SavingsAccount : public Account {
public:
    static constexpr std::int64_t kMinBalancePaise = 50000; // Rs. 500.00

    SavingsAccount(std::string accountNumber, std::int64_t initialBalancePaise);

    void withdraw(std::int64_t amountPaise) override;
    std::string getAccountType() const override;
};

#endif // SAVINGS_ACCOUNT_H
