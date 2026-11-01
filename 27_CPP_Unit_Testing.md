# Unit Testing in C++ - A Beginner's Guide

## What is Unit Testing?

Unit testing is like checking each part of your car separately before taking it for a drive. You test the engine, brakes, and lights individually to make sure each piece works correctly. In programming, unit tests check individual functions or classes to ensure they work as expected.

## Why Write Unit Tests?

- **Catch bugs early**: Find problems before they become bigger issues
- **Confidence in changes**: Modify code without fear of breaking things
- **Documentation**: Tests show how your code should be used
- **Better design**: Writing testable code often leads to cleaner architecture

## Popular C++ Testing Frameworks

1. **Google Test (gtest)** - Most popular, feature-rich
2. **Catch2** - Header-only, easy to integrate
3. **Boost.Test** - Part of the Boost library
4. **doctest** - Lightweight and fast

In this tutorial, we'll use **Google Test** because it's widely used in the industry.

## Setting Up Google Test

### Installation

**Using vcpkg (Windows):**
```bash
vcpkg install gtest
```

**Using package manager (Linux):**
```bash
sudo apt-get install libgtest-dev
```

**Manual setup:**
Download from: https://github.com/google/googletest

## Writing Your First Test

### Step 1: Create a Simple Function

Let's start with a basic calculator function:

```cpp
// calculator.h
#ifndef CALCULATOR_H
#define CALCULATOR_H

class Calculator {
public:
    int add(int a, int b) {
        return a + b;
    }
    
    int subtract(int a, int b) {
        return a - b;
    }
    
    int multiply(int a, int b) {
        return a * b;
    }
    
    double divide(double a, double b) {
        if (b == 0) {
            throw std::invalid_argument("Division by zero");
        }
        return a / b;
    }
};

#endif
```

### Step 2: Write Tests for the Function

```cpp
// calculator_test.cpp
#include <gtest/gtest.h>
#include "calculator.h"

// Test fixture - groups related tests together
class CalculatorTest : public ::testing::Test {
protected:
    Calculator calc;  // This will be available in all tests
};

// Basic addition test
TEST_F(CalculatorTest, AddsTwoPositiveNumbers) {
    EXPECT_EQ(calc.add(2, 3), 5);
}

TEST_F(CalculatorTest, AddsNegativeNumbers) {
    EXPECT_EQ(calc.add(-2, -3), -5);
}

TEST_F(CalculatorTest, AddsMixedNumbers) {
    EXPECT_EQ(calc.add(-5, 10), 5);
}

// Subtraction tests
TEST_F(CalculatorTest, SubtractsTwoNumbers) {
    EXPECT_EQ(calc.subtract(10, 3), 7);
}

// Multiplication tests
TEST_F(CalculatorTest, MultipliesTwoNumbers) {
    EXPECT_EQ(calc.multiply(4, 5), 20);
}

TEST_F(CalculatorTest, MultiplicationByZero) {
    EXPECT_EQ(calc.multiply(5, 0), 0);
}

// Division tests
TEST_F(CalculatorTest, DividesTwoNumbers) {
    EXPECT_DOUBLE_EQ(calc.divide(10.0, 2.0), 5.0);
}

// Testing exception handling
TEST_F(CalculatorTest, DivisionByZeroThrowsException) {
    EXPECT_THROW(calc.divide(10.0, 0.0), std::invalid_argument);
}

// Main function to run all tests
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
```

## Understanding the Test Structure

### Test Macros

```cpp
// TEST(TestSuiteName, TestName)
TEST(MathTests, Addition) {
    EXPECT_EQ(2 + 2, 4);
}

// TEST_F(TestFixtureName, TestName) - Uses a fixture
TEST_F(CalculatorTest, Addition) {
    EXPECT_EQ(calc.add(2, 2), 4);
}
```

### Assertions vs Expectations

- **EXPECT_***: Test continues even if it fails
- **ASSERT_***: Test stops immediately if it fails

```cpp
TEST(Example, DemonstrateAssertions) {
    EXPECT_EQ(2 + 2, 4);  // If this fails, test continues
    ASSERT_EQ(3 + 3, 6);  // If this fails, test stops here
    EXPECT_EQ(5 + 5, 10); // This won't run if ASSERT above fails
}
```

### Common Assertions

```cpp
// Equality checks
EXPECT_EQ(actual, expected);      // actual == expected
EXPECT_NE(val1, val2);            // val1 != val2

// Comparison
EXPECT_LT(val1, val2);            // val1 < val2
EXPECT_LE(val1, val2);            // val1 <= val2
EXPECT_GT(val1, val2);            // val1 > val2
EXPECT_GE(val1, val2);            // val1 >= val2

// Boolean conditions
EXPECT_TRUE(condition);
EXPECT_FALSE(condition);

// Floating point comparison (with tolerance)
EXPECT_DOUBLE_EQ(val1, val2);
EXPECT_NEAR(val1, val2, tolerance);

// String comparison
EXPECT_STREQ(str1, str2);

// Exception testing
EXPECT_THROW(statement, exception_type);
EXPECT_NO_THROW(statement);
```

## Real-World Example: Testing a User Class

### The Code to Test

```cpp
// user.h
#ifndef USER_H
#define USER_H

#include <string>
#include <stdexcept>

class User {
private:
    std::string username;
    std::string email;
    int age;

public:
    User(const std::string& name, const std::string& mail, int userAge) 
        : username(name), email(mail), age(userAge) {
        if (age < 0 || age > 150) {
            throw std::invalid_argument("Invalid age");
        }
        if (email.find('@') == std::string::npos) {
            throw std::invalid_argument("Invalid email format");
        }
    }
    
    std::string getUsername() const { return username; }
    std::string getEmail() const { return email; }
    int getAge() const { return age; }
    
    bool isAdult() const {
        return age >= 18;
    }
    
    void setAge(int newAge) {
        if (newAge < 0 || newAge > 150) {
            throw std::invalid_argument("Invalid age");
        }
        age = newAge;
    }
};

#endif
```

### The Tests

```cpp
// user_test.cpp
#include <gtest/gtest.h>
#include "user.h"

// Test fixture for User class
class UserTest : public ::testing::Test {
protected:
    // This runs before each test
    void SetUp() override {
        // You can initialize common test data here
    }
    
    // This runs after each test
    void TearDown() override {
        // Clean up after tests
    }
};

// Test valid user creation
TEST_F(UserTest, CreatesValidUser) {
    User user("john_doe", "john@example.com", 25);
    
    EXPECT_EQ(user.getUsername(), "john_doe");
    EXPECT_EQ(user.getEmail(), "john@example.com");
    EXPECT_EQ(user.getAge(), 25);
}

// Test adult status
TEST_F(UserTest, ChecksAdultStatusCorrectly) {
    User adult("alice", "alice@example.com", 25);
    User minor("bob", "bob@example.com", 15);
    
    EXPECT_TRUE(adult.isAdult());
    EXPECT_FALSE(minor.isAdult());
}

// Test edge case: exactly 18 years old
TEST_F(UserTest, EighteenYearsOldIsAdult) {
    User user("charlie", "charlie@example.com", 18);
    EXPECT_TRUE(user.isAdult());
}

// Test invalid age (negative)
TEST_F(UserTest, RejectsNegativeAge) {
    EXPECT_THROW(
        User("invalid", "test@example.com", -5),
        std::invalid_argument
    );
}

// Test invalid age (too high)
TEST_F(UserTest, RejectsUnrealisticAge) {
    EXPECT_THROW(
        User("invalid", "test@example.com", 200),
        std::invalid_argument
    );
}

// Test invalid email format
TEST_F(UserTest, RejectsInvalidEmail) {
    EXPECT_THROW(
        User("john", "notanemail", 25),
        std::invalid_argument
    );
}

// Test setting valid age
TEST_F(UserTest, UpdatesAgeSuccessfully) {
    User user("dave", "dave@example.com", 25);
    user.setAge(30);
    EXPECT_EQ(user.getAge(), 30);
}

// Test setting invalid age
TEST_F(UserTest, RejectsInvalidAgeUpdate) {
    User user("eve", "eve@example.com", 25);
    EXPECT_THROW(user.setAge(-10), std::invalid_argument);
    EXPECT_EQ(user.getAge(), 25); // Age should remain unchanged
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
```

## Advanced Testing Techniques

### 1. Parameterized Tests

Test the same logic with different inputs:

```cpp
// Test multiple values efficiently
class AdditionTest : public ::testing::TestWithParam<std::tuple<int, int, int>> {
protected:
    Calculator calc;
};

TEST_P(AdditionTest, TestMultipleAdditions) {
    auto [a, b, expected] = GetParam();
    EXPECT_EQ(calc.add(a, b), expected);
}

INSTANTIATE_TEST_SUITE_P(
    AdditionSuite,
    AdditionTest,
    ::testing::Values(
        std::make_tuple(2, 3, 5),
        std::make_tuple(-1, 1, 0),
        std::make_tuple(0, 0, 0),
        std::make_tuple(100, 200, 300)
    )
);
```

### 2. Testing Private Methods (via Public Interface)

```cpp
class BankAccount {
private:
    double balance;
    
    bool isValidAmount(double amount) {
        return amount > 0;
    }

public:
    BankAccount() : balance(0) {}
    
    bool deposit(double amount) {
        if (!isValidAmount(amount)) return false;
        balance += amount;
        return true;
    }
    
    double getBalance() const { return balance; }
};

// Test private method indirectly through public interface
TEST(BankAccountTest, RejectsNegativeDeposit) {
    BankAccount account;
    EXPECT_FALSE(account.deposit(-50));
    EXPECT_EQ(account.getBalance(), 0);
}
```

### 3. Mocking (for Testing with Dependencies)

```cpp
// Interface for database
class IDatabase {
public:
    virtual ~IDatabase() = default;
    virtual bool saveUser(const std::string& username) = 0;
    virtual std::string getUser(int id) = 0;
};

// Mock implementation
class MockDatabase : public IDatabase {
public:
    MOCK_METHOD(bool, saveUser, (const std::string&), (override));
    MOCK_METHOD(std::string, getUser, (int), (override));
};

// Service that uses database
class UserService {
private:
    IDatabase* db;
    
public:
    UserService(IDatabase* database) : db(database) {}
    
    bool registerUser(const std::string& username) {
        return db->saveUser(username);
    }
};

// Test with mock
TEST(UserServiceTest, RegistersUserSuccessfully) {
    MockDatabase mockDb;
    EXPECT_CALL(mockDb, saveUser("john"))
        .WillOnce(::testing::Return(true));
    
    UserService service(&mockDb);
    EXPECT_TRUE(service.registerUser("john"));
}
```

## Best Practices

### 1. Follow the AAA Pattern

```cpp
TEST(Example, FollowsAAAPattern) {
    // ARRANGE - Set up test data
    Calculator calc;
    int a = 5;
    int b = 3;
    
    // ACT - Execute the function
    int result = calc.add(a, b);
    
    // ASSERT - Verify the result
    EXPECT_EQ(result, 8);
}
```

### 2. Test One Thing Per Test

```cpp
// Good - Tests one specific behavior
TEST(CalculatorTest, AddsPositiveNumbers) {
    Calculator calc;
    EXPECT_EQ(calc.add(2, 3), 5);
}

// Good - Tests another specific behavior
TEST(CalculatorTest, AddsNegativeNumbers) {
    Calculator calc;
    EXPECT_EQ(calc.add(-2, -3), -5);
}

// Bad - Tests multiple unrelated things
TEST(CalculatorTest, TestEverything) {
    Calculator calc;
    EXPECT_EQ(calc.add(2, 3), 5);
    EXPECT_EQ(calc.subtract(5, 2), 3);
    EXPECT_EQ(calc.multiply(2, 3), 6);
    // This is too much in one test!
}
```

### 3. Use Descriptive Test Names

```cpp
// Good names - tell you exactly what's being tested
TEST(UserTest, RejectsNegativeAge);
TEST(UserTest, AllowsValidEmailFormat);
TEST(UserTest, AdultStatusTrueForAge18AndAbove);

// Bad names - unclear what's being tested
TEST(UserTest, Test1);
TEST(UserTest, TestAge);
TEST(UserTest, WorksCorrectly);
```

### 4. Test Edge Cases

```cpp
TEST(StringTest, HandlesEmptyString) {
    EXPECT_EQ(getLength(""), 0);
}

TEST(StringTest, HandlesVeryLongString) {
    std::string longStr(10000, 'a');
    EXPECT_EQ(getLength(longStr), 10000);
}

TEST(DivisionTest, HandlesDivisionByZero) {
    EXPECT_THROW(divide(10, 0), std::invalid_argument);
}

TEST(ArrayTest, HandlesNullPointer) {
    EXPECT_THROW(processArray(nullptr, 10), std::invalid_argument);
}
```

## Running Your Tests

### Compile and Run

```bash
# Compile with Google Test
g++ -std=c++17 calculator_test.cpp -lgtest -lgtest_main -pthread -o test_runner

# Run tests
./test_runner

# Run with verbose output
./test_runner --gtest_verbose

# Run specific test
./test_runner --gtest_filter=CalculatorTest.AddsTwoPositiveNumbers

# Run multiple specific tests with wildcard
./test_runner --gtest_filter=CalculatorTest.*
```

### Example Output

```
[==========] Running 8 tests from 1 test suite.
[----------] Global test environment set-up.
[----------] 8 tests from CalculatorTest
[ RUN      ] CalculatorTest.AddsTwoPositiveNumbers
[       OK ] CalculatorTest.AddsTwoPositiveNumbers (0 ms)
[ RUN      ] CalculatorTest.AddsNegativeNumbers
[       OK ] CalculatorTest.AddsNegativeNumbers (0 ms)
[ RUN      ] CalculatorTest.SubtractsTwoNumbers
[       OK ] CalculatorTest.SubtractsTwoNumbers (0 ms)
[ RUN      ] CalculatorTest.MultipliesTwoNumbers
[       OK ] CalculatorTest.MultipliesTwoNumbers (0 ms)
[ RUN      ] CalculatorTest.DividesTwoNumbers
[       OK ] CalculatorTest.DividesTwoNumbers (0 ms)
[ RUN      ] CalculatorTest.DivisionByZeroThrowsException
[       OK ] CalculatorTest.DivisionByZeroThrowsException (0 ms)
[----------] 8 tests from CalculatorTest (1 ms total)

[----------] Global test environment tear-down
[==========] 8 tests from 1 test suite ran. (1 ms total)
[  PASSED  ] 8 tests.
```

## CMake Integration

For larger projects, use CMake:

```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.14)
project(MyProject)

# Enable testing
enable_testing()

# Find Google Test
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

# Add your source files
add_executable(my_tests
    calculator_test.cpp
    user_test.cpp
)

# Link with Google Test
target_link_libraries(my_tests ${GTEST_LIBRARIES} pthread)

# Add test to CTest
add_test(NAME MyTests COMMAND my_tests)
```

Build and run:
```bash
mkdir build
cd build
cmake ..
make
ctest
```

## Quick Reference Cheat Sheet

```cpp
// Basic test structure
TEST(TestSuiteName, TestName) {
    // Your test code
}

// Test with fixture
TEST_F(FixtureName, TestName) {
    // Your test code
}

// Common assertions
EXPECT_EQ(a, b)              // a == b
EXPECT_NE(a, b)              // a != b
EXPECT_LT(a, b)              // a < b
EXPECT_GT(a, b)              // a > b
EXPECT_TRUE(condition)       // condition is true
EXPECT_FALSE(condition)      // condition is false
EXPECT_THROW(stmt, except)   // stmt throws except
EXPECT_NO_THROW(stmt)        // stmt doesn't throw
EXPECT_DOUBLE_EQ(a, b)       // floating point equality

// Test fixture template
class MyTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Runs before each test
    }
    
    void TearDown() override {
        // Runs after each test
    }
    
    // Shared test data
    int testData;
};
```

## Common Pitfalls to Avoid

1. **Not testing edge cases**: Always test boundary values
2. **Tests depending on each other**: Each test should be independent
3. **Testing implementation details**: Test behavior, not internal structure
4. **Slow tests**: Keep unit tests fast (milliseconds, not seconds)
5. **Not running tests regularly**: Run tests before every commit

## Summary

Unit testing in C++ helps you:
- Write more reliable code
- Catch bugs early
- Refactor with confidence
- Document your code's behavior

Start small, test the most critical functions first, and gradually build up your test coverage. Happy testing!

## Additional Resources

- Google Test Documentation: https://google.github.io/googletest/
- C++ Testing Best Practices: https://github.com/cpp-best-practices/cppbestpractices
- Test-Driven Development (TDD): Write tests before code
- Continuous Integration: Automate test runs on every commit
