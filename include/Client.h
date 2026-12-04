#ifndef CLIENT_H
#define CLIENT_H

#include "Account.h"

#include <memory>
#include <string>

class Client {
public:
    Client(std::string clientId,
           std::string name,
           std::string phone,
           std::string email,
           std::unique_ptr<Account> account);

    const std::string& getClientId() const noexcept;
    const std::string& getName() const noexcept;
    const std::string& getPhone() const noexcept;
    const std::string& getEmail() const noexcept;

    Account* getAccount() noexcept;
    const Account* getAccount() const noexcept;

    void setName(const std::string& name);
    void setPhone(const std::string& phone);
    void setEmail(const std::string& email);

private:
    std::string clientId_;
    std::string name_;
    std::string phone_;
    std::string email_;
    std::unique_ptr<Account> account_;
};

#endif // CLIENT_H
