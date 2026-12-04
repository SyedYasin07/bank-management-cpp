#include "Client.h"
#include "InputValidator.h"

#include <stdexcept>
#include <utility>

Client::Client(std::string clientId,
               std::string name,
               std::string phone,
               std::string email,
               std::unique_ptr<Account> account)
    : clientId_(InputValidator::trim(clientId)),
      account_(std::move(account)) {
    if (clientId_.empty()) {
        throw std::invalid_argument("Client ID cannot be empty");
    }
    if (!account_) {
        throw std::invalid_argument("Client must have a valid account");
    }
    setName(name);
    setPhone(phone);
    setEmail(email);
}

const std::string& Client::getClientId() const noexcept {
    return clientId_;
}

const std::string& Client::getName() const noexcept {
    return name_;
}

const std::string& Client::getPhone() const noexcept {
    return phone_;
}

const std::string& Client::getEmail() const noexcept {
    return email_;
}

Account* Client::getAccount() noexcept {
    return account_.get();
}

const Account* Client::getAccount() const noexcept {
    return account_.get();
}

void Client::setName(const std::string& name) {
    std::string cleaned = InputValidator::trim(name);
    if (cleaned.empty()) {
        throw std::invalid_argument("Client name cannot be empty");
    }
    name_ = std::move(cleaned);
}

void Client::setPhone(const std::string& phone) {
    std::string cleaned = InputValidator::trim(phone);
    if (!InputValidator::isValidPhone(cleaned)) {
        throw std::invalid_argument("Invalid phone number");
    }
    phone_ = std::move(cleaned);
}

void Client::setEmail(const std::string& email) {
    std::string cleaned = InputValidator::trim(email);
    if (!InputValidator::isValidEmail(cleaned)) {
        throw std::invalid_argument("Invalid email address");
    }
    email_ = std::move(cleaned);
}
