#include "ConsoleMenu.h"

#include "StringUtils.h"
#include "TestRunner.h"

ConsoleMenu::ConsoleMenu(RoutingTable& table, std::istream& in, std::ostream& out)
    : table_(table), in_(in), out_(out), inputEnded_(false) {}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------
bool ConsoleMenu::readLine(const std::string& prompt, std::string& line) {
    out_ << prompt;
    out_.flush();
    if (!std::getline(in_, line)) {
        inputEnded_ = true;
        line.clear();
        out_ << '\n';
        return false;
    }
    line = StringUtils::trim(line);
    return true;
}

void ConsoleMenu::printResult(const OperationResult& result) {
    out_ << (result.success ? "[OK]    " : "[ERROR] ") << result.message << '\n';
}

void ConsoleMenu::waitForEnter() {
    std::string ignored;
    readLine("\nPress Enter to return to the menu...", ignored);
}

// ---------------------------------------------------------------------------
// Screens
// ---------------------------------------------------------------------------
void ConsoleMenu::printBanner() {
    out_ << "=================================================================\n"
         << "      IP ROUTING TABLE - LONGEST PREFIX MATCH (BINARY TRIE)\n"
         << "            SWE210 Data Structures and Algorithms\n"
         << "=================================================================\n";
}

void ConsoleMenu::printMenu() {
    out_ << "\n------------------------- MAIN MENU -----------------------------\n"
         << "  Routes stored: " << table_.size() << "   |   Trie nodes: " << table_.nodeCount() << '\n'
         << "-----------------------------------------------------------------\n"
         << "  1. Insert a Routing Entry\n"
         << "  2. Find Longest Prefix Match\n"
         << "  3. Delete a Routing Entry\n"
         << "  4. Update a Routing Entry\n"
         << "  5. Display Routing Table\n"
         << "  6. Display Trie Statistics\n"
         << "  7. Run Automatic Tests\n"
         << "  8. Exit\n"
         << "-----------------------------------------------------------------\n";
}

void ConsoleMenu::offerSampleData() {
    std::string answer;
    if (!readLine("Load a sample routing table for demonstration? (y/n): ", answer)) {
        return;
    }
    answer = StringUtils::toLower(answer);
    if (answer == "y" || answer == "yes") {
        table_.loadSampleRoutes();
        out_ << "Sample routing table loaded (" << table_.size() << " routes).\n";
    } else {
        out_ << "Starting with an empty routing table.\n";
    }
}

void ConsoleMenu::handleInsert() {
    out_ << "\n=== Insert a Routing Entry ===\n"
         << "Format: network in CIDR notation, e.g. 192.168.1.0/24 (prefix length 0-32).\n"
         << "Use next hop 0.0.0.0 for a directly connected network.\n";
    std::string cidr;
    std::string nextHop;
    std::string interfaceName;
    if (!readLine("Network (CIDR)        : ", cidr) || !readLine("Next hop (IPv4)       : ", nextHop) ||
        !readLine("Outgoing interface    : ", interfaceName)) {
        return;
    }
    printResult(table_.addRoute(cidr, nextHop, interfaceName));
}

void ConsoleMenu::handleLookup() {
    out_ << "\n=== Find Longest Prefix Match ===\n";
    if (table_.empty()) {
        out_ << "Note: the routing table is empty, so no route can match.\n";
    }
    std::string address;
    if (!readLine("Destination IPv4 address: ", address)) {
        return;
    }
    out_ << '\n';
    RoutingTable::printLookupDetails(out_, table_.lookup(address));
}

void ConsoleMenu::handleDelete() {
    out_ << "\n=== Delete a Routing Entry ===\n";
    if (table_.empty()) {
        out_ << "[ERROR] The routing table is empty. There is nothing to delete.\n";
        return;
    }
    std::string cidr;
    if (!readLine("Network to delete (CIDR): ", cidr)) {
        return;
    }
    printResult(table_.removeRoute(cidr));
}

void ConsoleMenu::handleUpdate() {
    out_ << "\n=== Update a Routing Entry ===\n";
    if (table_.empty()) {
        out_ << "[ERROR] The routing table is empty. There is nothing to update.\n";
        return;
    }
    std::string cidr;
    if (!readLine("Network to update (CIDR): ", cidr)) {
        return;
    }

    // Show the current values first so the user can keep any of them.
    const RoutingEntry* current = table_.findRoute(cidr);
    if (current == nullptr) {
        // Let RoutingTable produce the precise error (malformed vs. not found).
        printResult(table_.updateRoute(cidr, "0.0.0.0", "unchanged"));
        return;
    }
    const std::string currentNextHop = current->nextHop().toString();
    const std::string currentInterface = current->interfaceName();
    out_ << "Current: " << current->toString() << '\n'
         << "Press Enter to keep a value unchanged.\n";

    std::string nextHop;
    std::string interfaceName;
    if (!readLine("New next hop [" + currentNextHop + "]: ", nextHop) ||
        !readLine("New interface [" + currentInterface + "]: ", interfaceName)) {
        return;
    }
    if (nextHop.empty()) {
        nextHop = currentNextHop;
    }
    if (interfaceName.empty()) {
        interfaceName = currentInterface;
    }
    printResult(table_.updateRoute(cidr, nextHop, interfaceName));
}

void ConsoleMenu::handleDisplay() {
    out_ << "\n=== Routing Table ===\n";
    table_.printRoutingTable(out_);
}

void ConsoleMenu::handleStatistics() {
    out_ << "\n=== Trie Statistics ===\n";
    table_.printStatistics(out_);
}

void ConsoleMenu::handleRunTests() {
    out_ << "\n=== Automatic Tests ===\n"
         << "(Tests use their own tables; your routing table is not changed.)\n";
    TestRunner runner(out_);
    runner.runAll();
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------
void ConsoleMenu::run() {
    printBanner();
    offerSampleData();

    while (!inputEnded_) {
        printMenu();
        std::string choiceText;
        if (!readLine("Choose an option (1-8): ", choiceText)) {
            break;
        }

        int choice = 0;
        if (StringUtils::isAllDigits(choiceText) && choiceText.size() == 1) {
            choice = choiceText[0] - '0';
        }

        switch (choice) {
            case kInsert:     handleInsert(); break;
            case kLookup:     handleLookup(); break;
            case kDelete:     handleDelete(); break;
            case kUpdate:     handleUpdate(); break;
            case kDisplay:    handleDisplay(); break;
            case kStatistics: handleStatistics(); break;
            case kRunTests:   handleRunTests(); break;
            case kExit:
                out_ << "Goodbye.\n";
                return;
            default:
                out_ << "[ERROR] '" << choiceText << "' is not a valid option. Enter a number from 1 to 8.\n";
                continue;  // Show the menu again straight away.
        }
        waitForEnter();
    }
    out_ << "Input ended. Exiting.\n";
}
