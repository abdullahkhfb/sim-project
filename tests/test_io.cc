#include <gtest/gtest.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "clinic/clinic_config.h"
#include "core/discrete_distribution.h"
#include "io/csv_export.h"
#include "store/store_config.h"
#include "study/clinic_study.h"
#include "study/store_study.h"

namespace {

using core::ProbabilitySource;

study::ClinicStudy SmallClinicStudy() {
  study::ClinicStudySettings settings(
      clinic::MakeClinicConfig(ProbabilitySource::kSpecification, 0));
  settings.replications = 8;
  return study::RunClinicStudy(settings, nullptr);
}

study::StoreStudy SmallStoreStudy() {
  study::StoreStudySettings settings(
      store::MakeStoreConfig(ProbabilitySource::kSpecification, 0));
  settings.replications = 4;
  settings.sweep_replications = 3;
  settings.run_days = 40;
  settings.max_review_period = 3;
  settings.order_levels_a = {40, 100};
  settings.order_levels_b = {10, 20};
  return study::RunStoreStudy(settings, nullptr);
}

std::vector<std::string> Lines(const std::string& text) {
  std::vector<std::string> lines;
  std::istringstream in(text);
  for (std::string line; std::getline(in, line);) {
    lines.push_back(line);
  }
  return lines;
}

std::vector<std::string> Fields(const std::string& line) {
  std::vector<std::string> fields(1);
  bool quoted = false;
  for (char c : line) {
    if (c == '"') {
      quoted = !quoted;
    } else if (c == ',' && !quoted) {
      fields.emplace_back();
    } else {
      fields.back() += c;
    }
  }
  return fields;
}

class TempFiles : public testing::Test {
 protected:
  void SetUp() override {
    directory_ = std::filesystem::temp_directory_path() /
                 ("modsim_io_test_" + std::to_string(counter_++));
    std::filesystem::create_directories(directory_);
  }
  void TearDown() override { std::filesystem::remove_all(directory_); }

  std::string Path(const std::string& name) const {
    return (directory_ / name).string();
  }

  static std::string Read(const std::string& path) {
    std::ifstream in(path);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
  }

  std::filesystem::path directory_;
  static int counter_;
};

int TempFiles::counter_ = 0;

TEST(CsvExportTest, ClinicCsvHasOneRowPerMeasureTheoryAndComparison) {
  const study::ClinicStudy study = SmallClinicStudy();
  std::ostringstream out;
  io::WriteClinicCsv(out, study);
  const std::vector<std::string> lines = Lines(out.str());
  ASSERT_EQ(lines.size(), 1u + 19u + 5u + 10u);
  EXPECT_EQ(lines[0],
            "section,name,mean,ci95_half_width,theoretical,matches_theory");
  for (const std::string& line : lines) {
    EXPECT_EQ(Fields(line).size(), 6u) << line;
  }
}

TEST(CsvExportTest, ClinicCsvValuesMatchTheStudy) {
  const study::ClinicStudy study = SmallClinicStudy();
  std::ostringstream out;
  io::WriteClinicCsv(out, study);
  bool found = false;
  for (const std::string& line : Lines(out.str())) {
    const std::vector<std::string> f = Fields(line);
    if (f[1] == "nurse queue, middle-age") {
      EXPECT_NEAR(std::stod(f[2]),
                  study.two_doctors.wait_nurse_middle_age.mean(), 1e-4);
      found = true;
    }
    if (f[0] == "5. Portion of idle time (%)" && f[1] == "nurse") {
      EXPECT_NEAR(std::stod(f[2]), study.two_doctors.idle_nurse.mean() * 100.0,
                  1e-3);
    }
  }
  EXPECT_TRUE(found);
}

TEST(CsvExportTest, TheoryRowsStateWhetherTheyMatch) {
  const study::ClinicStudy study = SmallClinicStudy();
  std::ostringstream out;
  io::WriteClinicCsv(out, study);
  int theory_rows = 0;
  for (const std::string& line : Lines(out.str())) {
    const std::vector<std::string> f = Fields(line);
    if (f[0] == "theory check") {
      ++theory_rows;
      EXPECT_TRUE(f[5] == "yes" || f[5] == "no") << line;
      EXPECT_FALSE(f[4].empty());
    }
  }
  EXPECT_EQ(theory_rows, 5);
}

TEST(CsvExportTest, StoreCsvAndSweepCsvHaveExpectedRows) {
  const study::StoreStudy study = SmallStoreStudy();
  std::ostringstream summary;
  io::WriteStoreCsv(summary, study);
  EXPECT_EQ(Lines(summary.str()).size(), 1u + 6u + 3u);

  std::ostringstream sweeps;
  io::WriteStoreSweepCsv(sweeps, study);
  const std::vector<std::string> lines = Lines(sweeps.str());
  ASSERT_EQ(lines.size(), 1u + 3u + 4u);
  EXPECT_EQ(lines[0],
            "sweep,review_period,order_up_to_a,order_up_to_b,mean_profit,"
            "ci95_half_width");
  EXPECT_EQ(Fields(lines[1])[0], "review_period");
  EXPECT_EQ(Fields(lines[4])[0], "order_levels");
  EXPECT_EQ(Fields(lines[4])[2], "40");
  EXPECT_EQ(Fields(lines[7])[2], "100");
  EXPECT_EQ(Fields(lines[7])[3], "20");
}

TEST(CsvExportTest, InsertBeforeExtensionKeepsDirectoriesIntact) {
  EXPECT_EQ(io::InsertBeforeExtension("a.csv", "_x"), "a_x.csv");
  EXPECT_EQ(io::InsertBeforeExtension("a.b.csv", "_x"), "a.b_x.csv");
  EXPECT_EQ(io::InsertBeforeExtension("dir.v2/a", "_x"), "dir.v2/a_x");
  EXPECT_EQ(io::InsertBeforeExtension("dir.v2\\a", "_x"), "dir.v2\\a_x");
  EXPECT_EQ(io::InsertBeforeExtension("a", "_x"), "a_x");
}

TEST_F(TempFiles, SaveClinicCsvWritesAFileThatMatchesTheStream) {
  const study::ClinicStudy study = SmallClinicStudy();
  const std::string path = Path("clinic.csv");
  ASSERT_TRUE(io::SaveClinicCsv(path, study));
  std::ostringstream expected;
  io::WriteClinicCsv(expected, study);
  EXPECT_EQ(Read(path), expected.str());
}

TEST_F(TempFiles, SaveStoreCsvWritesSummaryAndSweepFiles) {
  const study::StoreStudy study = SmallStoreStudy();
  const std::string path = Path("store.csv");
  ASSERT_TRUE(io::SaveStoreCsv(path, study));
  std::ostringstream summary;
  io::WriteStoreCsv(summary, study);
  std::ostringstream sweeps;
  io::WriteStoreSweepCsv(sweeps, study);
  EXPECT_EQ(Read(path), summary.str());
  EXPECT_EQ(Read(Path("store_sweeps.csv")), sweeps.str());
}

TEST_F(TempFiles, SavingToAMissingDirectoryFails) {
  const std::string path = Path("missing/clinic.csv");
  EXPECT_FALSE(io::SaveClinicCsv(path, SmallClinicStudy()));
  EXPECT_FALSE(io::SaveStoreCsv(path, SmallStoreStudy()));
}

}  // namespace
