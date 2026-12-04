cmake_minimum_required(VERSION 3.16)
project(BankManagementSystem VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bank_core
    src/Account.cpp
    src/Bank.cpp
    src/Client.cpp
    src/ConsoleMenu.cpp
    src/CurrentAccount.cpp
    src/FileStorage.cpp
    src/InputValidator.cpp
    src/SavingsAccount.cpp
    src/Transaction.cpp
    src/User.cpp
)

target_include_directories(bank_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MINGW OR CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bank_core PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(bank_core PRIVATE /W4)
endif()

add_executable(bank_app src/main.cpp)
target_link_libraries(bank_app PRIVATE bank_core)

enable_testing()
add_executable(bank_tests tests/test_bank.cpp)
target_link_libraries(bank_tests PRIVATE bank_core)
add_test(NAME BankTests COMMAND bank_tests)
