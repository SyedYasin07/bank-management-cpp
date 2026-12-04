#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <cstdint>
#include <string>

enum class TransactionType {
    Deposit,
    Withdraw,
    TransferIn,
    TransferOut
};

class Transaction {
public:
    Transaction(std::string transactionId,
                TransactionType type,
                std::string accountNumber,
                std::string relatedAccountNumber,
                std::int64_t amountPaise,
                std::int64_t balanceAfterPaise,
                std::string timestamp);

    const std::string& getTransactionId() const noexcept;
    TransactionType getType() const noexcept;
    const std::string& getAccountNumber() const noexcept;
    const std::string& getRelatedAccountNumber() const noexcept;
    std::int64_t getAmountPaise() const noexcept;
    std::int64_t getBalanceAfterPaise() const noexcept;
    const std::string& getTimestamp() const noexcept;

    static std::string typeToString(TransactionType type);
    static TransactionType stringToType(const std::string& typeText);

private:
    std::string transactionId_;
    TransactionType type_;
    std::string accountNumber_;
    std::string relatedAccountNumber_;
    std::int64_t amountPaise_;
    std::int64_t balanceAfterPaise_;
    std::string timestamp_;
};

#endif // TRANSACTION_H
