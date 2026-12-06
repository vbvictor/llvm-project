// RUN: %check_clang_tidy -std=c++11-or-later %s cert-err51-cpp %t -- -- -fexceptions
// RUN: %check_clang_tidy -std=c++11-or-later -check-suffix=CATCH-ALL %s cert-err51-cpp %t -- -- -fexceptions -DCATCH_ALL
// RUN: %check_clang_tidy -std=c++11-or-later -check-suffixes=,THREAD %s cert-err51-cpp %t -- \
// RUN:     -config="{CheckOptions: {cert-err51-cpp.FunctionsThatShouldNotThrow: 'threadStart,safeThreadStart'}}" \
// RUN:     -- -fexceptions

// Functions that bugprone-exception-escape checks by default, but are out of
// the scope of ERR51-CPP.

struct ThrowingDestructor {
  ~ThrowingDestructor() { throw 1; }
};

struct ThrowingMove {
  ThrowingMove(ThrowingMove &&) { throw 1; }
  ThrowingMove &operator=(ThrowingMove &&) { throw 1; }
};

void swap(int &, int &) { throw 1; }
void iter_swap(int &, int &) { throw 1; }
void iter_move(int &) { throw 1; }

void throwingNoexcept() noexcept { throw 1; }

void throwingFunction() { throw 1; }

// Thread entry functions are only checked if they are listed in the
// FunctionsThatShouldNotThrow option.
void threadStart() {
  // CHECK-MESSAGES-THREAD: :[[@LINE-1]]:6: warning: an exception may be thrown in function 'threadStart' which should not throw exceptions [cert-err51-cpp]
  throwingFunction();
}
// CHECK-MESSAGES-THREAD: :[[@LINE-8]]:27: note: frame #0: unhandled exception of type 'int' may be thrown in function 'throwingFunction' here
// CHECK-MESSAGES-THREAD: :[[@LINE-3]]:3: note: frame #1: function 'threadStart' calls function 'throwingFunction' here

void safeThreadStart() {
  try {
    throwingFunction();
  } catch (...) {
  }
}

#ifdef CATCH_ALL

// CHECK-MESSAGES-CATCH-ALL-NOT: warning:
int main() {
  try {
    throwingFunction();
  } catch (...) {
  }
  return 0;
}

#else

int main() {
  // CHECK-MESSAGES: :[[@LINE-1]]:5: warning: an exception may be thrown in function 'main' which should not throw exceptions [cert-err51-cpp]
  throwingFunction();
  return 0;
}
// CHECK-MESSAGES: :[[@LINE-36]]:27: note: frame #0: unhandled exception of type 'int' may be thrown in function 'throwingFunction' here
// CHECK-MESSAGES: :[[@LINE-4]]:3: note: frame #1: function 'main' calls function 'throwingFunction' here

#endif
