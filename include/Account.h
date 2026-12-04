#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <cstdint>
#include <string>

class Account {
public:
    Account(std::string accountNumber, std::int64_t initialBalancePaise);
    virtual ~Account() = default;

    void deposit(std::int64_t amountPaise);
    virtual void withdraw(std::int64_t amountPaise) = 0;
    virtual std::string getAccountType() const = 0;

    const std::string& getAccountNumber() const noexcept;
    std::int64_t getBalancePaise() const noexcept;

protected:
    void setBalancePaise(std::int64_t newBalancePaise) noexcept;

private:
    std::string accountNumber_;
    std::int64_t balancePaise_;
};

#endif // ACCOUNT_H
