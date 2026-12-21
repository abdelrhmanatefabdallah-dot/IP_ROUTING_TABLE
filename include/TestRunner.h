#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <ostream>
#include <string>
#include <vector>

#include "RoutingTable.h"

// Automatic test suite for the routing table.
//
// Every check prints: test name, input, expected output, actual output and
// PASS/FAIL. The ACTUAL output is always produced by running the real code.
// Each test builds its own RoutingTable, so tests never affect each other
// or the table the user is editing in the menu.
class TestRunner {
public:
    explicit TestRunner(std::ostream& out);

    // Runs every test and prints a summary. Returns true if all checks pass.
    bool runAll();

    int passedCount() const;
    int failedCount() const;

private:
    // Compares expected and actual text and records the outcome.
    void check(const std::string& title, const std::string& input, const std::string& expected,
               const std::string& actual);
    void beginTest(const std::string& id, const std::string& name);

    // Short text describing a lookup outcome, e.g. "10.1.2.0/24 via 10.0.0.3 on eth3".
    static std::string lookupText(const RoutingTable& table, const std::string& address);
    static std::string boolText(bool value);

    // The 16 required test cases.
    void testInsertSingleRoute();
    void testExactNetworkMatch();
    void testMultipleMatchingPrefixes();
    void testLongestPrefixIsSelected();
    void testNoMatchingRoute();
    void testDefaultRoute();
    void testHostRoute();
    void testOverlappingPrefixes();
    void testDeleteRoute();
    void testDeleteRouteWithChildren();
    void testUpdateRoute();
    void testDuplicatePrefix();
    void testInvalidIPv4Addresses();
    void testInvalidCidr();
    void testEmptyTable();
    void testMultipleEntries();

    // Additional robustness tests.
    void testDeleteEdgeCases();
    void testBoundaryAddresses();
    void testDisplayOrder();
    void testRandomizedAgainstLinearScan();

    // Not a pass/fail test: walks through a realistic routing table.
    void runRealisticDemo();

    std::ostream& out_;
    int passed_;
    int failed_;
    std::vector<std::string> failedChecks_;
    std::string currentTestId_;
};

#endif  // TEST_RUNNER_H
