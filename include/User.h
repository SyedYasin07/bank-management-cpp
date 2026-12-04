#ifndef USER_H
#define USER_H

#include <string>

enum class UserRole {
    Admin,
    User
};

struct LoginLogEntry {
    std::string timestamp;
    std::string username;
    std::string role;
    bool success = false;
};

class User {
public:
    User(std::string username,
         std::string password,
         UserRole role,
         std::string linkedClientId = "");

    const std::string& getUsername() const noexcept;
    const std::string& getPassword() const noexcept;
    UserRole getRole() const noexcept;
    const std::string& getLinkedClientId() const noexcept;

    bool verifyPassword(const std::string& candidate) const noexcept;

    static std::string roleToString(UserRole role);
    static UserRole stringToRole(const std::string& roleText);

private:
    std::string username_;
    std::string password_;
    UserRole role_;
    std::string linkedClientId_;
};

#endif // USER_H
