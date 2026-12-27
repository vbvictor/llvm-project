// RUN: clang-tidy -enable-check-profile -checks='-*,readability-function-size' %s %s -- 2>&1 | FileCheck --match-full-lines -implicit-check-not='{{warning:|error:}}' %s

// At the end of the run: first where the time of the whole run went, then
// the time of each check, for each translation unit.

// CHECK: ===-------------------------------------------------------------------------===
// CHECK-NEXT:                          clang-tidy run time breakdown
// CHECK-NEXT: ===-------------------------------------------------------------------------===
// CHECK-NEXT: Total Execution Time: {{.*}} seconds ({{.*}} wall clock)
// CHECK-NEXT: Translation units: 2
// CHECK-EMPTY:
// CHECK-NEXT: {{.*}}  --- Phase ---
// CHECK-NEXT: {{.*}}  Startup: command line, configuration files
// CHECK-NEXT: {{.*}}  Compiler setup: driver and compiler instance
// CHECK-NEXT: {{.*}}  Creating checks, registering matchers and callbacks
// CHECK-NEXT: {{.*}}  Parsing and semantic analysis (1)
// CHECK-NEXT: {{.*}}  AST matching: in checks (2)
// CHECK-NEXT: {{.*}}  AST matching: building the parent map (3)
// CHECK-NEXT: {{.*}}  AST matching: AST traversal and dispatch
// CHECK-NEXT: {{.*}}  Freeing the AST and the compiler instance
// CHECK-NEXT: {{.*}}  Other
// CHECK-NEXT: {{.*}}  Printing diagnostics, applying fixes
// CHECK-NEXT: {{.*}}  Total
// CHECK-EMPTY:
// CHECK-NEXT: (1) Includes the time spent in preprocessor callbacks of checks.
// CHECK-NEXT: (2) The time of each check is listed below.
// CHECK-NEXT: (3) Needed by hasParent(), hasAncestor() and ASTContext::getParents().
// CHECK-EMPTY:
// CHECK-NEXT: ===-------------------------------------------------------------------------===
// CHECK-NEXT:                          clang-tidy checks profiling
// CHECK-NEXT: ===-------------------------------------------------------------------------===
// CHECK-NEXT: File: {{.*}}clang-tidy-enable-check-profile-two-tu.cpp
// CHECK-NEXT: Time spent on the file: {{.*}} seconds ({{.*}} wall clock)
// CHECK-NEXT: Time spent in checks: {{.*}} seconds ({{.*}} wall clock), {{.*}}%
// CHECK-EMPTY:
// CHECK-NEXT: {{.*}}  --- Name ---
// CHECK-NEXT: {{.*}}  readability-function-size
// CHECK-NEXT: {{.*}}  All checks
// CHECK-EMPTY:
// CHECK-NEXT: ===-------------------------------------------------------------------------===
// CHECK-NEXT:                          clang-tidy checks profiling
// CHECK-NEXT: ===-------------------------------------------------------------------------===
// CHECK-NEXT: File: {{.*}}clang-tidy-enable-check-profile-two-tu.cpp
// CHECK-NEXT: Time spent on the file: {{.*}} seconds ({{.*}} wall clock)
// CHECK-NEXT: Time spent in checks: {{.*}} seconds ({{.*}} wall clock), {{.*}}%
// CHECK-EMPTY:
// CHECK-NEXT: {{.*}}  --- Name ---
// CHECK-NEXT: {{.*}}  readability-function-size
// CHECK-NEXT: {{.*}}  All checks

// CHECK-NOT: clang-tidy run time breakdown
// CHECK-NOT: clang-tidy checks profiling

class A {
  A() {}
  ~A() {}
};
