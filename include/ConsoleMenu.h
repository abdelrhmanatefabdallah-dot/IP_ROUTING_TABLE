#ifndef CONSOLE_MENU_H
#define CONSOLE_MENU_H

#include <istream>
#include <ostream>
#include <string>

#include "RoutingTable.h"

// Text-based user interface. It only reads input, calls RoutingTable and
// prints results; it contains no routing logic of its own.
class ConsoleMenu {
public:
    ConsoleMenu(RoutingTable& table, std::istream& in, std::ostream& out);

    // Shows the menu until the user chooses Exit (or input ends).
    void run();

private:
    enum MenuOption {
        kInsert = 1,
        kLookup = 2,
        kDelete = 3,
        kUpdate = 4,
        kDisplay = 5,
        kStatistics = 6,
        kRunTests = 7,
        kExit = 8
    };

    void printBanner();
    void printMenu();
    void offerSampleData();

    void handleInsert();
    void handleLookup();
    void handleDelete();
    void handleUpdate();
    void handleDisplay();
    void handleStatistics();
    void handleRunTests();

    // Reads one line. Returns false when the input stream has ended (Ctrl+D / Ctrl+Z).
    bool readLine(const std::string& prompt, std::string& line);
    void printResult(const OperationResult& result);
    void waitForEnter();

    RoutingTable& table_;
    std::istream& in_;
    std::ostream& out_;
    bool inputEnded_;
};

#endif  // CONSOLE_MENU_H
