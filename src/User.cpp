#include "User.h"
#include "InputValidator.h"

#include <stdexcept>
#include <utility>

User::User(std::string username,
           std::string password,
           UserRole role,
           std::string linkedClientId)
    : username_(InputValidator::trim(username)),
      password_(std::move(password)),
      role_(role),
      linkedClientId_(InputValidator::trim(linkedClientId)) {
    if (username_.empty()) {
        throw std::invalid_argument("Username cannot be empty");
    }
    if (password_.empty()) {
        throw std::invalid_argument("Password cannot be empty");
    }
    if (role_ == UserRole::User && linkedClientId_.empty()) {
        throw std::invalid_argument("User role must be linked to a client ID");
    }
}

const std::string& User::getUsername() const noexcept {
    return username_;
}

const std::string& User::getPassword() const noexcept {
    return password_;
}

UserRole User::getRole() const noexcept {
    return role_;
}

const std::string& User::getLinkedClientId() const noexcept {
    return linkedClientId_;
}

bool User::verifyPassword(const std::string& candidate) const noexcept {
    return password_ == candidate;
}

std::string User::roleToString(UserRole role) {
    return (role == UserRole::Admin) ? "Admin" : "User";
}

UserRole User::stringToRole(const std::string& roleText) {
    std::string cleaned = InputValidator::trim(roleText);
    if (cleaned == "Admin") {
        return UserRole::Admin;
    }
    if (cleaned == "User") {
        return UserRole::User;
    }
    throw std::invalid_argument("Unknown user role: " + roleText);
}
