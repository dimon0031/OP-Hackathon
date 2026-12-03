#include "analytics.hpp"
#include "input.hpp"
#include "ui.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
void check(bool condition, const char* expression, int line) {
    if (!condition) throw std::runtime_error("Line " + std::to_string(line) + ": " + expression);
}
#define CHECK(expression) check((expression), #expression, __LINE__)

template <typename Function>
void expectOverflow(Function function) {
    bool thrown = false;
    try { function(); }
    catch (const std::overflow_error&) { thrown = true; }
    CHECK(thrown);
}

struct StateFixture {
    BudgetState state{};
    StateFixture() { initBudgetState(state); }
    ~StateFixture() { destroyBudgetState(state); }
    StateFixture(const StateFixture&) = delete;
    StateFixture& operator=(const StateFixture&) = delete;
};

// String streams redirect test I/O only; production parsing remains manual.
class ConsoleFixture {
    std::istringstream input;
    std::ostringstream output;
    std::streambuf* oldInput;
    std::streambuf* oldOutput;
    std::ios_base::iostate oldState;
public:
    explicit ConsoleFixture(const std::string& text)
        : input(text), oldInput(std::cin.rdbuf()), oldOutput(std::cout.rdbuf()),
          oldState(std::cin.rdstate()) {
        std::cin.rdbuf(input.rdbuf());
        std::cin.clear();
        std::cout.rdbuf(output.rdbuf());
    }
    ~ConsoleFixture() {
        std::cin.rdbuf(oldInput);
        std::cin.clear(oldState);
        std::cout.rdbuf(oldOutput);
    }
    std::string text() const { return output.str(); }
    ConsoleFixture(const ConsoleFixture&) = delete;
    ConsoleFixture& operator=(const ConsoleFixture&) = delete;
};

Expense expense(const std::string& line) {
    Expense result{};
    std::string error;
    CHECK(parseExpenseLine(line, result, error));
    return result;
}

void populate(ExpenseList& list) {
    const char* lines[] = {
        "3 food 120.50 lunch", "3 transport 30 bus", "7 study 450 book",
        "12 fun 300 cinema", "12 food 99.50 Pizza night", "20 food 200 groceries"
    };
    for (const char* line : lines) pushBackExpense(list, expense(line));
}

void testMoney() {
    const long long maximum = std::numeric_limits<long long>::max();
    const long long minimum = std::numeric_limits<long long>::min();
    const long long values[] = {minimum, minimum + 1, -101, -99, -1, 0, 1, 99, 101, maximum};
    for (long long value : values) CHECK(toKopiyky(fromKopiyky(value)) == value);
    CHECK(toKopiyky(Money{1, -1}) == 99);
    CHECK(toKopiyky(Money{-1, 1}) == -99);
    CHECK(toKopiyky(Money{maximum / 100 + 1, -100}) == maximum - maximum % 100);
    CHECK(toKopiyky(Money{minimum / 100 - 1, 100}) == minimum - minimum % 100);
    Money normalized{1, 150};
    normalizeMoney(normalized);
    CHECK(normalized.hryvnias == 2 && normalized.kopiyky == 50);
    CHECK(toKopiyky(Money{0, 10} + Money{0, 20}) == 30);
    CHECK(toKopiyky(fromKopiyky(minimum) - fromKopiyky(minimum)) == 0);
    CHECK(toKopiyky(fromKopiyky(-1) - fromKopiyky(minimum)) == maximum);
    CHECK(toKopiyky(fromKopiyky(minimum) + fromKopiyky(maximum)) == -1);
    const Money one{1, 0}, almost{0, 99}, hundredKop{0, 100};
    CHECK(one > almost && almost < one && one == hundredKop);
    CHECK(one != almost && almost <= one && one >= hundredKop);
    expectOverflow([&] { (void)(fromKopiyky(maximum) + Money{0, 1}); });
    expectOverflow([&] { (void)(fromKopiyky(minimum) + Money{0, -1}); });
    expectOverflow([&] { (void)(fromKopiyky(minimum) - Money{0, 1}); });
    expectOverflow([&] { (void)(fromKopiyky(maximum) - Money{0, -1}); });
    expectOverflow([&] { (void)(Money{} - fromKopiyky(minimum)); });
    expectOverflow([&] { (void)toKopiyky(Money{maximum, 0}); });
    expectOverflow([&] { (void)toKopiyky(Money{minimum, 0}); });
    expectOverflow([&] { (void)toKopiyky(Money{maximum / 100, 8}); });
    expectOverflow([&] { (void)toKopiyky(Money{minimum / 100, -9}); });
    expectOverflow([&] { (void)toKopiyky(Money{maximum, 100}); });
    expectOverflow([&] { (void)toKopiyky(Money{minimum, -100}); });
    std::ostringstream output;
    output << fromKopiyky(-1) << ' ' << fromKopiyky(minimum) << ' ' << fromKopiyky(maximum);
    CHECK(output.str() == "-0.01 -92233720368547758.08 92233720368547758.07");
    std::ostringstream record;
    record << expense("12 food 99.50 Pizza night");
    CHECK(record.str() == "12 FOOD 99.50 Pizza night");
}

void testParsing() {
    const Expense parsed = expense("  12   FoOd   99.5   Pizza night  ");
    CHECK(parsed.day == 12 && parsed.category == Category::FOOD);
    CHECK(toKopiyky(parsed.amount) == 9950 && parsed.note == "Pizza night");
    CHECK(expense("31 other 0.01").note.empty());
    const char* invalid[] = {
        "", "   ", "0 food 10 x", "32 food 10 x", "5 dogs 10 x",
        "5 food -10 x", "5 food 0 x", "5 food 1.234 x", "5 food 1.2.3 x",
        "5 food nan x", "5 food inf x", "5 food 1e3 x", "5 food 10x note",
        "5", "5 food", "5 food   ", "999999999999 food 10 x", "5 food 10 \xC3\xA9"
    };
    for (const char* line : invalid) {
        Expense result{};
        std::string error;
        CHECK(!parseExpenseLine(line, result, error));
        CHECK(!error.empty());
    }
    Money amount{};
    CHECK(parseMoney("92233720368547758.07", amount));
    CHECK(toKopiyky(amount) == std::numeric_limits<long long>::max());
    CHECK(!parseMoney("92233720368547758.08", amount));
    CHECK(!parseMoney("92233720368547759", amount));
    CHECK(!parseMoney("99999999999999999999999999", amount));
    int number = 0;
    CHECK(!parseStrictInt("1x", number));
    CHECK(!parseStrictInt("99999999999999999999", number));
}

void testStorage() {
    StateFixture fixture;
    ExpenseList& list = fixture.state.expenses;
    for (int i = 0; i < 25; ++i)
        pushBackExpense(list, Expense{i + 1, Category::FOOD, Money{1, 0}, std::to_string(i)});
    CHECK(list.size == 25 && list.capacity >= 25);
    for (std::size_t i = 0; i < list.size; ++i) CHECK(list.data[i].note == std::to_string(i));
    Expense removed{};
    CHECK(removeExpenseAt(list, 7, &removed));
    CHECK(removed.note == "7" && list.data[7].note == "8");
    CHECK(insertExpenseAt(list, 7, removed));
    CHECK(list.data[7].note == "7" && list.data[8].note == "8");
    CHECK(!removeExpenseAt(list, list.size));
    CHECK(!insertExpenseAt(list, list.size + 1, removed));
    CHECK(insertExpenseAt(list, 0, removed));
    CHECK(insertExpenseAt(list, list.size, removed));
    CHECK(removeExpenseAt(list, 0));
    CHECK(removeExpenseAt(list, list.size - 1));
    UndoStack& stack = fixture.state.history;
    pushUndoAction(stack, ActionType::ADD, list.data[0], 0);
    pushUndoAction(stack, ActionType::REMOVE, removed, 7);
    ActionNode action{};
    CHECK(popUndoAction(stack, action));
    CHECK(action.type == ActionType::REMOVE && action.index == 7 && action.expense.note == "7");
    CHECK(action.next == nullptr);
    CHECK(popUndoAction(stack, action) && action.type == ActionType::ADD);
    CHECK(!popUndoAction(stack, action) && isUndoStackEmpty(stack));
    destroyExpenseList(list);
    CHECK(list.data == nullptr && list.size == 0 && list.capacity == 0);
    pushBackExpense(list, removed);
    CHECK(list.size == 1 && list.data[0].note == "7");
    // Leave a history node to exercise cleanup under AddressSanitizer.
    pushUndoAction(stack, ActionType::ADD, removed, 0);
}

void testAnalytics() {
    StateFixture fixture;
    ExpenseList& list = fixture.state.expenses;
    CHECK(toKopiyky(calculateTotalExpenses(list)) == 0);
    CHECK(findMaxExpenseIndex(list) == list.size);
    CategoryStat stats[kCategoryCount];
    calculateCategoryBreakdown(list, stats);
    for (const auto& stat : stats) CHECK(stat.percentage == 0.0 && toKopiyky(stat.total) == 0);
    CHECK(toKopiyky(sumExpensesInRangeRecursive(list, 1, 31)) == 0);
    populate(list);
    CHECK(toKopiyky(calculateTotalExpenses(list)) == 120000);
    calculateCategoryBreakdown(list, stats);
    const long long amounts[] = {42000, 3000, 45000, 30000, 0};
    const double percentages[] = {35.0, 2.5, 37.5, 25.0, 0.0};
    const Category categories[] = {Category::FOOD, Category::TRANSPORT, Category::STUDY, Category::FUN, Category::OTHER};
    for (std::size_t i = 0; i < kCategoryCount; ++i) {
        CHECK(stats[i].category == categories[i]);
        CHECK(toKopiyky(stats[i].total) == amounts[i]);
        CHECK(std::fabs(stats[i].percentage - percentages[i]) < 1e-9);
    }
    std::size_t matches[6]{};
    CHECK(findExpensesByNote(list, "PIZZA", matches, 6) == 1 && matches[0] == 4);
    CHECK(findExpensesByNote(list, "missing", matches, 6) == 0);
    CHECK(findExpensesByNote(list, "", matches, 1) == 1);
    CHECK(findExpensesByNote(list, "pizza", nullptr, 6) == 0);
    CHECK(findMaxExpenseIndex(list) == 2);
    CHECK(toKopiyky(sumExpensesInRangeRecursive(list, 3, 7)) == 60050);
    CHECK(toKopiyky(sumExpensesInRangeRecursive(list, 12, 12)) == 39950);
    CHECK(toKopiyky(sumExpensesInRangeRecursive(list, 30, 31)) == 0);
    BudgetReport report = evaluateMonthlyBudget(list, Money{1000, 0});
    CHECK(report.isExceeded && toKopiyky(report.difference) == 20000);
    report = evaluateMonthlyBudget(list, Money{1200, 0});
    CHECK(!report.isExceeded && toKopiyky(report.difference) == 0);
    report = evaluateMonthlyBudget(list, Money{1300, 0});
    CHECK(!report.isExceeded && toKopiyky(report.difference) == 10000);
    pushBackExpense(list, expense("31 other 450 tie"));
    CHECK(findMaxExpenseIndex(list) == 2);
}

void testOverflow() {
    StateFixture fixture;
    ExpenseList& list = fixture.state.expenses;
    const long long maximum = std::numeric_limits<long long>::max();
    pushBackExpense(list, Expense{1, Category::FOOD, fromKopiyky(maximum - 1), "large"});
    pushBackExpense(list, expense("2 food 0.01 boundary"));
    CHECK(toKopiyky(calculateTotalExpenses(list)) == maximum);
    CHECK(toKopiyky(sumExpensesInRangeRecursive(list, 1, 31)) == maximum);
    CategoryStat stats[kCategoryCount];
    calculateCategoryBreakdown(list, stats);
    CHECK(toKopiyky(stats[0].total) == maximum && stats[0].percentage == 100.0);
    // Bypass the UI deliberately to check defensive arithmetic in each aggregator.
    pushBackExpense(list, expense("3 food 0.01 overflow"));
    expectOverflow([&] { (void)calculateTotalExpenses(list); });
    expectOverflow([&] { calculateCategoryBreakdown(list, stats); });
    expectOverflow([&] { (void)sumExpensesInRangeRecursive(list, 1, 31); });
    expectOverflow([&] { (void)evaluateMonthlyBudget(list, Money{1, 0}); });
    list.data[2].category = Category::OTHER;
    expectOverflow([&] { calculateCategoryBreakdown(list, stats); });
}

void testConsole() {
    ConsoleFixture console(
        "wrong\n11\n1\n0\n3\ndogs\nfood\n-1\n120.50\nlunch\n"
        "2\n3 transport 30 bus\n2\n7 study 450 book\n2\n12 fun 300 cinema\n"
        "2\n12 food 99.50 Pizza night\n2\n20 food 200 groceries\n"
        "3\n4\n5\nPIZZA\n6\n7\n1000\n8\n3\n7\n9\n2\n10\n10\n3\n0\n");
    runApp();
    const std::string output = console.text();
    const char* expected[] = {
        "Error:", "Total: 1200.00", "FOOD: 420.00 (35.0%)",
        "TRANSPORT: 30.00 (2.5%)", "STUDY: 450.00 (37.5%)",
        "FUN: 300.00 (25.0%)", "OTHER: 0.00 (0.0%)",
        "Found 1 matching expense(s):", "5. 12 FOOD 99.50 Pizza night",
        "Largest expense (#3): 450.00", "Budget exceeded by: 200.00",
        "Total for days 3-7: 600.50", "Deleted expense #2: 3 TRANSPORT 30.00 bus",
        "Undid REMOVE: 3 TRANSPORT 30.00 bus", "Undid ADD: 20 FOOD 200.00 groceries",
        "Updated total: 1000.00", "Within budget. Remaining: 0.00", "Goodbye!"
    };
    for (const char* text : expected) CHECK(output.find(text) != std::string::npos);
    StateFixture fixture;
    populate(fixture.state.expenses);
    {
        ConsoleFixture deletion("2\n");
        handleDeleteExpense(fixture.state);
    }
    CHECK(fixture.state.expenses.size == 5 && fixture.state.expenses.data[1].note == "book");
    handleUndoLastAction(fixture.state);
    CHECK(fixture.state.expenses.size == 6 && fixture.state.expenses.data[1].note == "bus");
    CHECK(toKopiyky(calculateTotalExpenses(fixture.state.expenses)) == 120000);
}

void testUiOverflow() {
    StateFixture fixture;
    {
        ConsoleFixture console("1 food 92233720368547758.06 large\n2 food 0.01 boundary\n");
        handleAddSingleLine(fixture.state);
        handleAddSingleLine(fixture.state);
    }
    CHECK(fixture.state.expenses.size == 2);
    ActionNode* const historyBefore = fixture.state.history.top;
    {
        ConsoleFixture console("3 food 0.01 rejected\n");
        handleAddSingleLine(fixture.state);
        CHECK(console.text().find("Expense was not added") != std::string::npos);
    }
    {
        ConsoleFixture console("3\nfood\n0.01\nrejected\n");
        handleAddStepByStep(fixture.state);
        CHECK(console.text().find("Expense was not added") != std::string::npos);
    }
    CHECK(fixture.state.expenses.size == 2 && fixture.state.history.top == historyBefore);
    CHECK(toKopiyky(calculateTotalExpenses(fixture.state.expenses)) == std::numeric_limits<long long>::max());
    ConsoleFixture console("");
    handleUndoLastAction(fixture.state);
    CHECK(fixture.state.expenses.size == 1 && fixture.state.expenses.data[0].note == "large");
    handleUndoLastAction(fixture.state);
    CHECK(fixture.state.expenses.size == 0 && isUndoStackEmpty(fixture.state.history));
    handleUndoLastAction(fixture.state);
    CHECK(console.text().find("Nothing to undo") != std::string::npos);
}

void testEof() {
    const char* inputs[] = {"", "1\n", "1\n3\n", "1\n3\nfood\n", "1\n3\nfood\n1\n", "2\n", "7\n", "8\n1\n"};
    for (const char* input : inputs) {
        ConsoleFixture console(input);
        runApp();
        CHECK(console.text().find("Input stream closed. Exiting") != std::string::npos);
    }
    ConsoleFixture console("3\n4\n5\n6\n9\n10\n2\n\n8\n7\n3\n0\n");
    runApp();
    const std::string output = console.text();
    CHECK(output.find("No expenses recorded yet") != std::string::npos);
    CHECK(output.find("Nothing to undo") != std::string::npos);
    CHECK(output.find("Input line cannot be empty") != std::string::npos);
    CHECK(output.find("start day cannot be greater") != std::string::npos);
    CHECK(output.find("Goodbye!") != std::string::npos);
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("Pass a test group name (or run CTest).");
        const std::string name = argv[1];
        if (name == "money") testMoney();
        else if (name == "parsing") testParsing();
        else if (name == "storage") testStorage();
        else if (name == "analytics") testAnalytics();
        else if (name == "overflow") testOverflow();
        else if (name == "console") testConsole();
        else if (name == "ui_overflow") testUiOverflow();
        else if (name == "eof") testEof();
        else throw std::runtime_error("Unknown test group: " + name);
        std::cout << "PASS: " << name << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
