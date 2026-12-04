#include "Bank.h"
#include "ConsoleMenu.h"
#include "FileStorage.h"

#include <iostream>

int main() {
    Bank bank;
    FileStorage storage("data");
    runConsoleApp(bank, storage, std::cin, std::cout);
    return 0;
}
