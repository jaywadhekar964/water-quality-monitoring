#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

extern "C" {
#include "file_handler.h"
#include "record.h"
#include "report.h"
}

namespace {
class ScopedTempFiles {
public:
    explicit ScopedTempFiles(const char *base_path) : path_(base_path) {}
    ~ScopedTempFiles()
    {
        const std::string temporary = path_ + ".tmp";
        const std::string backup = path_ + ".bak";
        std::remove(path_.c_str());
        std::remove(temporary.c_str());
        std::remove(backup.c_str());
    }

private:
    std::string path_;
};

WaterSample MakeReportSample(const char *id, int day, double turbidity)
{
    WaterSample sample{};
    std::snprintf(sample.id, sizeof(sample.id), "%s", id);
    std::snprintf(sample.location, sizeof(sample.location), "%s", "Plant A");
    sample.date = {day, 12, 2026};
    sample.parameters = {7.2, turbidity, 7.0, 24.0, 0.3};
    return sample;
}

std::string ReadFile(const char *path)
{
    std::ifstream input(path);
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}
}

TEST(ReportTest, SortsRecordsById)
{
    WaterSampleStore store{};
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    WaterSample later = MakeReportSample("WQ-9", 9, 0.5);
    WaterSample earlier = MakeReportSample("WQ-2", 2, 0.5);
    ASSERT_EQ(record_add(&store, &later), RECORD_OK);
    ASSERT_EQ(record_add(&store, &earlier), RECORD_OK);
    EXPECT_EQ(report_sort_records(&store, SORT_BY_ID), REPORT_OK);
    EXPECT_STREQ(store.records[0].id, "WQ-2");
    EXPECT_STREQ(store.records[1].id, "WQ-9");
}

TEST(ReportTest, SortsByDateAndUsesIdAsTieBreaker)
{
    WaterSampleStore store{};
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    WaterSample later = MakeReportSample("WQ-B", 12, 0.5);
    WaterSample same_date = MakeReportSample("WQ-A", 12, 0.5);
    WaterSample earlier = MakeReportSample("WQ-C", 1, 0.5);
    ASSERT_EQ(record_add(&store, &later), RECORD_OK);
    ASSERT_EQ(record_add(&store, &same_date), RECORD_OK);
    ASSERT_EQ(record_add(&store, &earlier), RECORD_OK);
    EXPECT_EQ(report_sort_records(&store, SORT_BY_DATE), REPORT_OK);
    EXPECT_STREQ(store.records[0].id, "WQ-C");
    EXPECT_STREQ(store.records[1].id, "WQ-A");
    EXPECT_STREQ(store.records[2].id, "WQ-B");
}

TEST(ReportTest, RejectsInvalidSortOrder)
{
    WaterSampleStore store{};
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    EXPECT_EQ(report_sort_records(&store, static_cast<SortOrder>(99)),
              REPORT_INVALID_ORDER);
    EXPECT_EQ(report_sort_records(nullptr, SORT_BY_ID), REPORT_INVALID_ARGUMENT);
}

TEST(ReportTest, GeneratesSummaryWithUnsafeSampleList)
{
    const char *path = "test_summary_report.tmp";
    ScopedTempFiles cleanup(path);
    WaterSampleStore store{};
    WaterSample safe = MakeReportSample("WQ-SAFE", 1, 0.5);
    WaterSample unsafe = MakeReportSample("WQ-BAD", 2, 8.0);
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &safe), RECORD_OK);
    ASSERT_EQ(record_add(&store, &unsafe), RECORD_OK);
    EXPECT_EQ(report_generate_summary(&store, path), REPORT_OK);
    const std::string report = ReadFile(path);
    EXPECT_NE(report.find("Total samples : 2"), std::string::npos);
    EXPECT_NE(report.find("SAFE          : 1"), std::string::npos);
    EXPECT_NE(report.find("UNSAFE        : 1"), std::string::npos);
    EXPECT_NE(report.find("WQ-BAD"), std::string::npos);
    EXPECT_EQ(report.find("WQ-SAFE"), std::string::npos);
}

TEST(ReportTest, EmptyStoreProducesValidSummary)
{
    const char *path = "test_empty_report.tmp";
    ScopedTempFiles cleanup(path);
    WaterSampleStore store{};
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    EXPECT_EQ(report_generate_summary(&store, path), REPORT_OK);
    EXPECT_NE(ReadFile(path).find("No unsafe samples."), std::string::npos);
}

TEST(ReportTest, SavesAndLoadsTextRecords)
{
    const char *path = "test_records_roundtrip.tmp";
    ScopedTempFiles cleanup(path);
    WaterSampleStore source{};
    WaterSampleStore loaded{};
    WaterSample sample = MakeReportSample("WQ-ROUND", 19, 0.75);
    size_t loaded_count = 0U;
    size_t error_line = 0U;
    ASSERT_EQ(record_store_init(&source), RECORD_OK);
    ASSERT_EQ(record_store_init(&loaded), RECORD_OK);
    ASSERT_EQ(record_add(&source, &sample), RECORD_OK);
    EXPECT_EQ(file_save(path, &source), FILE_STATUS_OK);
    EXPECT_EQ(file_load(path, &loaded, &loaded_count, &error_line), FILE_STATUS_OK);
    EXPECT_EQ(loaded_count, 1U);
    ASSERT_NE(record_find_by_id(&loaded, "WQ-ROUND"), nullptr);
    EXPECT_DOUBLE_EQ(record_find_by_id(&loaded, "WQ-ROUND")->parameters.ph, 7.2);
}

TEST(ReportTest, RejectsMalformedFileWithoutReplacingExistingStore)
{
    const char *path = "test_bad_records.tmp";
    ScopedTempFiles cleanup(path);
    WaterSampleStore store{};
    WaterSample existing = MakeReportSample("KEEP", 19, 0.5);
    size_t loaded_count = 0U;
    size_t error_line = 0U;
    {
        std::ofstream output(path);
        output << "BROKEN|line|not-a-date|7.0|0.5|7.0|24.0|0.3\n";
    }
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &existing), RECORD_OK);
    EXPECT_EQ(file_load(path, &store, &loaded_count, &error_line),
              FILE_STATUS_INVALID_DATA);
    EXPECT_EQ(error_line, 1U);
    EXPECT_EQ(store.count, 1U);
    EXPECT_NE(record_find_by_id(&store, "KEEP"), nullptr);
}
