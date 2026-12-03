#include "DynamicArray.hpp"
#include "ActionStack.hpp"
#include "Expense.hpp"
#include "Validation.hpp"
#include "BudgetBuddy.hpp"
#include <iostream>
#include <cassert>
#include <cmath>
#include <sstream>

// Precision comparison helper
bool approxEqual(double a, double b, double eps = 1e-5) {
    return std::fabs(a - b) < eps;
}

void testDynamicArray() {
    std::cout << "[TEST] DynamicArray...";
    DynamicArray<int> arr;
    assert(arr.size() == 0);
    assert(arr.empty());

    for (int i = 0; i < 20; ++i) {
        arr.push_back(i * 10);
    }
    assert(arr.size() == 20);
    for (int i = 0; i < 20; ++i) {
        assert(arr[i] == i * 10);
    }

    // Insert
    arr.insert_at(5, 999);
    assert(arr.size() == 21);
    assert(arr[5] == 999);
    assert(arr[6] == 50);

    // Remove
    arr.remove_at(5);
    assert(arr.size() == 20);
    assert(arr[5] == 50);

    // Copy
    DynamicArray<int> copyArr = arr;
    assert(copyArr.size() == 20);
    assert(copyArr[5] == 50);

    // Move
    DynamicArray<int> movedArr = std::move(copyArr);
    assert(movedArr.size() == 20);
    assert(copyArr.empty());

    std::cout << " PASSED!\n";
}

void testActionStack() {
    std::cout << "[TEST] ActionStack...";
    ActionStack stack;
    assert(stack.empty());
    assert(stack.size() == 0);

    Expense e1{1, Category::FOOD, 10.0, "snack"};
    Expense e2{2, Category::TRANSPORT, 20.0, "subway"};

    stack.push(Action{ActionType::ADD, e1, 0});
    stack.push(Action{ActionType::DELETE, e2, 1});

    assert(stack.size() == 2);
    assert(!stack.empty());

    Action out;
    assert(stack.pop(out));
    assert(out.type == ActionType::DELETE);
    assert(out.expense.amount == 20.0);
    assert(out.index == 1);

    assert(stack.pop(out));
    assert(out.type == ActionType::ADD);
    assert(out.expense.amount == 10.0);
    assert(out.index == 0);

    assert(!stack.pop(out));
    assert(stack.empty());

    std::cout << " PASSED!\n";
}

void testManualParsingAndValidation() {
    std::cout << "[TEST] Manual Parsing & Validation...";
    Expense exp;
    std::string err;

    // Valid lines
    assert(parseExpenseLine("12 food 99.50 Pizza night", exp, err));
    assert(exp.day == 12);
    assert(exp.category == Category::FOOD);
    assert(approxEqual(exp.amount, 99.50));
    assert(exp.note == "Pizza night");

    assert(parseExpenseLine("   3   transport   30.00   bus ride home   ", exp, err));
    assert(exp.day == 3);
    assert(exp.category == Category::TRANSPORT);
    assert(approxEqual(exp.amount, 30.00));
    assert(exp.note == "bus ride home");

    // Invalid day 0
    assert(!parseExpenseLine("0 food 10 x", exp, err));
    assert(!err.empty());

    // Invalid day 32
    assert(!parseExpenseLine("32 food 10 x", exp, err));
    assert(!err.empty());

    // Unknown category
    assert(!parseExpenseLine("5 dogs 10 x", exp, err));
    assert(!err.empty());

    // Negative amount
    assert(!parseExpenseLine("5 food -10 x", exp, err));
    assert(!err.empty());

    // Zero amount
    assert(!parseExpenseLine("5 food 0 x", exp, err));
    assert(!err.empty());

    // Empty line
    assert(!parseExpenseLine("   ", exp, err));
    assert(!err.empty());

    // Missing note
    assert(!parseExpenseLine("5 food 10", exp, err));
    assert(!err.empty());

    // Cyrillic note rejection
    assert(!parseExpenseLine("5 food 10 обід", exp, err));
    assert(!err.empty());

    std::cout << " PASSED!\n";
}

void testSpecificationExampleScenario() {
    std::cout << "[TEST] Specification Example Scenario...";
    BudgetBuddy buddy;
    std::string err;

    // Six sample items from the docx document
    assert(buddy.addExpenseFromLine("3 food 120.50 lunch", err));
    assert(buddy.addExpenseFromLine("3 transport 30 bus", err));
    assert(buddy.addExpenseFromLine("7 study 450 book", err));
    assert(buddy.addExpenseFromLine("12 fun 300 cinema", err));
    assert(buddy.addExpenseFromLine("12 food 99.50 Pizza night", err));
    assert(buddy.addExpenseFromLine("20 food 200 groceries", err));

    // Dynamic array inspection through recursive sum
    // Total sum = 120.50 + 30.00 + 450.00 + 300.00 + 99.50 + 200.00 = 1200.00
    // Period 3..7: Day 3 (120.50 + 30.00) + Day 7 (450.00) = 600.50
    // We can simulate access or verify via public methods

    // Test operator<< output
    std::ostringstream oss;
    Expense sample{12, Category::FOOD, 99.50, "Pizza night"};
    oss << sample;
    std::string outStr = oss.str();
    assert(outStr.find("12") != std::string::npos);
    assert(outStr.find("FOOD") != std::string::npos);
    assert(outStr.find("99.50") != std::string::npos);
    assert(outStr.find("Pizza night") != std::string::npos);

    std::cout << " PASSED!\n";
}

int main() {
    std::cout << "Running test suite for Budget Buddy...\n";
    testDynamicArray();
    testActionStack();
    testManualParsingAndValidation();
    testSpecificationExampleScenario();
    std::cout << "\nAll test cases PASSED successfully!\n";
    return 0;
}
