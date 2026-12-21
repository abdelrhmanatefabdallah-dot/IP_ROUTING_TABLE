// IP Routing Table (Longest Prefix Match) using a Binary Trie
// SWE210 Data Structures and Algorithms - Project 24
//
// Usage:
//   routing_table           start the interactive menu
//   routing_table --test    run the automatic tests only (exit code 0 = all passed)
//   routing_table --help    show this help

#include <iostream>
#include <string>

#include "ConsoleMenu.h"
#include "RoutingTable.h"
#include "TestRunner.h"

int main(int argc, char* argv[]) {
    if (argc > 1) {
        const std::string option = argv[1];
        if (option == "--test") {
            TestRunner runner(std::cout);
            return runner.runAll() ? 0 : 1;
        }
        if (option == "--help") {
            std::cout << "Usage: " << argv[0] << " [--test | --help]\n"
                      << "  (no option)  start the interactive menu\n"
                      << "  --test       run the automatic tests and exit\n";
            return 0;
        }
        std::cerr << "Unknown option '" << option << "'. Use --help.\n";
        return 2;
    }

    RoutingTable table;
    ConsoleMenu menu(table, std::cin, std::cout);
    menu.run();
    return 0;
}
