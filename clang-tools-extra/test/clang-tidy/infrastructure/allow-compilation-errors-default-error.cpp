// Warnings that are errors by default leave the AST complete, so clang-tidy
// does not skip a translation unit that only has such errors. Run every check
// over the recovered AST to make sure none of them crashes on it.
// RUN: not clang-tidy %s -checks='*' -- -std=c++17 --target=x86_64-unknown-linux-gnu > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-MSG -implicit-check-not='was skipped' %s
//
// CHECK-MSG: Found compiler error(s).

struct Aggregate { int i; };
Aggregate narrowed = {1.5};
// CHECK-DAG: :[[@LINE-1]]:23: error: type 'double' cannot be narrowed to 'int' in initializer list [clang-diagnostic-c++11-narrowing]

int missing_value() { return; }
// CHECK-DAG: :[[@LINE-1]]:23: error: non-void function 'missing_value' should return a value [clang-diagnostic-return-mismatch]

void extra_value() { return 1; }
// CHECK-DAG: :[[@LINE-1]]:22: error: void function 'extra_value' should not return a value [clang-diagnostic-return-mismatch]

struct Cycle {
  Cycle(int) : Cycle(1.0) {}
  // CHECK-DAG: :[[@LINE-1]]:3: warning: function 'Cycle' is within a recursive call chain [misc-no-recursion]
  Cycle(double) : Cycle(1) {}
  // CHECK-DAG: :[[@LINE-1]]:19: error: constructor for 'Cycle' creates a delegation cycle [clang-diagnostic-delegating-ctor-cycles]
  // CHECK-DAG: :[[@LINE-2]]:3: warning: function 'Cycle' is within a recursive call chain [misc-no-recursion]
};

void register_variable() { register int r = 0; (void)r; }
// CHECK-DAG: :[[@LINE-1]]:28: error: ISO C++17 does not allow 'register' storage class specifier [clang-diagnostic-register]

bool flag;
void increment_bool() { ++flag; }
// CHECK-DAG: :[[@LINE-1]]:25: error: ISO C++17 does not allow incrementing expression of type bool [clang-diagnostic-increment-bool]

bool chained(int a, int b, int c) { return a < b < c; }
// CHECK-DAG: :[[@LINE-1]]:50: error: chained comparison 'X < Y < Z' does not behave the same as a mathematical expression [clang-diagnostic-parentheses]
// CHECK-DAG: :[[@LINE-2]]:44: warning: chained comparison 'v0 < v1 < v2' may generate unintended results, use parentheses to specify order of evaluation or a logical operator to separate comparison expressions [bugprone-chained-comparison]

// The checks also run over template instantiations that use such code.
template <typename T> struct Template { void f(); };
template <typename T> void Template<T>::f() { int k = missing_value(); (void)k; }
void instantiate() { Template<int>().f(); Cycle c(1); (void)c; }
