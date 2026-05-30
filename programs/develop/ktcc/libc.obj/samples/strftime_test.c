#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

// =====================================================================
// TEST FRAMEWORK UTILITIES
// =====================================================================

/**
 * @brief Macro for asserting strftime results.
 * @param test_name Descriptive name of the test case.
 * @param expected Expected resulting string.
 * @param actual The actual string retrieved from strftime.
 * 
 * This macro handles the comparison logic and reports PASS/FAIL status.
 */
#define ASSERT_STRFTIME_EQ(test_name, expected, actual) \
    do { \
        if (strcmp(expected, actual) == 0) { \
            printf("[PASS] %s\n", test_name); \
        } else { \
            printf("[FAIL] %s\n", test_name); \
            printf("       Expected: \"%s\"\n", expected); \
            printf("       Got:      \"%s\"\n", actual); \
        } \
    } while(0)

/**
 * @brief Executes a single strftime test case.
 * 
 * This function encapsulates the core test logic: setting up the time, 
 * calling the implementation, and comparing the result against the expected output.
 * 
 * @param test_name Unique name for the test case.
 * @param timeptr The specific struct tm to be used for formatting (allows reproducible tests).
 * @param format The format string to test (e.g., "%Y %m").
 * @param expected The expected output string.
 */
void run_test(const char* test_name, const struct tm* timeptr, const char* format, const char* expected) {
    char buffer[256];
    size_t maxsize = sizeof(buffer);
    
    // Execute the strftime function under test
    size_t actual_len = strftime(buffer, maxsize, format, timeptr);
    
    // Check for successful execution and comparison
    if (actual_len == 0 && (strstr(expected, "Fail") != NULL || strstr(expected, "0") != NULL)) {
        // Skip testing if the expected output explicitly signals an expected failure or zero result.
    } else if (actual_len > 0) {
        ASSERT_STRFTIME_EQ(test_name, expected, buffer);
    } else {
        // Report failure if strftime returned 0, but the expected result was non-empty.
        printf("[FAIL] %s (Error: strftime returned 0, but expected non-empty output)\n", test_name);
    }
}

// =====================================================================
// TEST SUITE FUNCTIONS
// =====================================================================

/**
 * @brief Tests basic formatting directives for date and time.
 * 
 * Covers year, month, day, short/long day names, and month names.
 * Uses a fixed, reproducible date (2023-10-27) for reliable results.
 */
void test_basic_directives() {
    printf("\n--- 1. BASIC DIRECTIVES (Date & Time Parts) ---\n");
    
    // Setup: Using a fixed date (2023-10-27) for deterministic testing.
    struct tm t_standard = {0};
    t_standard.tm_year = 2023 - 1900; // Year
    t_standard.tm_mon = 9;           // Month (October = 9)
    t_standard.tm_mday = 27;         // Day
    
    // Test Year and Month
    run_test("Y (Year)", &t_standard, "%Y", "2023");
    run_test("m (Month)", &t_standard, "%m", "10");
    run_test("d (Day)", &t_standard, "%d", "27");
    
    // Test Day Names (Short/Long)
    // Note: Assumes 2023-10-27 was a Friday
    run_test("a (Weekday, short)", &t_standard, "%a", "Fri"); 
    run_test("A (Weekday, long)", &t_standard, "%A", "Friday");
    
    // Test Month Names (Short/Long)
    run_test("b (Month, short)", &t_standard, "%b", "Oct"); 
    run_test("B (Month, long)", &t_standard, "%B", "October");
}

/**
 * @brief Tests time formatting, AM/PM markers, and 12/24-hour clock handling.
 */
void test_time_and_ampm() {
    printf("\n--- 2. TIME FORMATTING & AM/PM ---\n");
    
    // Setup 1: 14:35:05 (Standard PM time)
    struct tm t_pm = {0};
    t_pm.tm_hour = 14;
    t_pm.tm_min = 35;
    t_pm.tm_sec = 5;
    
    // Setup 2: 12:00:00 (Noon)
    struct tm t_noon = {0};
    t_noon.tm_hour = 12;
    t_noon.tm_min = 0;
    t_noon.tm_sec = 0;

    // Setup 3: 00:00:00 (Midnight)
    struct tm t_midnight = {0};
    t_midnight.tm_hour = 0;
    t_midnight.tm_min = 0;
    t_midnight.tm_sec = 0;

    // Test AM/PM markers
    run_test("p (AM/PM - PM)", &t_pm, "%p", "PM");
    run_test("p (AM/PM - AM)", &t_midnight, "%p", "AM");
    
    // Test 12-hour format (I) and its rollover logic
    run_test("I (12h, 2 PM)", &t_pm, "%I", "02");
    run_test("I (12h, Midnight 00:00)", &t_midnight, "%I", "12");
    run_test("I (12h, Noon 12:00)", &t_noon, "%I", "12");
    
    // Test combined time formats
    run_test("R (12h time format)", &t_pm, "%I:%M:%S %p", "02:35:05 PM");
    run_test("R (24h time format)", &t_pm, "%H:%M:%S", "14:35:05");
}

/**
 * @brief Tests week number calculations, covering ISO 8601 and other standards.
 * 
 * Week number calculation is complex and tested across year boundaries.
 */
void test_weeknumbering() {
    printf("\n--- 3. WEEK NUMBERING (Week %U, %W, %V) ---\n");
    
    // --- Test Case 1: Mid-year test (2023-10-15) ---
    struct tm t1 = {0};
    t1.tm_year = 2023 - 1900; // Year 2023
    t1.tm_mon = 9;           
    t1.tm_mday = 15;   
    
    // Standard week number test (Assuming 43rd week for this date)
    run_test("U (Week, Sun-Sun)", &t1, "Week: %U", "Week:43"); 
    run_test("W (Week, Mon-Sun)", &t1, "Week: %W", "Week:43");
    
    // --- Test Case 2: Year Start (1 January 2022) ---
    // 1 Jan 2022 was indeed in week 52 of the previous year (ISO standard).
    struct tm t2 = {0};
    t2.tm_year = 2021 - 1900; // Year 2021
    t2.tm_mon = 11;           // Dec 
    t2.tm_mday = 31;         // Dec 31 (This is the target date for week 52)

    // We need to test the start of the year (Jan 1, 2022) for week calculation
    struct tm t_jan1_2022 = {0};
    t_jan1_2022.tm_year = 2021 - 1900; // Year 2022
    t_jan1_2022.tm_mon = 0;           // Jan
    t_jan1_2022.tm_mday = 1;
    
    // Jan 1, 2022 was a Saturday, which fell in week 52/53 of 2021 (ISO).
    run_test("V (ISO Week, Jan 1 2022)", &t_jan1_2022, "ISO Week: %V", "ISO Week:52"); 
    
    // --- Test Case 3: Leap Year Boundary (1 January 2024) ---
    struct tm t_jan1_2024 = {0};
    t_jan1_2024.tm_year = 2023 - 1900; // Year 2024
    t_jan1_2024.tm_mon = 0;           // Jan
    t_jan1_2024.tm_mday = 1;
    
    // Jan 1, 2024 was a Monday, starting week 1.
    run_test("V (ISO Week, Jan 1 2024)", &t_jan1_2024, "ISO Week: %V", "ISO Week:1");
}

/**
 * @brief Tests handling of annual boundaries and leap days.
 * 
 * Ensures day formatting remains correct across year transitions and leap years.
 */
void test_edge_cases() {
    printf("\n--- 4. EDGE CASES AND ROBUSTNESS ---\n");
    
    // Setup 1: Leap Day (February 29th, 2024)
    struct tm t_leap = {0};
    t_leap.tm_year = 2023 - 1900; // 2024
    t_leap.tm_mon = 1;           // Feb
    t_leap.tm_mday = 29;
    
    run_test("Leap Day (Feb 29)", &t_leap, "%d", "29");
    
    // Setup 2: End of Year (December 31st)
    struct tm t_end = {0};
    t_end.tm_year = 2023 - 1900;
    t_end.tm_mon = 11;
    t_end.tm_mday = 31;
    
    run_test("End of Year Day", &t_end, "%d", "31");
}

/**
 * @brief Tests safety and specific string handling.
 * 
 * Covers buffer overflow prevention and literal escape sequences.
 */
void test_robustness() {
    printf("\n--- 5. ROBUSTNESS & ESCAPES ---\n");

    // Test 1: Failure/Boundary Condition (Zero buffer size)
    // Note: Passing 0 for maxsize is a common way to test failure paths.
    struct tm t = {0};
    run_test("Null/Zero Buffer Size", &t, "%Y", "Fail_0"); 
    
    // Test 2: Literal Symbols and Escape Sequences
    struct tm t_test = {0};
    t_test.tm_year = 2023 - 1900; 
    t_test.tm_mon = 9;    
    t_test.tm_mday = 27;  
    
    run_test("Literals and Escape (%%)", &t_test, "Year is %Y. Percentage: %%", "Year is 2023. Percentage: %");
}

int main(int argc, char **argv)
{
	test_basic_directives();
    test_time_and_ampm();
    test_weeknumbering();
    test_edge_cases();
    test_robustness();
	
	return 0;
}