//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "ClangTidyProfiling.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallString.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/Format.h"
#include "llvm/Support/JSON.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/raw_ostream.h"
#include <algorithm>
#include <cinttypes>
#include <optional>
#include <system_error>
#include <utility>

#define DEBUG_TYPE "clang-tidy-profiling"

namespace clang::tidy {

ClangTidyProfiling::StorageParams::StorageParams(llvm::StringRef ProfilePrefix,
                                                 llvm::StringRef SourceFile)
    : Timestamp(std::chrono::system_clock::now()), SourceFilename(SourceFile) {
  llvm::SmallString<32> TimestampStr;
  llvm::raw_svector_ostream OS(TimestampStr);
  llvm::format_provider<decltype(Timestamp)>::format(Timestamp, OS,
                                                     "%Y%m%d%H%M%S%N");

  llvm::SmallString<256> FinalPrefix(ProfilePrefix);
  llvm::sys::path::append(FinalPrefix, TimestampStr);

  // So the full output name is: /ProfilePrefix/timestamp-inputfilename.json
  StoreFilename = llvm::Twine(FinalPrefix + "-" +
                              llvm::sys::path::filename(SourceFile) + ".json")
                      .str();
}

ClangTidyProfiling::ClangTidyProfiling(std::optional<StorageParams> Storage)
    : Storage(std::move(Storage)) {}

std::optional<ClangTidyProfiling::Phase>
ClangTidyProfiling::startPhase(std::optional<Phase> NewPhase) {
  const std::optional<Phase> OldPhase = CurrentPhase;
  if (OldPhase == NewPhase)
    return OldPhase;
  const llvm::TimeRecord Now =
      llvm::TimeRecord::getCurrentTime(/*Start=*/NewPhase.has_value());
  if (OldPhase) {
    llvm::TimeRecord &Time = PhaseTimes[static_cast<unsigned>(*OldPhase)];
    Time += Now;
    Time -= CurrentPhaseStart;
  }
  if (NewPhase)
    PhaseRan[static_cast<unsigned>(*NewPhase)] = true;
  CurrentPhase = NewPhase;
  CurrentPhaseStart = Now;
  return OldPhase;
}

std::vector<ClangTidyProfiling::Row> ClangTidyProfiling::getRows() const {
  llvm::TimeRecord InChecks;
  for (const auto &Entry : Records)
    InChecks += Entry.getValue();
  llvm::TimeRecord Traversal = getPhaseTime(Phase::Matching);
  Traversal -= InChecks;
  Traversal -= ParentMapTime;

  return {
      {"compiler-setup", "Compiler setup: driver and compiler instance",
       getPhaseTime(Phase::CompilerSetup)},
      {"check-setup", "Creating checks, registering matchers and callbacks",
       getPhaseTime(Phase::CheckSetup)},
      {"parsing", "Parsing and semantic analysis (1)",
       getPhaseTime(Phase::Parsing)},
      {"matching-checks", "AST matching: in checks (2)", InChecks},
      {"matching-parent-map", "AST matching: building the parent map (3)",
       ParentMapTime},
      {"matching-traversal", "AST matching: AST traversal and dispatch",
       Traversal},
      {"static-analyzer", "Clang Static Analyzer",
       getPhaseTime(Phase::StaticAnalyzer)},
      {"teardown", "Freeing the AST and the compiler instance",
       getPhaseTime(Phase::Teardown)},
  };
}

llvm::TimeRecord ClangTidyProfiling::getTotal() const {
  llvm::TimeRecord Total;
  for (const llvm::TimeRecord &Time : PhaseTimes)
    Total += Time;
  return Total;
}

static void printTitle(llvm::raw_ostream &OS, llvm::StringRef Title) {
  // Same layout as the tables of llvm::TimerGroup.
  OS << "===" << std::string(73, '-') << "===\n";
  OS.indent(Title.size() < 80 ? (80 - Title.size()) / 2 : 0) << Title << '\n';
  OS << "===" << std::string(73, '-') << "===\n";
}

static void printTime(llvm::raw_ostream &OS, llvm::StringRef What,
                      const llvm::TimeRecord &Time) {
  OS << "  " << What
     << llvm::format(": %5.4f seconds (%5.4f wall clock)",
                     Time.getProcessTime(), Time.getWallTime());
}

/// Prints the headers of the columns that printRow() prints.
static void printColumnHeaders(llvm::raw_ostream &OS,
                               const llvm::TimeRecord &Total,
                               llvm::StringRef NameHeader) {
  if (Total.getUserTime())
    OS << "   ---User Time---";
  if (Total.getSystemTime())
    OS << "   --System Time--";
  if (Total.getProcessTime())
    OS << "   --User+System--";
  OS << "   ---Wall Time---";
  if (Total.getMemUsed())
    OS << "  ---Mem---";
  if (Total.getInstructionsExecuted())
    OS << "  ---Instr---";
  OS << "  --- " << NameHeader << " ---\n";
}

/// Like TimeRecord::print(), but rows that are computed as differences of
/// times show rounding errors as 0 instead of as tiny negative times.
static void printRow(llvm::raw_ostream &OS, const llvm::TimeRecord &Time,
                     const llvm::TimeRecord &Total, llvm::StringRef Name) {
  const auto PrintValue = [&](double Value, double TotalValue) {
    Value = std::max(Value, 0.0);
    OS << llvm::format("  %7.4f (%5.1f%%)", Value, Value * 100 / TotalValue);
  };
  if (Total.getUserTime())
    PrintValue(Time.getUserTime(), Total.getUserTime());
  if (Total.getSystemTime())
    PrintValue(Time.getSystemTime(), Total.getSystemTime());
  if (Total.getProcessTime())
    PrintValue(Time.getProcessTime(), Total.getProcessTime());
  if (Total.getWallTime())
    PrintValue(Time.getWallTime(), Total.getWallTime());
  else
    OS << "        -----     ";
  OS << "  ";
  if (Total.getMemUsed())
    OS << llvm::format("%9" PRId64 "  ",
                       static_cast<int64_t>(Time.getMemUsed()));
  if (Total.getInstructionsExecuted())
    OS << llvm::format("%9" PRId64 "  ",
                       static_cast<int64_t>(Time.getInstructionsExecuted()));
  OS << Name << '\n';
}

void ClangTidyProfiling::printRunReport(llvm::raw_ostream &OS,
                                        llvm::ArrayRef<ClangTidyProfiling> TUs,
                                        const llvm::TimeRecord &Startup,
                                        const llvm::TimeRecord &Processing,
                                        const llvm::TimeRecord &Reporting) {
  // Add up the rows of all translation units.
  std::vector<Row> TURows = ClangTidyProfiling().getRows();
  bool StaticAnalyzerRan = false;
  for (const ClangTidyProfiling &TU : TUs) {
    for (auto [Sum, R] : llvm::zip_equal(TURows, TU.getRows()))
      Sum.Time += R.Time;
    StaticAnalyzerRan |= TU.phaseRan(Phase::StaticAnalyzer);
  }

  std::vector<Row> Rows;
  Rows.push_back(
      {"startup", "Startup: command line, configuration files", Startup});
  llvm::TimeRecord Other = Processing;
  for (const Row &R : TURows) {
    Other -= R.Time;
    if (R.Key == "static-analyzer" && !StaticAnalyzerRan)
      continue;
    Rows.push_back(R);
  }
  Rows.push_back({"other", "Other", Other});
  Rows.push_back(
      {"reporting", "Printing diagnostics, applying fixes", Reporting});

  llvm::TimeRecord Total = Startup;
  Total += Processing;
  Total += Reporting;

  printTitle(OS, "clang-tidy run time breakdown");
  printTime(OS, "Total Execution Time", Total);
  OS << "\n  Translation units: " << TUs.size() << "\n\n";
  printColumnHeaders(OS, Total, "Phase");
  for (const Row &R : Rows)
    printRow(OS, R.Time, Total, R.Description);
  printRow(OS, Total, Total, "Total");
  OS << '\n';
  OS << "  (1) Includes the time spent in preprocessor callbacks of checks.\n"
        "  (2) The time of each check is listed below.\n"
        "  (3) Needed by hasParent(), hasAncestor() and "
        "ASTContext::getParents().\n\n";

  for (const ClangTidyProfiling &TU : TUs)
    TU.printChecksTable(OS);
  OS.flush();
}

void ClangTidyProfiling::printChecksTable(llvm::raw_ostream &OS) const {
  std::vector<std::pair<llvm::StringRef, llvm::TimeRecord>> Checks;
  llvm::TimeRecord InChecks;
  for (const auto &Entry : Records) {
    Checks.emplace_back(Entry.getKey(), Entry.getValue());
    InChecks += Entry.getValue();
  }
  // The most expensive check first, like in the tables of llvm::TimerGroup.
  llvm::sort(Checks, [](const auto &L, const auto &R) {
    if (L.second.getWallTime() != R.second.getWallTime())
      return L.second.getWallTime() > R.second.getWallTime();
    return L.first < R.first;
  });

  printTitle(OS, "clang-tidy checks profiling");
  if (!SourceFilename.empty())
    OS << "  File: " << SourceFilename << '\n';
  // Percentages are of the time spent on the file, if it was measured.
  const llvm::TimeRecord FileTotal = getTotal();
  const bool HasFileTotal = FileTotal.getWallTime() > 0;
  if (HasFileTotal) {
    printTime(OS, "Time spent on the file", FileTotal);
    OS << '\n';
  }
  printTime(OS, "Time spent in checks", InChecks);
  if (HasFileTotal)
    OS << llvm::format(", %.1f%%",
                       InChecks.getWallTime() * 100 / FileTotal.getWallTime());
  OS << "\n\n";

  const llvm::TimeRecord &Base = HasFileTotal ? FileTotal : InChecks;
  printColumnHeaders(OS, Base, "Name");
  for (const auto &[Name, Time] : Checks)
    printRow(OS, Time, Base, Name);
  printRow(OS, InChecks, Base, "All checks");
  OS << '\n';
}

void ClangTidyProfiling::printAsJSON(llvm::raw_ostream &OS,
                                     llvm::TimerGroup &TG) const {
  assert(Storage && "We should have a filename.");
  std::string TimestampStr;
  llvm::raw_string_ostream TmpOS(TimestampStr);
  // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
  TmpOS << Storage->Timestamp;

  llvm::json::OStream JOS(OS, 2);
  JOS.object([&] {
    JOS.attribute("file", Storage->SourceFilename);
    JOS.attribute("timestamp", TimestampStr);
    JOS.attributeBegin("profile");
    JOS.rawValue([&](llvm::raw_ostream &ROS) {
      ROS << "{\n";
      TG.printJSONValues(ROS, "");
      ROS << "\n}";
    });
    JOS.attributeEnd();
    const auto PrintTime = [&](llvm::StringRef Key,
                               const llvm::TimeRecord &Time) {
      JOS.attributeObject(Key, [&] {
        JOS.attribute("wall", Time.getWallTime());
        JOS.attribute("user", Time.getUserTime());
        JOS.attribute("sys", Time.getSystemTime());
      });
    };
    JOS.attributeObject("phases", [&] {
      for (const Row &R : getRows())
        PrintTime(R.Key, R.Time);
      PrintTime("total", getTotal());
    });
  });
  OS << "\n";
  OS.flush();
}

void ClangTidyProfiling::storeProfileData(llvm::TimerGroup &TG) const {
  assert(Storage && "We should have a filename.");
  llvm::SmallString<256> OutputDirectory(Storage->StoreFilename);
  llvm::sys::path::remove_filename(OutputDirectory);
  if (const std::error_code EC =
          llvm::sys::fs::create_directories(OutputDirectory)) {
    llvm::errs() << "Unable to create output directory '" << OutputDirectory
                 << "': " << EC.message() << "\n";
    return;
  }

  std::error_code EC;
  llvm::raw_fd_ostream OS(Storage->StoreFilename, EC, llvm::sys::fs::OF_None);
  if (EC) {
    llvm::errs() << "Error opening output file '" << Storage->StoreFilename
                 << "': " << EC.message() << "\n";
    return;
  }

  printAsJSON(OS, TG);
}

void ClangTidyProfiling::report() {
  if (!Storage) {
    printChecksTable(llvm::errs());
    llvm::errs().flush();
    return;
  }
  llvm::TimerGroup TG{"clang-tidy", "clang-tidy checks profiling", Records};
  storeProfileData(TG);
}

} // namespace clang::tidy
