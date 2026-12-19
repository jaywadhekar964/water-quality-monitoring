#include <gtest/gtest.h>

#include <cstdio>
#include <cstring>

extern "C" {
#include "record.h"
}

namespace {
WaterSample MakeSample(const char *id, const char *location = "Central Plant")
{
    WaterSample sample{};
    std::snprintf(sample.id, sizeof(sample.id), "%s", id);
    std::snprintf(sample.location, sizeof(sample.location), "%s", location);
    sample.date = {19, 12, 2026};
    sample.parameters = {7.2, 0.5, 7.0, 24.0, 0.3};
    return sample;
}
}

TEST(RecordTest, InitialisesEmptyStoreAndAddsSample)
{
    WaterSampleStore store{};
    WaterSample sample = MakeSample("WQ-1");
    EXPECT_EQ(record_store_init(&store), RECORD_OK);
    EXPECT_EQ(store.count, 0U);
    EXPECT_EQ(record_add(&store, &sample), RECORD_OK);
    EXPECT_EQ(store.count, 1U);
}

TEST(RecordTest, FindsSampleByExactId)
{
    WaterSampleStore store{};
    WaterSample sample = MakeSample("WQ-2");
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &sample), RECORD_OK);
    ASSERT_NE(record_find_by_id(&store, "WQ-2"), nullptr);
    EXPECT_STREQ(record_find_by_id(&store, "WQ-2")->location, "Central Plant");
    EXPECT_EQ(record_find_by_id(&store, "wq-2"), nullptr);
}

TEST(RecordTest, RejectsDuplicateIds)
{
    WaterSampleStore store{};
    WaterSample first = MakeSample("WQ-3");
    WaterSample second = MakeSample("WQ-3", "North Zone");
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &first), RECORD_OK);
    EXPECT_EQ(record_add(&store, &second), RECORD_DUPLICATE_ID);
    EXPECT_EQ(store.count, 1U);
}

TEST(RecordTest, UpdatesRecordAndCanChangeItsId)
{
    WaterSampleStore store{};
    WaterSample original = MakeSample("WQ-4");
    WaterSample changed = MakeSample("WQ-4A", "South Tank");
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &original), RECORD_OK);
    EXPECT_EQ(record_update(&store, "WQ-4", &changed), RECORD_OK);
    EXPECT_EQ(record_find_by_id(&store, "WQ-4"), nullptr);
    ASSERT_NE(record_find_by_id(&store, "WQ-4A"), nullptr);
    EXPECT_STREQ(record_find_by_id(&store, "WQ-4A")->location, "South Tank");
}

TEST(RecordTest, DeleteCompactsStoreAndReportsMissingId)
{
    WaterSampleStore store{};
    WaterSample first = MakeSample("WQ-5");
    WaterSample second = MakeSample("WQ-6");
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &first), RECORD_OK);
    ASSERT_EQ(record_add(&store, &second), RECORD_OK);
    EXPECT_EQ(record_delete(&store, "WQ-5"), RECORD_OK);
    EXPECT_EQ(store.count, 1U);
    EXPECT_NE(record_find_by_id(&store, "WQ-6"), nullptr);
    EXPECT_EQ(record_delete(&store, "missing"), RECORD_NOT_FOUND);
}

TEST(RecordTest, ClassifiesSafeWarningAndUnsafeSamples)
{
    WaterSample sample = MakeSample("WQ-7");
    EXPECT_EQ(record_get_quality_status(&sample), QUALITY_SAFE);
    sample.parameters.ph = 6.4;
    EXPECT_EQ(record_get_quality_status(&sample), QUALITY_WARNING);
    sample.parameters.turbidity_ntu = 5.01;
    EXPECT_EQ(record_get_quality_status(&sample), QUALITY_UNSAFE);
}

TEST(RecordTest, ThresholdEdgesAreInclusiveAsDocumented)
{
    WaterSample sample = MakeSample("WQ-8");
    sample.parameters.ph = PH_SAFE_MIN;
    sample.parameters.turbidity_ntu = TURBIDITY_SAFE_MAX;
    sample.parameters.dissolved_oxygen_mg_l = DO_SAFE_MIN;
    sample.parameters.temperature_c = TEMPERATURE_SAFE_MAX;
    sample.parameters.chlorine_mg_l = CHLORINE_SAFE_MIN;
    EXPECT_EQ(record_get_quality_status(&sample), QUALITY_SAFE);
    sample.parameters.turbidity_ntu = TURBIDITY_WARNING_MAX + 0.01;
    EXPECT_EQ(record_get_quality_status(&sample), QUALITY_UNSAFE);
}

TEST(RecordTest, CalculatesLocationAverageMinimumAndMaximum)
{
    WaterSampleStore store{};
    WaterSample first = MakeSample("WQ-9", "Central Plant");
    WaterSample second = MakeSample("WQ-10", "central plant");
    LocationStatistics statistics{};
    second.parameters.ph = 8.0;
    second.parameters.turbidity_ntu = 1.0;
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    ASSERT_EQ(record_add(&store, &first), RECORD_OK);
    ASSERT_EQ(record_add(&store, &second), RECORD_OK);
    ASSERT_EQ(record_calculate_location_statistics(&store, "CENTRAL PLANT",
                                                   &statistics), RECORD_OK);
    EXPECT_EQ(statistics.sample_count, 2U);
    EXPECT_DOUBLE_EQ(statistics.ph.average, 7.6);
    EXPECT_DOUBLE_EQ(statistics.ph.minimum, 7.2);
    EXPECT_DOUBLE_EQ(statistics.ph.maximum, 8.0);
}

TEST(RecordTest, EnforcesMaximumRecordCapacity)
{
    WaterSampleStore store{};
    ASSERT_EQ(record_store_init(&store), RECORD_OK);
    for (size_t index = 0U; index < static_cast<size_t>(MAX_RECORDS); ++index) {
        char id[MAX_ID_LENGTH + 1]{};
        WaterSample sample{};
        std::snprintf(id, sizeof(id), "R%04zu", index);
        sample = MakeSample(id);
        ASSERT_EQ(record_add(&store, &sample), RECORD_OK);
    }
    WaterSample extra = MakeSample("EXTRA");
    EXPECT_EQ(record_add(&store, &extra), RECORD_FULL);
    EXPECT_EQ(store.count, static_cast<size_t>(MAX_RECORDS));
}
