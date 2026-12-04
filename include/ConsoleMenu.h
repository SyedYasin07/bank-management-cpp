#ifndef CONSOLE_MENU_H
#define CONSOLE_MENU_H

#include "Bank.h"
#include "FileStorage.h"

#include <istream>
#include <ostream>

void runConsoleApp(Bank& bank,
                   const FileStorage& storage,
                   std::istream& in,
                   std::ostream& out);

#endif // CONSOLE_MENU_H
