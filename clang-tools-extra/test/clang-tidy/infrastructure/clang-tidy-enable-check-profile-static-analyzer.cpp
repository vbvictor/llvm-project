// REQUIRES: static-analyzer
// RUN: clang-tidy -enable-check-profile -checks='-*,clang-analyzer-core.DivideZero,readability-function-size' %s -- 2>&1 | FileCheck --match-full-lines %s

// The time of the Clang Static Analyzer is only listed if it ran.

// CHECK:      {{.*}}  AST matching: AST traversal and dispatch
// CHECK-NEXT: {{.*}}  Clang Static Analyzer
// CHECK-NEXT: {{.*}}  Freeing the AST and the compiler instance

int divide(int X) {
  return X / 0;
}
