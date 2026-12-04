#include "Transaction.h"
#include "InputValidator.h"

#include <stdexcept>
#include <utility>

Transaction::Transaction(std::string transactionId,
                         TransactionType type,
                         std::string accountNumber,
                         std::string relatedAccountNumber,
                         std::int64_t amountPaise,
                         std::int64_t balanceAfterPaise,
                         std::string timestamp)
    : transactionId_(InputValidator::trim(transactionId)),
      type_(type),
      accountNumber_(InputValidator::trim(accountNumber)),
      relatedAccountNumber_(InputValidator::trim(relatedAccountNumber)),
      amountPaise_(amountPaise),
      balanceAfterPaise_(balanceAfterPaise),
      timestamp_(InputValidator::trim(timestamp)) {
    if (transactionId_.empty()) {
        throw std::invalid_argument("Transaction ID cannot be empty");
    }
    if (accountNumber_.empty()) {
        throw std::invalid_argument("Account number cannot be empty");
    }
    if (amountPaise_ <= 0) {
        throw std::invalid_argument("Transaction amount must be positive");
    }
    if (timestamp_.empty()) {
        throw std::invalid_argument("Timestamp cannot be empty");
    }
}

const std::string& Transaction::getTransactionId() const noexcept {
    return transactionId_;
}

TransactionType Transaction::getType() const noexcept {
    return type_;
}

const std::string& Transaction::getAccountNumber() const noexcept {
    return accountNumber_;
}

const std::string& Transaction::getRelatedAccountNumber() const noexcept {
    return relatedAccountNumber_;
}

std::int64_t Transaction::getAmountPaise() const noexcept {
    return amountPaise_;
}

std::int64_t Transaction::getBalanceAfterPaise() const noexcept {
    return balanceAfterPaise_;
}

const std::string& Transaction::getTimestamp() const noexcept {
    return timestamp_;
}

std::string Transaction::typeToString(TransactionType type) {
    switch (type) {
    case TransactionType::Deposit:
        return "Deposit";
    case TransactionType::Withdraw:
        return "Withdraw";
    case TransactionType::TransferIn:
        return "TransferIn";
    case TransactionType::TransferOut:
        return "TransferOut";
    }
    throw std::invalid_argument("Unknown transaction type");
}

TransactionType Transaction::stringToType(const std::string& typeText) {
    std::string cleaned = InputValidator::trim(typeText);
    if (cleaned == "Deposit") {
        return TransactionType::Deposit;
    }
    if (cleaned == "Withdraw") {
        return TransactionType::Withdraw;
    }
    if (cleaned == "TransferIn") {
        return TransactionType::TransferIn;
    }
    if (cleaned == "TransferOut") {
        return TransactionType::TransferOut;
    }
    throw std::invalid_argument("Unknown transaction type: " + typeText);
}
