//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_TOOLS_EXTRA_CLANG_TIDY_CLANGTIDYPROFILING_H
#define LLVM_CLANG_TOOLS_EXTRA_CLANG_TIDY_CLANGTIDYPROFILING_H

#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/Support/Chrono.h"
#include "llvm/Support/Timer.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace llvm {
class raw_ostream;
} // namespace llvm

namespace clang::tidy {

/// Where the time of processing one translation unit went.
class ClangTidyProfiling {
public:
  struct StorageParams {
    llvm::sys::TimePoint<> Timestamp;
    std::string SourceFilename;
    std::string StoreFilename;

    StorageParams() = default;

    StorageParams(llvm::StringRef ProfilePrefix, llvm::StringRef SourceFile);
  };

  /// Consecutive, non-overlapping phases of processing a translation unit.
  enum class Phase {
    /// Running the compiler driver and creating the compiler instance.
    CompilerSetup,
    /// Creating the checks and registering their matchers and callbacks.
    CheckSetup,
    /// Preprocessing, parsing and semantic analysis. This includes the
    /// preprocessor callbacks of the checks.
    Parsing,
    /// Running the AST matchers of the checks and their callbacks.
    Matching,
    /// Running the Clang Static Analyzer.
    StaticAnalyzer,
    /// Destroying the AST and the compiler instance.
    Teardown,
  };
  static constexpr unsigned NumPhases =
      static_cast<unsigned>(Phase::Teardown) + 1;

  ClangTidyProfiling() = default;

  explicit ClangTidyProfiling(std::optional<StorageParams> Storage);

  /// Sets where report() stores the profile. If not set, report() prints it.
  void setStorage(std::optional<StorageParams> NewStorage) {
    Storage = std::move(NewStorage);
  }
  bool hasStorage() const { return Storage.has_value(); }

  /// Ends the phase being timed, if any, and starts timing \p NewPhase, if
  /// set. Returns the phase that was being timed, so that it can be resumed.
  std::optional<Phase> startPhase(std::optional<Phase> NewPhase);

  /// Stores the profile as JSON if a storage location was set, otherwise
  /// prints the time spent in each check to stderr.
  void report();

  /// Prints where the time of a whole run went: first the phases of all
  /// translation units together, plus the parts of the run outside of them,
  /// then the time spent in each check, for each translation unit.
  /// \param Startup Reading the command line and the configuration.
  /// \param Processing Processing all translation units.
  /// \param Reporting Printing diagnostics, applying and exporting fixes.
  static void printRunReport(llvm::raw_ostream &OS,
                             llvm::ArrayRef<ClangTidyProfiling> TUs,
                             const llvm::TimeRecord &Startup,
                             const llvm::TimeRecord &Processing,
                             const llvm::TimeRecord &Reporting);

  /// The main source file of the translation unit.
  std::string SourceFilename;

  /// Time spent in each check.
  llvm::StringMap<llvm::TimeRecord> Records;

  /// Time spent building the parent map for hasParent(), hasAncestor() and
  /// ASTContext::getParents(). It is part of the \c Phase::Matching time, but
  /// not of the time of any check.
  llvm::TimeRecord ParentMapTime;

private:
  struct Row {
    llvm::StringRef Key;
    llvm::StringRef Description;
    llvm::TimeRecord Time;
  };
  /// The breakdown of the time spent on the translation unit.
  std::vector<Row> getRows() const;
  /// The time spent on the translation unit.
  llvm::TimeRecord getTotal() const;
  llvm::TimeRecord getPhaseTime(Phase P) const {
    return PhaseTimes[static_cast<unsigned>(P)];
  }
  bool phaseRan(Phase P) const { return PhaseRan[static_cast<unsigned>(P)]; }

  void printChecksTable(llvm::raw_ostream &OS) const;
  void printAsJSON(llvm::raw_ostream &OS, llvm::TimerGroup &TG) const;
  void storeProfileData(llvm::TimerGroup &TG) const;

  std::optional<StorageParams> Storage;
  std::array<llvm::TimeRecord, NumPhases> PhaseTimes;
  std::array<bool, NumPhases> PhaseRan{};
  std::optional<Phase> CurrentPhase;
  llvm::TimeRecord CurrentPhaseStart;
};

} // namespace clang::tidy

#endif // LLVM_CLANG_TOOLS_EXTRA_CLANG_TIDY_CLANGTIDYPROFILING_H
