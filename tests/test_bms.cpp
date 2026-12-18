#include <cstdio>
#include <fstream>
#include <string>
#include <limits>

#include <gtest/gtest.h>

extern "C" {
#include "bms.h"
#include "input.h"
#include "report.h"
#include "storage.h"
}

namespace {

BmsReading makeReading(unsigned int id, const double *cells, size_t count,double current = 5.0, double temperature = 25.0)
{
    BmsReading reading{};
    reading.id = id;
    reading.pack_current_a = current;
    reading.temperature_c = temperature;
    reading.cell_count = count;
    for (size_t i = 0U; i < count && i < BMS_MAX_CELLS; ++i) {
        reading.cell_voltage_v[i] = cells[i];
        reading.pack_voltage_v += cells[i];
    }
    return reading;
}

BmsReading makeFourCellReading(unsigned int id, double voltage = 3.7,double current = 5.0, double temperature = 25.0)
{
    const double cells[4] = {voltage, voltage, voltage, voltage};
    return makeReading(id, cells, 4U, current, temperature);
}

}  // namespace

TEST(BmsValidationTest, AcceptsValidReading)
{
    BmsReading reading = makeFourCellReading(1U);
    EXPECT_EQ(bms_validate_reading(&reading), BMS_OK);
}

TEST(BmsValidationTest, RejectsNullPointer)
{
    EXPECT_EQ(bms_validate_reading(nullptr), BMS_ERROR_INVALID_ARGUMENT);
}

TEST(BmsValidationTest, RejectsCellCountAboveSix)
{
    BmsReading reading = makeFourCellReading(2U);
    reading.cell_count = BMS_MAX_CELLS + 1U;
    EXPECT_EQ(bms_validate_reading(&reading), BMS_ERROR_INVALID_READING);
}

TEST(BmsValidationTest, RejectsPackVoltageMismatch)
{
    BmsReading reading = makeFourCellReading(3U);
    reading.pack_voltage_v = 20.0;
    EXPECT_EQ(bms_validate_reading(&reading), BMS_ERROR_INVALID_READING);
}

TEST(BmsValidationTest, AcceptsMaximumSixCells)
{
    const double cells[BMS_MAX_CELLS] = {3.5, 3.5, 3.5, 3.5, 3.5, 3.5};
    BmsReading reading = makeReading(5U, cells, BMS_MAX_CELLS);
    EXPECT_EQ(bms_validate_reading(&reading), BMS_OK);
}

TEST(BmsAnalysisTest, CalculatesPowerAndNormalStatus)
{
    BmsReading reading = makeFourCellReading(10U, 3.7, 5.0, 25.0);
    ASSERT_EQ(bms_evaluate_reading(&reading), BMS_OK);
    EXPECT_DOUBLE_EQ(reading.power_w, 74.0);
    EXPECT_EQ(reading.status, BMS_STATUS_NORMAL);
}

TEST(BmsAnalysisTest, DetectsLowCellVoltageWarning)
{
    BmsReading reading = makeFourCellReading(11U, 3.1);
    ASSERT_EQ(bms_evaluate_reading(&reading), BMS_OK);
    EXPECT_EQ(reading.status, BMS_STATUS_WARNING);
}

TEST(BmsAnalysisTest, DetectsCriticalLowCellVoltage)
{
    BmsReading reading = makeFourCellReading(12U, 2.7);
    ASSERT_EQ(bms_evaluate_reading(&reading), BMS_OK);
    EXPECT_EQ(reading.status, BMS_STATUS_CRITICAL);
}

TEST(BmsAnalysisTest, DetectsCriticalTemperature)
{
    BmsReading reading = makeFourCellReading(13U, 3.7, 5.0, 60.0);
    ASSERT_EQ(bms_evaluate_reading(&reading), BMS_OK);
    EXPECT_EQ(reading.status, BMS_STATUS_CRITICAL);
}

TEST(BmsAnalysisTest, DetectsCellImbalanceWarning)
{
    const double cells[4] = {3.70, 3.70, 3.70, 3.82};
    BmsReading reading = makeReading(14U, cells, 4U);
    ASSERT_EQ(bms_evaluate_reading(&reading), BMS_OK);
    EXPECT_NEAR(reading.cell_imbalance_v, 0.12, 1e-12);
    EXPECT_EQ(reading.status, BMS_STATUS_WARNING);
}

TEST(BmsAnalysisTest, DetectsCriticalOvercurrent)
{
    BmsReading reading = makeFourCellReading(15U, 3.7, -55.0);
    ASSERT_EQ(bms_evaluate_reading(&reading), BMS_OK);
    EXPECT_EQ(reading.status, BMS_STATUS_CRITICAL);
}

TEST(InputValidationTest, ParsesUnsignedInteger)
{
    unsigned int value = 0U;
    EXPECT_TRUE(input_parse_unsigned(" 42 ", &value));
    EXPECT_EQ(value, 42U);
}

TEST(InputValidationTest, RejectsNegativeUnsignedInteger)
{
    unsigned int value = 0U;
    EXPECT_FALSE(input_parse_unsigned("-3", &value));
}

TEST(InputValidationTest, RejectsTrailingCharactersInNumber)
{
    double value = 0.0;
    EXPECT_FALSE(input_parse_double("12.5volts", &value));
}

TEST(BmsRecordTest, AddsReadingAndRejectsDuplicateId)
{
    BmsReading records[BMS_MAX_READINGS]{};
    size_t count = 0U;
    BmsReading reading = makeFourCellReading(20U);
    EXPECT_EQ(bms_add_reading(records, &count, &reading), BMS_OK);
    EXPECT_EQ(count, 1U);
    EXPECT_EQ(bms_add_reading(records, &count, &reading), BMS_ERROR_DUPLICATE_ID);
}

TEST(BmsRecordTest, FindsReadingById)
{
    BmsReading records[BMS_MAX_READINGS]{};
    size_t count = 0U;
    size_t foundIndex = 99U;
    BmsReading first = makeFourCellReading(21U);
    BmsReading second = makeFourCellReading(22U);
    ASSERT_EQ(bms_add_reading(records, &count, &first), BMS_OK);
    ASSERT_EQ(bms_add_reading(records, &count, &second), BMS_OK);
    EXPECT_EQ(bms_find_reading(records, count, 22U, &foundIndex), BMS_OK);
    EXPECT_EQ(foundIndex, 1U);
}

TEST(StorageTest, SavesAndLoadsReadings)
{
    const std::string filename = "build/test_bms_readings.csv";
    BmsReading original[BMS_MAX_READINGS]{};
    BmsReading loaded[BMS_MAX_READINGS]{};
    size_t originalCount = 0U;
    size_t loadedCount = 0U;
    BmsReading reading = makeFourCellReading(30U, 3.7, 8.0, 29.0);
    ASSERT_EQ(bms_add_reading(original, &originalCount, &reading), BMS_OK);
    ASSERT_EQ(bms_save_to_file(filename.c_str(), original, originalCount), BMS_OK);
    ASSERT_EQ(bms_load_from_file(filename.c_str(), loaded, BMS_MAX_READINGS,&loadedCount), BMS_OK);
    EXPECT_EQ(loadedCount, 1U);
    EXPECT_EQ(loaded[0].id, 30U);
    EXPECT_NEAR(loaded[0].pack_voltage_v, 14.8, 1e-6);
    std::remove(filename.c_str());
}

TEST(ReportTest, CalculatesSummaryForMultipleStatuses)
{
    BmsReading records[BMS_MAX_READINGS]{};
    size_t count = 0U;
    BmsSummary summary{};
    BmsReading normal = makeFourCellReading(40U, 3.7, 5.0, 25.0);
    BmsReading warning = makeFourCellReading(41U, 3.7, 5.0, 46.0);
    BmsReading critical = makeFourCellReading(42U, 3.7, 5.0, 60.0);
    ASSERT_EQ(bms_add_reading(records, &count, &normal), BMS_OK);
    ASSERT_EQ(bms_add_reading(records, &count, &warning), BMS_OK);
    ASSERT_EQ(bms_add_reading(records, &count, &critical), BMS_OK);
    ASSERT_EQ(bms_calculate_summary(records, count, &summary), BMS_OK);
    EXPECT_EQ(summary.total_readings, 3U);
    EXPECT_EQ(summary.normal_count, 1U);
    EXPECT_EQ(summary.warning_count, 1U);
    EXPECT_EQ(summary.critical_count, 1U);
}
