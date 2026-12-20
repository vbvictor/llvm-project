// Warnings that are errors by default leave the AST complete, so clang-tidy
// does not skip a translation unit that only has such errors. Run every check
// over the recovered AST to make sure none of them crashes on it.
// RUN: not clang-tidy %s -checks='*' -- -std=c17 --target=x86_64-unknown-linux-gnu > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-MSG -implicit-check-not='was skipped' %s
//
// CHECK-MSG: Found compiler error(s).

void call_undeclared(void) { undeclared(1, 2); }
// CHECK-DAG: :[[@LINE-1]]:30: error: call to undeclared function 'undeclared'; ISO C99 and later do not support implicit function declarations [clang-diagnostic-implicit-function-declaration]

int *int_to_pointer = 5;
// CHECK-DAG: :[[@LINE-1]]:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int' [clang-diagnostic-int-conversion]

int pointer_to_int(void) { int *q = 0; return q; }
// CHECK-DAG: :[[@LINE-1]]:47: error: incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; dereference with * [clang-diagnostic-int-conversion]

void takes_int(int);
void (*function_pointer)(double) = takes_int;
// CHECK-DAG: :[[@LINE-1]]:8: error: incompatible function pointer types initializing 'void (*)(double)' with an expression of type 'void (int)' [clang-diagnostic-incompatible-function-pointer-types]

int missing_value(void) { return; }
// CHECK-DAG: :[[@LINE-1]]:27: error: non-void function 'missing_value' should return a value [clang-diagnostic-return-mismatch]
// CHECK-DAG: :[[@LINE-2]]:5: warning: function 'missing_value' can be made static to enforce internal linkage [misc-use-internal-linkage]

void extra_value(void) { return 1; }
// CHECK-DAG: :[[@LINE-1]]:26: error: void function 'extra_value' should not return a value [clang-diagnostic-return-mismatch]

implicit_int(void) { return 0; }
// CHECK-DAG: :[[@LINE-1]]:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [clang-diagnostic-implicit-int]
// CHECK-DAG: :[[@LINE-2]]:1: warning: function 'implicit_int' can be made static to enforce internal linkage [misc-use-internal-linkage]
