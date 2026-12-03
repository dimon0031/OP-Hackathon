CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
TARGET = budget_buddy
TEST_TARGET = test_budget_buddy

HEADERS = DynamicArray.hpp ActionStack.hpp Expense.hpp Validation.hpp BudgetBuddy.hpp Colors.hpp

all: $(TARGET) $(TEST_TARGET)

$(TARGET): main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET)

$(TEST_TARGET): test_budget_buddy.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) test_budget_buddy.cpp -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)

.PHONY: all test clean
