// Some runs below apply fixes, so they must not be given this file itself.
// Strip the FileCheck directives from the copy, otherwise checking the fixed
// file would match the expectations spelled out here instead of the code.
// RUN: grep -Ev "// *[A-Z-]+:" %s > %t-input.cpp

// By default, clang-tidy skips the analysis of a translation unit that has
// compiler errors, and names the skipped file on stderr.
// RUN: not clang-tidy %s -checks='-*,google-explicit-constructor' -- -DERROR > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-SKIP -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-SKIP-MSG %s
//
// CHECK-SKIP-MSG: File '{{.*}}allow-compilation-errors.cpp' was skipped due to compiler errors.
// CHECK-SKIP-MSG-NEXT: Use -allow-compilation-errors to run checks anyway.

// With --quiet, the skip message is not printed, like the other summary
// messages.
// RUN: not clang-tidy %s -checks='-*,google-explicit-constructor' --quiet -- -DERROR > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-SKIP -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-QUIET-MSG -implicit-check-not='was skipped' %s
//
// CHECK-QUIET-MSG: Error while processing {{.*}}allow-compilation-errors.cpp.

// Preprocessor callbacks of the checks run while the translation unit is
// parsed, before it turns out to be broken. Their diagnostics are dropped as
// well, so that a file reported as skipped really produces nothing but compiler
// diagnostics, and they are counted as suppressed.
// RUN: not clang-tidy %s -checks='-*,bugprone-macro-parentheses' -- -DERROR > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-SKIP -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-SKIP-PP-MSG %s
//
// CHECK-SKIP-PP-MSG: Suppressed 1 warnings (1 in skipped files).
// CHECK-SKIP-PP-MSG-NEXT: File '{{.*}}allow-compilation-errors.cpp' was skipped due to compiler errors.

// Some preprocessor-based checks only report at the end of the main file, which
// happens after the analysis of the translation unit was skipped. Their
// diagnostics are dropped too.
// RUN: echo '#define RED 0' > %t-macros.cpp
// RUN: echo '#define GREEN 1' >> %t-macros.cpp
// RUN: echo 'unknown_type m();' >> %t-macros.cpp
// RUN: not clang-tidy %t-macros.cpp -checks='-*,modernize-macro-to-enum' -- > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-EOF-SKIP -implicit-check-not='{{warning|error}}:' %s
// RUN: not clang-tidy %t-macros.cpp -checks='-*,modernize-macro-to-enum' --allow-compilation-errors -- > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-EOF-ALLOW -implicit-check-not='{{warning|error}}:' %s
//
// CHECK-EOF-SKIP: -macros.cpp:3:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]
// CHECK-EOF-ALLOW: -macros.cpp:1:1: warning: replace macro with enum [modernize-macro-to-enum]
// CHECK-EOF-ALLOW: -macros.cpp:1:9: warning: macro 'RED' defines an integral constant; prefer an enum instead [modernize-macro-to-enum]
// CHECK-EOF-ALLOW: -macros.cpp:2:9: warning: macro 'GREEN' defines an integral constant; prefer an enum instead [modernize-macro-to-enum]
// CHECK-EOF-ALLOW: -macros.cpp:3:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]

// With --allow-compilation-errors, both AST-based and preprocessor-based checks
// run despite the compiler errors.
// RUN: not clang-tidy %s -checks='-*,google-explicit-constructor,bugprone-macro-parentheses' --allow-compilation-errors -- -DERROR > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-ALLOW -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-ALLOW-MSG -implicit-check-not='was skipped' %s
//
// CHECK-ALLOW-MSG: Found compiler error(s).

// --fix-errors implies --allow-compilation-errors, and the fixes are applied.
// RUN: cp %t-input.cpp %t-fix-errors.cpp
// RUN: clang-tidy %t-fix-errors.cpp -checks='-*,google-explicit-constructor' --fix-errors -- -DERROR > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-FIX-ERRORS -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t-fix-errors.cpp -check-prefix=CHECK-FIXES %s
//
// CHECK-FIX-ERRORS: warning: single-argument constructors must be marked explicit to avoid unintentional implicit conversions [google-explicit-constructor]
// CHECK-FIX-ERRORS: error: unknown type name 'unknown_type' [clang-diagnostic-error]
// CHECK-FIXES: class A { explicit A(int i); };

// Nothing ran on a skipped file, so there are no withheld fixes to report:
// --fix prints the skip message only.
// RUN: cp %t-input.cpp %t-fix.cpp
// RUN: not clang-tidy %t-fix.cpp -checks='-*,google-explicit-constructor' --fix -- -DERROR > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-FIX-MSG -implicit-check-not='-fix-errors was not specified' %s
//
// CHECK-FIX-MSG: was skipped due to compiler errors.
// CHECK-FIX-MSG-NEXT: Use -allow-compilation-errors to run checks anyway.

// Warnings upgraded to errors by -Werror leave the AST complete, so they do not
// disable the analysis. The same goes for warnings that are errors by default,
// see allow-compilation-errors-default-error.{c,cpp}.
// RUN: not clang-tidy %s -checks='-*,google-explicit-constructor,clang-diagnostic-unused-variable' -- -DWERROR -Wno-everything -Werror=unused-variable > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-WERROR -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-WERROR-MSG -implicit-check-not='was skipped' %s
//
// CHECK-WERROR-MSG: Found compiler error(s).

// A translation unit with only compiler warnings is analyzed as usual.
// RUN: clang-tidy %s -checks='-*,google-explicit-constructor,clang-diagnostic-unused-variable' -- -DWARN -Wunused-variable > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-WARN -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-WARN-MSG -implicit-check-not='was skipped' %s
//
// CHECK-WARN-MSG: warnings generated.

// The skip message is printed once per skipped translation unit, in the order
// the translation units were processed.
// RUN: echo 'unknown_type f();' > %t-first.cpp
// RUN: echo 'unknown_type g();' > %t-second.cpp
// RUN: not clang-tidy %t-first.cpp %t-second.cpp -checks='-*,google-explicit-constructor' -- > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-MULTI-MSG %s
//
// CHECK-MULTI-MSG: File '{{.*}}-first.cpp' was skipped due to compiler errors.
// CHECK-MULTI-MSG-NEXT: Use -allow-compilation-errors to run checks anyway.
// CHECK-MULTI-MSG-EMPTY:
// CHECK-MULTI-MSG-NEXT: File '{{.*}}-second.cpp' was skipped due to compiler errors.
// CHECK-MULTI-MSG-NEXT: Use -allow-compilation-errors to run checks anyway.
// CHECK-MULTI-MSG-EMPTY:
// CHECK-MULTI-MSG-NEXT: Found compiler error(s).

// When only some of the translation units were skipped, the warning about
// fixes that were not applied is still relevant for the analyzed ones.
// RUN: echo 'class B { B(int i); };' > %t-clean.cpp
// RUN: not clang-tidy %t-first.cpp %t-clean.cpp -checks='-*,google-explicit-constructor' --fix -- > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-PARTIAL-MSG %s
//
// CHECK-PARTIAL-MSG: File '{{.*}}-first.cpp' was skipped due to compiler errors.
// CHECK-PARTIAL-MSG: Found compiler errors, but -fix-errors was not specified.

// Dropping the check diagnostics of a skipped translation unit must not disturb
// the diagnostics already collected for the translation units around it.
// RUN: echo 'class C { C(int i); };' > %t-analyzed.cpp
// RUN: echo '#define BAD(x) x * 2' > %t-broken.cpp
// RUN: echo 'unknown_type h();' >> %t-broken.cpp
// RUN: not clang-tidy %t-analyzed.cpp %t-broken.cpp -checks='-*,google-explicit-constructor,bugprone-macro-parentheses' -- > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-MIXED -implicit-check-not='{{warning|error}}:' %s
//
// CHECK-MIXED: -analyzed.cpp:1:11: warning: single-argument constructors must be marked explicit to avoid unintentional implicit conversions [google-explicit-constructor]
// CHECK-MIXED: -broken.cpp:2:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]

// Same, but the preceding translation unit ends on a diagnostic that the check
// filter discards ('clang-diagnostic-unused-variable' is not enabled below).
// Discarding it shifts the diagnostics of the skipped file, which must not make
// the preprocessor check's warning escape.
// RUN: echo 'void filtered() { int unused_var; }' > %t-filtered.cpp
// RUN: not clang-tidy %t-filtered.cpp %t-broken.cpp -checks='-*,bugprone-macro-parentheses' -- -Wunused-variable > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-FILTERED -implicit-check-not='{{warning|error}}:' %s
//
// CHECK-FILTERED: -broken.cpp:2:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]

// A file can be compiled by several commands. When only some of its translation
// units are skipped, the fixes for the analyzed ones are still withheld.
// RUN: rm -rf %t.dir && mkdir -p %t.dir
// RUN: echo 'class D { D(int i); };' > %t.dir/twice.cpp
// RUN: echo '#ifdef BROKEN' >> %t.dir/twice.cpp
// RUN: echo 'unknown_type t();' >> %t.dir/twice.cpp
// RUN: echo '#endif' >> %t.dir/twice.cpp
// RUN: echo '[{"directory": "%/t.dir", "command": "clang++ -c %/t.dir/twice.cpp", "file": "%/t.dir/twice.cpp"}, {"directory": "%/t.dir", "command": "clang++ -DBROKEN -c %/t.dir/twice.cpp", "file": "%/t.dir/twice.cpp"}]' > %t.dir/compile_commands.json
// RUN: not clang-tidy -p %t.dir %t.dir/twice.cpp -checks='-*,google-explicit-constructor' --fix > %t.stdout 2> %t.stderr
// RUN: FileCheck -input-file=%t.stdout -check-prefix=CHECK-TWICE -implicit-check-not='{{warning|error}}:' %s
// RUN: FileCheck -input-file=%t.stderr -check-prefix=CHECK-TWICE-MSG %s
//
// CHECK-TWICE: twice.cpp:1:11: warning: single-argument constructors must be marked explicit to avoid unintentional implicit conversions [google-explicit-constructor]
// CHECK-TWICE: twice.cpp:3:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]
// CHECK-TWICE-MSG: File '{{.*}}twice.cpp' was skipped due to compiler errors.
// CHECK-TWICE-MSG: Found compiler errors, but -fix-errors was not specified.

// run-clang-tidy.py and clang-tidy-diff.py forward the option.
// RUN: not %run_clang_tidy -p %t.dir -checks='-*,google-explicit-constructor' 2>&1 | FileCheck -check-prefix=CHECK-SCRIPT-SKIP %s
// RUN: not %run_clang_tidy -p %t.dir -checks='-*,google-explicit-constructor' -allow-compilation-errors 2>&1 | FileCheck -check-prefix=CHECK-SCRIPT-ALLOW -implicit-check-not='was skipped' %s
// RUN: echo '#ifdef BROKEN' > %t.dir/twice.base
// RUN: echo 'unknown_type t();' >> %t.dir/twice.base
// RUN: echo '#endif' >> %t.dir/twice.base
// RUN: not diff -U0 %t.dir/twice.base %t.dir/twice.cpp > %t.dir/twice.diff
// RUN: not %clang_tidy_diff -checks='-*,google-explicit-constructor' -path %t.dir < %t.dir/twice.diff 2>&1 | FileCheck -check-prefix=CHECK-SCRIPT-SKIP %s
// RUN: not %clang_tidy_diff -checks='-*,google-explicit-constructor' -path %t.dir -allow-compilation-errors < %t.dir/twice.diff 2>&1 | FileCheck -check-prefix=CHECK-SCRIPT-ALLOW -implicit-check-not='was skipped' %s
//
// CHECK-SCRIPT-SKIP: File '{{.*}}twice.cpp' was skipped due to compiler errors.
// CHECK-SCRIPT-ALLOW: twice.cpp:1:11: warning: single-argument constructors must be marked explicit

class A { A(int i); };
// CHECK-ALLOW: :[[@LINE-1]]:11: warning: single-argument constructors must be marked explicit to avoid unintentional implicit conversions [google-explicit-constructor]
// CHECK-WERROR: :[[@LINE-2]]:11: warning: single-argument constructors must be marked explicit to avoid unintentional implicit conversions [google-explicit-constructor]
// CHECK-WARN: :[[@LINE-3]]:11: warning: single-argument constructors must be marked explicit to avoid unintentional implicit conversions [google-explicit-constructor]

#if defined(ERROR)
#define BAD(x) x * 2
// CHECK-ALLOW: :[[@LINE-1]]:18: warning: macro replacement list should be enclosed in parentheses [bugprone-macro-parentheses]
unknown_type f();
// CHECK-SKIP: :[[@LINE-1]]:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]
// CHECK-ALLOW: :[[@LINE-2]]:1: error: unknown type name 'unknown_type' [clang-diagnostic-error]
#elif defined(WERROR)
void g() { int unused_var; }
// CHECK-WERROR: :[[@LINE-1]]:16: error: unused variable 'unused_var' [clang-diagnostic-unused-variable]
#elif defined(WARN)
void h() { int unused_var; }
// CHECK-WARN: :[[@LINE-1]]:16: warning: unused variable 'unused_var' [clang-diagnostic-unused-variable]
#endif
