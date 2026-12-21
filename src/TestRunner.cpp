#include "TestRunner.h"

#include <algorithm>
#include <cstdint>
#include <random>

namespace {

const char* const kLine =
    "==========================================================================";

}  // namespace

TestRunner::TestRunner(std::ostream& out) : out_(out), passed_(0), failed_(0) {}

int TestRunner::passedCount() const {
    return passed_;
}

int TestRunner::failedCount() const {
    return failed_;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
void TestRunner::beginTest(const std::string& id, const std::string& name) {
    currentTestId_ = id;
    out_ << '\n' << kLine << '\n' << id << ": " << name << '\n' << kLine << '\n';
}

void TestRunner::check(const std::string& title, const std::string& input,
                       const std::string& expected, const std::string& actual) {
    const bool pass = (expected == actual);
    out_ << "  Check    : " << title << '\n'
         << "  Input    : " << input << '\n'
         << "  Expected : " << expected << '\n'
         << "  Actual   : " << actual << '\n'
         << "  Result   : " << (pass ? "PASS" : "FAIL") << "\n\n";
    if (pass) {
        ++passed_;
    } else {
        ++failed_;
        failedChecks_.push_back(currentTestId_ + " - " + title);
    }
}

std::string TestRunner::lookupText(const RoutingTable& table, const std::string& address) {
    const LookupResult result = table.lookup(address);
    if (!result.validInput) {
        return "Invalid input";
    }
    if (!result.found) {
        return "No matching route found.";
    }
    return result.route.toString();
}

std::string TestRunner::boolText(bool value) {
    return value ? "true" : "false";
}

// ---------------------------------------------------------------------------
// Required test cases 1 - 16
// ---------------------------------------------------------------------------
void TestRunner::testInsertSingleRoute() {
    beginTest("TEST 01", "Insert a single route");
    RoutingTable table;
    const OperationResult result = table.addRoute("10.0.0.0/8", "10.255.0.1", "eth1");
    check("Insert succeeds and the table holds one route",
          "insert 10.0.0.0/8 next hop 10.255.0.1 interface eth1",
          "success=true, routes=1, stored=10.0.0.0/8 via 10.255.0.1 on eth1",
          "success=" + boolText(result.success) + ", routes=" + std::to_string(table.size()) +
              ", stored=" +
              (table.findRoute("10.0.0.0/8") ? table.findRoute("10.0.0.0/8")->toString() : "none"));
    check("A /8 prefix creates exactly 8 nodes below the root",
          "trie node count after inserting 10.0.0.0/8", "9", std::to_string(table.nodeCount()));
}

void TestRunner::testExactNetworkMatch() {
    beginTest("TEST 02", "Search for an exact network address");
    RoutingTable table;
    table.addRoute("192.168.1.0/24", "0.0.0.0", "eth7");
    check("Network address itself matches its own prefix", "lookup 192.168.1.0",
          "192.168.1.0/24 directly connected on eth7", lookupText(table, "192.168.1.0"));
    check("Last address of the network also matches", "lookup 192.168.1.255",
          "192.168.1.0/24 directly connected on eth7", lookupText(table, "192.168.1.255"));
}

void TestRunner::testMultipleMatchingPrefixes() {
    beginTest("TEST 03", "Address that matches several prefixes");
    RoutingTable table;
    table.addRoute("10.0.0.0/8", "10.255.0.1", "ethA");
    table.addRoute("10.1.0.0/16", "10.255.1.1", "ethB");
    table.addRoute("10.1.2.0/24", "10.255.2.1", "ethC");
    table.addRoute("192.168.0.0/16", "192.168.255.1", "ethD");

    const LookupResult result = table.lookup("10.1.2.50");
    std::string matches;
    for (const RoutingEntry& entry : result.trace.matchesOnPath) {
        matches += (matches.empty() ? "" : ", ") + entry.prefix().toString();
    }
    check("All matching prefixes are met along ONE root-to-leaf walk",
          "routes 10/8, 10.1/16, 10.1.2/24, 192.168/16; lookup 10.1.2.50",
          "10.0.0.0/8, 10.1.0.0/16, 10.1.2.0/24", matches);
    check("The unrelated prefix 192.168.0.0/16 is never visited", "same lookup",
          "3 matches on path", std::to_string(result.trace.matchesOnPath.size()) + " matches on path");
}

void TestRunner::testLongestPrefixIsSelected() {
    beginTest("TEST 04", "The longest matching prefix is selected");
    RoutingTable table;
    table.addRoute("10.0.0.0/8", "10.255.0.1", "ethA");
    table.addRoute("10.1.0.0/16", "10.255.1.1", "ethB");
    table.addRoute("10.1.2.0/24", "10.255.2.1", "ethC");
    table.addRoute("192.168.0.0/16", "192.168.255.1", "ethD");

    check("/24 wins over /16 and /8 (example from the assignment)", "lookup 10.1.2.50",
          "10.1.2.0/24 via 10.255.2.1 on ethC", lookupText(table, "10.1.2.50"));
    check("Outside the /24 but inside the /16", "lookup 10.1.99.1",
          "10.1.0.0/16 via 10.255.1.1 on ethB", lookupText(table, "10.1.99.1"));
    check("Only the /8 matches", "lookup 10.200.0.1", "10.0.0.0/8 via 10.255.0.1 on ethA",
          lookupText(table, "10.200.0.1"));
    check("Interface D network", "lookup 192.168.44.3",
          "192.168.0.0/16 via 192.168.255.1 on ethD", lookupText(table, "192.168.44.3"));
}

void TestRunner::testNoMatchingRoute() {
    beginTest("TEST 05", "Address with no matching route");
    RoutingTable table;
    table.addRoute("10.0.0.0/8", "10.255.0.1", "eth1");
    table.addRoute("192.168.0.0/16", "192.168.255.1", "eth2");
    check("Address outside every prefix (no default route)", "lookup 11.0.0.1",
          "No matching route found.", lookupText(table, "11.0.0.1"));
    check("Address sharing the first bits but not the whole prefix", "lookup 192.169.0.1",
          "No matching route found.", lookupText(table, "192.169.0.1"));
}

void TestRunner::testDefaultRoute() {
    beginTest("TEST 06", "Default route 0.0.0.0/0");
    RoutingTable table;
    table.addRoute("10.0.0.0/8", "10.255.0.1", "eth1");
    const std::size_t nodesBefore = table.nodeCount();
    const OperationResult result = table.addRoute("0.0.0.0/0", "203.0.113.1", "eth0");

    check("Default route is accepted", "insert 0.0.0.0/0 via 203.0.113.1 eth0", "true",
          boolText(result.success));
    check("The default route is stored in the ROOT (no new node)", "node count before vs after",
          std::to_string(nodesBefore), std::to_string(table.nodeCount()));
    check("Unknown destinations use the default route", "lookup 8.8.8.8",
          "0.0.0.0/0 via 203.0.113.1 on eth0", lookupText(table, "8.8.8.8"));
    check("A more specific route still wins over the default", "lookup 10.5.5.5",
          "10.0.0.0/8 via 10.255.0.1 on eth1", lookupText(table, "10.5.5.5"));
    check("Default route alone matches 255.255.255.255", "lookup 255.255.255.255",
          "0.0.0.0/0 via 203.0.113.1 on eth0", lookupText(table, "255.255.255.255"));
}

void TestRunner::testHostRoute() {
    beginTest("TEST 07", "/32 host routes");
    RoutingTable table;
    table.addRoute("10.1.2.0/24", "10.255.2.1", "eth3");
    table.addRoute("10.1.2.200/32", "10.255.3.1", "eth4");

    const LookupResult result = table.lookup("10.1.2.200");
    check("The exact host uses the /32 route", "lookup 10.1.2.200",
          "10.1.2.200/32 via 10.255.3.1 on eth4", lookupText(table, "10.1.2.200"));
    check("The walk reads all 32 bits for a /32 match", "bits examined for 10.1.2.200", "32",
          std::to_string(result.trace.bitsExamined));
    check("Neighbour host falls back to the /24", "lookup 10.1.2.201",
          "10.1.2.0/24 via 10.255.2.1 on eth3", lookupText(table, "10.1.2.201"));
    check("Maximum trie depth equals 32", "statistics after inserting a /32", "32",
          std::to_string(table.getStatistics().maxDepth));
}

void TestRunner::testOverlappingPrefixes() {
    beginTest("TEST 08", "Overlapping prefixes inserted longest-first");
    RoutingTable table;
    // Reverse order on purpose: the result must not depend on insertion order.
    table.addRoute("10.1.2.0/24", "10.255.2.1", "ethC");
    table.addRoute("10.1.0.0/16", "10.255.1.1", "ethB");
    table.addRoute("10.0.0.0/8", "10.255.0.1", "ethA");

    check("Shorter prefixes reuse the existing path (no new nodes)",
          "node count after inserting /24, /16, /8 on the same path", "25",
          std::to_string(table.nodeCount()));
    check("All three routes are stored", "route count", "3", std::to_string(table.size()));
    check("Longest match still /24", "lookup 10.1.2.9", "10.1.2.0/24 via 10.255.2.1 on ethC",
          lookupText(table, "10.1.2.9"));
    check("Middle prefix /16", "lookup 10.1.3.9", "10.1.0.0/16 via 10.255.1.1 on ethB",
          lookupText(table, "10.1.3.9"));
    check("Shortest prefix /8", "lookup 10.2.3.9", "10.0.0.0/8 via 10.255.0.1 on ethA",
          lookupText(table, "10.2.3.9"));
}

void TestRunner::testDeleteRoute() {
    beginTest("TEST 09", "Delete a route");
    RoutingTable table;
    table.addRoute("10.0.0.0/8", "10.255.0.1", "eth1");
    table.addRoute("192.168.0.0/16", "192.168.255.1", "eth2");
    const OperationResult result = table.removeRoute("192.168.0.0/16");

    check("Delete succeeds", "delete 192.168.0.0/16", "true", boolText(result.success));
    check("Deleted network no longer matches", "lookup 192.168.5.5", "No matching route found.",
          lookupText(table, "192.168.5.5"));
    check("Other routes are preserved", "lookup 10.9.9.9", "10.0.0.0/8 via 10.255.0.1 on eth1",
          lookupText(table, "10.9.9.9"));
    check("The 16 nodes of the deleted branch are freed (25 -> 9)", "node count after delete", "9",
          std::to_string(table.nodeCount()));
}

void TestRunner::testDeleteRouteWithChildren() {
    beginTest("TEST 10", "Delete a route whose node has children");
    RoutingTable table;
    table.addRoute("10.0.0.0/8", "10.255.0.1", "ethA");
    table.addRoute("10.1.0.0/16", "10.255.1.1", "ethB");
    table.addRoute("10.1.2.0/24", "10.255.2.1", "ethC");

    table.removeRoute("10.1.0.0/16");
    check("Address that used the /16 now falls back to the /8", "delete 10.1.0.0/16; lookup 10.1.99.1",
          "10.0.0.0/8 via 10.255.0.1 on ethA", lookupText(table, "10.1.99.1"));
    check("The /24 below the deleted node still works", "lookup 10.1.2.50",
          "10.1.2.0/24 via 10.255.2.1 on ethC", lookupText(table, "10.1.2.50"));
    check("No node is freed: the /16 node is still on the path of the /24",
          "node count after deleting the /16", "25", std::to_string(table.nodeCount()));

    table.removeRoute("10.1.2.0/24");
    check("Deleting the /24 frees the 16 nodes below the /8 (25 -> 9)",
          "delete 10.1.2.0/24; node count", "9", std::to_string(table.nodeCount()));
    check("The /8 is still intact", "lookup 10.1.2.50", "10.0.0.0/8 via 10.255.0.1 on ethA",
          lookupText(table, "10.1.2.50"));
}

void TestRunner::testUpdateRoute() {
    beginTest("TEST 11", "Update an existing route");
    RoutingTable table;
    table.addRoute("10.1.0.0/16", "10.255.1.1", "eth2");
    const std::size_t nodesBefore = table.nodeCount();
    const OperationResult result = table.updateRoute("10.1.0.0/16", "10.9.9.9", "eth9");

    check("Update succeeds", "update 10.1.0.0/16 -> next hop 10.9.9.9, interface eth9", "true",
          boolText(result.success));
    check("Lookups use the new next hop and interface", "lookup 10.1.4.4",
          "10.1.0.0/16 via 10.9.9.9 on eth9", lookupText(table, "10.1.4.4"));
    check("Route count and trie shape are unchanged", "routes / nodes after update",
          "1 / " + std::to_string(nodesBefore),
          std::to_string(table.size()) + " / " + std::to_string(table.nodeCount()));
    check("Updating a prefix that does not exist fails", "update 10.2.0.0/16", "false",
          boolText(table.updateRoute("10.2.0.0/16", "10.9.9.9", "eth9").success));
    check("Update with an invalid next hop fails and keeps the old data",
          "update 10.1.0.0/16 next hop 10.9.9.300", "false; 10.1.0.0/16 via 10.9.9.9 on eth9",
          boolText(table.updateRoute("10.1.0.0/16", "10.9.9.300", "eth1").success) + "; " +
              lookupText(table, "10.1.0.1"));
}

void TestRunner::testDuplicatePrefix() {
    beginTest("TEST 12", "Insert a duplicate prefix");
    RoutingTable table;
    table.addRoute("172.16.0.0/12", "172.31.255.1", "eth5");
    const OperationResult duplicate = table.addRoute("172.16.0.0/12", "1.1.1.1", "eth9");

    check("Second insert of the same prefix is rejected", "insert 172.16.0.0/12 twice", "false",
          boolText(duplicate.success));
    check("Error message tells the user to use Update", "message of the second insert",
          "contains 'already exists'",
          duplicate.message.find("already exists") != std::string::npos ? "contains 'already exists'"
                                                                       : duplicate.message);
    check("Original route is kept and not duplicated", "route count / lookup 172.20.0.1",
          "1 / 172.16.0.0/12 via 172.31.255.1 on eth5",
          std::to_string(table.size()) + " / " + lookupText(table, "172.20.0.1"));
}

void TestRunner::testInvalidIPv4Addresses() {
    beginTest("TEST 13", "Invalid IPv4 addresses are rejected");
    RoutingTable table;
    table.addRoute("0.0.0.0/0", "203.0.113.1", "eth0");

    const std::vector<std::string> invalidAddresses = {
        "256.1.1.1", "1.2.3",   "1.2.3.4.5", "a.b.c.d",   "1..2.3",  "01.2.3.4",
        "",          "   ",     "1.2.3.-4",  "1.2.3.4 5", "1.2.3.4.", ".1.2.3",
        "1.2.3.1000", "999.999.999.999"};
    for (const std::string& address : invalidAddresses) {
        check("Malformed address rejected without crashing", "lookup \"" + address + "\"",
              "Invalid input", lookupText(table, address));
    }
    check("Leading/trailing spaces are tolerated", "lookup \"  10.0.0.1  \"",
          "0.0.0.0/0 via 203.0.113.1 on eth0", lookupText(table, "  10.0.0.1  "));
    check("Invalid next hop is rejected on insert", "insert 10.0.0.0/8 next hop 10.0.0",
          "false", boolText(table.addRoute("10.0.0.0/8", "10.0.0", "eth1").success));
    check("Invalid interface name is rejected", "insert 10.0.0.0/8 interface \"eth 1\"", "false",
          boolText(table.addRoute("10.0.0.0/8", "10.0.0.1", "eth 1").success));
    check("Empty interface name is rejected", "insert 10.0.0.0/8 interface \"\"", "false",
          boolText(table.addRoute("10.0.0.0/8", "10.0.0.1", "").success));
    check("Nothing invalid was stored", "route count", "1", std::to_string(table.size()));
}

void TestRunner::testInvalidCidr() {
    beginTest("TEST 14", "Invalid CIDR values are rejected");
    RoutingTable table;
    const std::vector<std::string> invalidCidrs = {
        "10.0.0.0/33", "10.0.0.0/-1", "10.0.0.0",    "10.0.0.0/",    "10.0.0.0/abc",
        "10.0.0.0/8/8", "10.0.0.0/008", "10.0.0.0/08", "/8",          "300.0.0.0/8",
        "10.1.2.3/8",  "192.168.1.1/24"};
    for (const std::string& cidr : invalidCidrs) {
        check("Insert rejected", "insert \"" + cidr + "\"", "false",
              boolText(table.addRoute(cidr, "10.0.0.1", "eth1").success));
    }
    const OperationResult hostBits = table.addRoute("10.1.2.3/8", "10.0.0.1", "eth1");
    check("Host bits set: message suggests the correct network", "insert 10.1.2.3/8",
          "suggests 10.0.0.0/8",
          hostBits.message.find("Did you mean 10.0.0.0/8?") != std::string::npos
              ? "suggests 10.0.0.0/8"
              : hostBits.message);
    check("Delete with an invalid CIDR is rejected", "delete \"10.0.0.0/40\"", "false",
          boolText(table.removeRoute("10.0.0.0/40").success));
    check("Boundary lengths /0 and /32 are valid", "insert 0.0.0.0/0 and 1.2.3.4/32", "true true",
          boolText(table.addRoute("0.0.0.0/0", "10.0.0.1", "eth1").success) + " " +
              boolText(table.addRoute("1.2.3.4/32", "10.0.0.1", "eth1").success));
    check("Only the two valid routes were stored", "route count", "2", std::to_string(table.size()));
}

void TestRunner::testEmptyTable() {
    beginTest("TEST 15", "Operations on an empty routing table");
    RoutingTable table;
    check("Lookup in an empty table", "lookup 10.0.0.1", "No matching route found.",
          lookupText(table, "10.0.0.1"));
    const OperationResult removal = table.removeRoute("10.0.0.0/8");
    check("Delete in an empty table fails gracefully", "delete 10.0.0.0/8",
          "false: The routing table is empty. There is nothing to delete.",
          boolText(removal.success) + ": " + removal.message);
    check("Update in an empty table fails gracefully", "update 10.0.0.0/8", "false",
          boolText(table.updateRoute("10.0.0.0/8", "10.0.0.1", "eth1").success));
    const TrieStatistics stats = table.getStatistics();
    check("Statistics of an empty trie", "routes / nodes / max depth", "0 / 1 / 0",
          std::to_string(stats.routeCount) + " / " + std::to_string(stats.nodeCount) + " / " +
              std::to_string(stats.maxDepth));
    check("Displaying an empty table", "getAllRoutes().size()", "0",
          std::to_string(table.getAllRoutes().size()));
}

void TestRunner::testMultipleEntries() {
    beginTest("TEST 16", "Many routing entries (sample enterprise table)");
    RoutingTable table;
    table.loadSampleRoutes();
    check("All 9 sample routes were inserted", "loadSampleRoutes()", "9", std::to_string(table.size()));

    struct Case {
        const char* address;
        const char* expected;
    };
    const Case cases[] = {
        {"10.1.2.50", "10.1.2.0/24 via 10.255.2.1 on eth3"},
        {"10.1.2.200", "10.1.2.200/32 via 10.255.3.1 on eth4"},
        {"10.1.2.201", "10.1.2.0/24 via 10.255.2.1 on eth3"},
        {"10.1.7.7", "10.1.0.0/16 via 10.255.1.1 on eth2"},
        {"10.99.0.1", "10.0.0.0/8 via 10.255.0.1 on eth1"},
        {"172.20.5.5", "172.16.0.0/12 via 172.31.255.1 on eth5"},
        {"172.32.0.1", "0.0.0.0/0 via 203.0.113.1 on eth0"},
        {"192.168.1.77", "192.168.1.0/24 directly connected on eth7"},
        {"192.168.50.1", "192.168.0.0/16 via 192.168.255.1 on eth6"},
        {"203.0.113.2", "203.0.113.0/30 directly connected on eth0"},
        {"203.0.113.9", "0.0.0.0/0 via 203.0.113.1 on eth0"},
        {"8.8.8.8", "0.0.0.0/0 via 203.0.113.1 on eth0"},
    };
    for (const Case& testCase : cases) {
        check("Correct route chosen", std::string("lookup ") + testCase.address, testCase.expected,
              lookupText(table, testCase.address));
    }
}

// ---------------------------------------------------------------------------
// Additional robustness tests
// ---------------------------------------------------------------------------
void TestRunner::testDeleteEdgeCases() {
    beginTest("EXTRA A", "Deletion edge cases and memory clean-up");
    RoutingTable table;
    table.addRoute("10.1.2.0/24", "10.255.2.1", "eth3");

    check("Deleting a prefix that is only a PATH node fails (nothing removed)",
          "delete 10.1.0.0/16 when only 10.1.2.0/24 exists", "false / routes=1 / nodes=25",
          boolText(table.removeRoute("10.1.0.0/16").success) +
              " / routes=" + std::to_string(table.size()) +
              " / nodes=" + std::to_string(table.nodeCount()));
    check("Deleting a prefix that was never inserted fails", "delete 172.16.0.0/12", "false",
          boolText(table.removeRoute("172.16.0.0/12").success));
    // Two separate statements: the order of evaluation inside one expression is unspecified.
    const bool firstDelete = table.removeRoute("10.1.2.0/24").success;
    const bool secondDelete = table.removeRoute("10.1.2.0/24").success;
    check("Deleting the same route twice: second time fails", "delete 10.1.2.0/24 twice",
          "true false", boolText(firstDelete) + " " + boolText(secondDelete));

    table.loadSampleRoutes();
    for (const RoutingEntry& entry : table.getAllRoutes()) {
        table.removeRoute(entry.prefix().toString());
    }
    const TrieStatistics stats = table.getStatistics();
    check("After deleting every route only the root is left (no leaked nodes)",
          "load 9 sample routes, delete them all; routes / nodes / empty leaves", "0 / 1 / 0",
          std::to_string(stats.routeCount) + " / " + std::to_string(stats.nodeCount) + " / " +
              std::to_string(stats.uselessNodeCount));
}

void TestRunner::testBoundaryAddresses() {
    beginTest("EXTRA B", "Boundary addresses");
    RoutingTable table;
    table.addRoute("0.0.0.0/32", "10.0.0.1", "eth1");
    table.addRoute("255.255.255.255/32", "10.0.0.2", "eth2");
    table.addRoute("128.0.0.0/1", "10.0.0.3", "eth3");
    check("Lowest address 0.0.0.0", "lookup 0.0.0.0", "0.0.0.0/32 via 10.0.0.1 on eth1",
          lookupText(table, "0.0.0.0"));
    check("Highest address 255.255.255.255 (longer /32 beats /1)", "lookup 255.255.255.255",
          "255.255.255.255/32 via 10.0.0.2 on eth2", lookupText(table, "255.255.255.255"));
    check("/1 covers the upper half of the address space", "lookup 128.0.0.0",
          "128.0.0.0/1 via 10.0.0.3 on eth3", lookupText(table, "128.0.0.0"));
    check("0.0.0.1 is not covered by 0.0.0.0/32", "lookup 0.0.0.1", "No matching route found.",
          lookupText(table, "0.0.0.1"));
}

void TestRunner::testDisplayOrder() {
    beginTest("EXTRA C", "Display order of the routing table");
    RoutingTable table;
    table.addRoute("192.168.0.0/16", "10.0.0.1", "eth1");
    table.addRoute("10.1.0.0/16", "10.0.0.1", "eth1");
    table.addRoute("0.0.0.0/0", "10.0.0.1", "eth1");
    table.addRoute("10.0.0.0/8", "10.0.0.1", "eth1");
    std::string order;
    for (const RoutingEntry& entry : table.getAllRoutes()) {
        order += (order.empty() ? "" : ", ") + entry.prefix().toString();
    }
    check("Pre-order traversal lists routes sorted, shorter prefix first",
          "insert 192.168/16, 10.1/16, 0/0, 10/8 (random order)",
          "0.0.0.0/0, 10.0.0.0/8, 10.1.0.0/16, 192.168.0.0/16", order);
}

void TestRunner::testRandomizedAgainstLinearScan() {
    beginTest("EXTRA D", "Randomized cross-check against a brute-force linear search");
    out_ << "  A plain vector + linear scan is used ONLY here, as an independent 'answer key'.\n"
         << "  The routing table itself always uses the Binary Trie.\n\n";

    std::mt19937 generator(20261217u);  // fixed seed -> repeatable results
    std::uniform_int_distribution<std::uint32_t> anyAddress(0u, 0xFFFFFFFFu);
    std::uniform_int_distribution<int> anyLength(0, 32);

    RoutingTable table;
    std::vector<RoutingEntry> reference;  // answer key

    const int routesToInsert = 3000;
    for (int i = 0; i < routesToInsert; ++i) {
        const int length = (i % 3 == 0) ? anyLength(generator) : 8 + 4 * (i % 7);  // mix of lengths
        const std::uint32_t network = anyAddress(generator) & Prefix::maskForLength(length);
        const std::string cidr = IPv4Address(network).toString() + "/" + std::to_string(length);
        const std::string nextHop = IPv4Address(anyAddress(generator) | 1u).toString();
        const std::string interfaceName = "eth" + std::to_string(i % 16);
        if (table.addRoute(cidr, nextHop, interfaceName).success) {
            reference.push_back(*table.findRoute(cidr));
        }
    }

    // Brute force: check every route and keep the longest one that contains the address.
    auto linearLongestMatch = [&reference](const IPv4Address& address) -> std::string {
        const RoutingEntry* best = nullptr;
        for (const RoutingEntry& entry : reference) {
            if (entry.prefix().contains(address) &&
                (best == nullptr || entry.prefix().length() > best->prefix().length())) {
                best = &entry;
            }
        }
        return best == nullptr ? "No matching route found." : best->toString();
    };

    auto compareLookups = [&](int lookups) -> int {
        int mismatches = 0;
        for (int i = 0; i < lookups; ++i) {
            std::uint32_t value = anyAddress(generator);
            // Half of the lookups land inside a stored prefix, so long matches are exercised.
            if (i % 2 == 0 && !reference.empty()) {
                const Prefix& prefix = reference[value % reference.size()].prefix();
                value = prefix.network().toUInt() | (anyAddress(generator) & ~Prefix::maskForLength(prefix.length()));
            }
            const IPv4Address address(value);
            if (lookupText(table, address.toString()) != linearLongestMatch(address)) {
                ++mismatches;
            }
        }
        return mismatches;
    };

    check("Trie size equals reference size after random inserts",
          std::to_string(routesToInsert) + " random inserts (duplicates rejected)",
          std::to_string(reference.size()), std::to_string(table.size()));
    check("Trie answers equal brute-force answers", "20000 random lookups", "0 mismatches",
          std::to_string(compareLookups(20000)) + " mismatches");

    // Delete every second route, then compare again.
    std::vector<RoutingEntry> kept;
    for (std::size_t i = 0; i < reference.size(); ++i) {
        if (i % 2 == 0) {
            table.removeRoute(reference[i].prefix().toString());
        } else {
            kept.push_back(reference[i]);
        }
    }
    reference = kept;
    check("Trie answers still correct after deleting half of the routes", "20000 random lookups",
          "0 mismatches", std::to_string(compareLookups(20000)) + " mismatches");

    const TrieStatistics stats = table.getStatistics();
    check("O(1) node counter matches a full traversal; no empty leaves remain",
          "nodeCount() vs computeStatistics()",
          std::to_string(stats.nodeCount) + " nodes, 0 empty leaves",
          std::to_string(table.nodeCount()) + " nodes, " + std::to_string(stats.uselessNodeCount) +
              " empty leaves");
    check("Maximum depth never exceeds 32", "statistics.maxDepth <= 32", "true",
          boolText(stats.maxDepth <= IPv4Address::kBitCount));
}

// ---------------------------------------------------------------------------
// Realistic walk-through (informational)
// ---------------------------------------------------------------------------
void TestRunner::runRealisticDemo() {
    out_ << '\n' << kLine << "\nREALISTIC EXAMPLE: how the router chooses a route\n" << kLine << "\n\n";
    RoutingTable table;
    table.loadSampleRoutes();
    table.printRoutingTable(out_);

    const char* destinations[] = {"10.1.2.50", "10.1.2.200", "10.77.1.1", "192.168.1.77", "8.8.8.8"};
    for (const char* destination : destinations) {
        out_ << "\n--- Packet to " << destination << " ---\n";
        RoutingTable::printLookupDetails(out_, table.lookup(destination));
    }
    out_ << '\n';
    table.printStatistics(out_);
}

// ---------------------------------------------------------------------------
bool TestRunner::runAll() {
    passed_ = 0;
    failed_ = 0;
    failedChecks_.clear();

    out_ << kLine << "\n           AUTOMATIC TESTS - IP Routing Table (Binary Trie)\n" << kLine << '\n';

    testInsertSingleRoute();
    testExactNetworkMatch();
    testMultipleMatchingPrefixes();
    testLongestPrefixIsSelected();
    testNoMatchingRoute();
    testDefaultRoute();
    testHostRoute();
    testOverlappingPrefixes();
    testDeleteRoute();
    testDeleteRouteWithChildren();
    testUpdateRoute();
    testDuplicatePrefix();
    testInvalidIPv4Addresses();
    testInvalidCidr();
    testEmptyTable();
    testMultipleEntries();
    testDeleteEdgeCases();
    testBoundaryAddresses();
    testDisplayOrder();
    testRandomizedAgainstLinearScan();

    runRealisticDemo();

    out_ << '\n' << kLine << "\nTEST SUMMARY\n" << kLine << '\n'
         << "Checks passed: " << passed_ << '\n'
         << "Checks failed: " << failed_ << '\n';
    for (const std::string& name : failedChecks_) {
        out_ << "  FAILED: " << name << '\n';
    }
    out_ << (failed_ == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return failed_ == 0;
}
