#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <cstdint>
#include <stdexcept>
#include <string>

class InsufficientBalanceException : public std::runtime_error {
public:
    InsufficientBalanceException(std::int64_t requestedPaise, std::int64_t availablePaise)
        : std::runtime_error(
              "Insufficient balance: requested " + std::to_string(requestedPaise) +
              " paise, available " + std::to_string(availablePaise) + " paise"),
          requestedPaise_(requestedPaise),
          availablePaise_(availablePaise) {}

    std::int64_t getRequestedPaise() const noexcept { return requestedPaise_; }
    std::int64_t getAvailablePaise() const noexcept { return availablePaise_; }

private:
    std::int64_t requestedPaise_;
    std::int64_t availablePaise_;
};

#endif // EXCEPTIONS_H
