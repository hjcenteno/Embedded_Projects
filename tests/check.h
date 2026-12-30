/*
    Description:
        Checks for the unit tests. Unlike assert, a failed check prints what went
        wrong and lets the rest of the checks run.

        CHECK(condition)                      the condition should be true
        CHECK_EQ(actual, expected)            whole numbers, prints both values
        CHECK_NEAR(actual, expected, tol)     floats, at most tol apart

    End main with one of these:
        return check_report();                passes if every check passed
        return check_report_expect(8);        also passes if exactly 8 checks passed

    The runner finds memory bugs by itself. They stop the test, since nothing
    after a bad memory access can be trusted.
*/

#ifndef CHECK_H
#define CHECK_H

#include <math.h>
#include <stdbool.h>
#include <stdio.h>

static int checks_run = 0;
static int checks_passed = 0;

//counts the check and prints where it failed, returns true if the caller should print the values
static inline bool check_failed(const bool ok, const char *file, const int line, const char *text){
    checks_run++;
    if(ok){
        checks_passed++;
        return false;
    }
    printf("FAILED %s:%d: %s\n", file, line, text);
    fflush(stdout); //so it still shows if the program crashes later
    return true;
}

#define CHECK(condition) \
    ((void)check_failed((condition), __FILE__, __LINE__, #condition))

#define CHECK_EQ(actual, expected) do{ \
    const long long check_a = (long long)(actual); \
    const long long check_e = (long long)(expected); \
    if(check_failed(check_a == check_e, __FILE__, __LINE__, #actual " == " #expected)){ \
        printf("    got %lld, expected %lld\n", check_a, check_e); \
        fflush(stdout); \
    } \
}while(0)

#define CHECK_NEAR(actual, expected, tol) do{ \
    const double check_a = (double)(actual); \
    const double check_e = (double)(expected); \
    if(check_failed(fabs(check_a - check_e) <= (double)(tol), __FILE__, __LINE__, #actual " is near " #expected)){ \
        printf("    got %g, expected %g\n", check_a, check_e); \
        fflush(stdout); \
    } \
}while(0)

//0 means the test passed. A test that ran no checks fails, since it proved nothing.
static inline int check_report_expect(const int expected){
    const bool all = (checks_run > 0) && (checks_passed == checks_run);
    const bool as_expected = (checks_run > 0) && (checks_passed == expected);

    if(checks_run == 0){
        printf("no checks ran\n");
    }
    printf("%d/%d checks passed\n", checks_passed, checks_run); //the runner reads this line
    if(!all && (expected != checks_run)){
        printf("expected %d checks to pass\n", expected);
    }
    fflush(stdout);
    return (all || as_expected) ? 0 : 1;
}

static inline int check_report(void){
    return check_report_expect(checks_run);
}

#endif
