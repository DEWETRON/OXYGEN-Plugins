#include "mini_test.h"

#include "../iec104_logic.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <deque>
#include <vector>

namespace
{
    using namespace std::chrono;

    system_clock::time_point localTime(
        int year,
        int month,
        int day,
        int hour,
        int minute,
        int second,
        int millisecond)
    {
        std::tm value{};
        value.tm_year = year - 1900;
        value.tm_mon = month - 1;
        value.tm_mday = day;
        value.tm_hour = hour;
        value.tm_min = minute;
        value.tm_sec = second;
        value.tm_isdst = -1;

        return system_clock::from_time_t(std::mktime(&value)) + milliseconds(millisecond);
    }
}

TEST_CASE(type36_asdu_encodes_header_and_event)
{
    const auto event_time = localTime(2024, 2, 29, 12, 34, 56, 789);
    const std::vector<iec104_logic::Type36Event> events = {
        { 0x123456, 1.5f, 0x80, event_time }
    };

    const auto asdu = iec104_logic::buildType36Asdu(events, 3, 0x1234);

    std::uint8_t encoded_time[7]{};
    iec104_logic::encodeCp56Time2a(encoded_time, event_time);
    const std::vector<std::uint8_t> expected_prefix = {
        36, 1, 3, 0, 0x34, 0x12,
        0x56, 0x34, 0x12,
        0x00, 0x00, 0xC0, 0x3F,
        0x80
    };

    CHECK_EQUAL(asdu.size(), expected_prefix.size() + 7);
    CHECK(std::equal(expected_prefix.begin(), expected_prefix.end(), asdu.begin()));
    CHECK(std::equal(encoded_time, encoded_time + 7, asdu.begin() + static_cast<std::ptrdiff_t>(expected_prefix.size())));
}

// IEC104-1
TEST_CASE(type36_asdu_obeys_apdu_payload_limit)
{
    std::vector<iec104_logic::Type36Event> events(iec104_logic::MAX_TYPE36_EVENTS_PER_ASDU);
    const auto max_asdu = iec104_logic::buildType36Asdu(events, 3, 1);
    CHECK_EQUAL(max_asdu.size(), static_cast<std::size_t>(246));

    events.push_back({});
    CHECK(iec104_logic::buildType36Asdu(events, 3, 1).empty());
    CHECK(iec104_logic::buildType36Asdu({}, 3, 1).empty());
}

// IEC104-1
TEST_CASE(type36_chunks_split_oversized_configured_batches_in_order)
{
    std::vector<iec104_logic::Type36Event> events(20);
    for (std::size_t i = 0; i < events.size(); ++i)
    {
        events[i].ioa = static_cast<std::uint32_t>(1000 + i);
    }

    const auto asdus = iec104_logic::buildType36AsduChunks(events, 20, 3, 1);
    CHECK_EQUAL(asdus.size(), static_cast<std::size_t>(2));
    CHECK_EQUAL(asdus[0][1], static_cast<std::uint8_t>(16));
    CHECK_EQUAL(asdus[1][1], static_cast<std::uint8_t>(4));
    CHECK(asdus[0].size() + 4 <= 253);
    CHECK(asdus[1].size() + 4 <= 253);

    std::size_t expected_ioa = 1000;
    for (const auto& asdu : asdus)
    {
        const std::size_t count = asdu[1] & 0x7F;
        for (std::size_t i = 0; i < count; ++i)
        {
            const std::size_t offset = 6 + i * 15;
            const std::uint32_t ioa =
                static_cast<std::uint32_t>(asdu[offset]) |
                (static_cast<std::uint32_t>(asdu[offset + 1]) << 8) |
                (static_cast<std::uint32_t>(asdu[offset + 2]) << 16);
            CHECK_EQUAL(ioa, static_cast<std::uint32_t>(expected_ioa++));
        }
    }
}

// IEC104-1
TEST_CASE(type36_chunks_respect_smaller_configured_limit)
{
    std::vector<iec104_logic::Type36Event> events(5);
    const auto asdus = iec104_logic::buildType36AsduChunks(events, 3, 3, 1);

    CHECK_EQUAL(asdus.size(), static_cast<std::size_t>(2));
    CHECK_EQUAL(asdus[0][1], static_cast<std::uint8_t>(3));
    CHECK_EQUAL(asdus[1][1], static_cast<std::uint8_t>(2));
    CHECK_EQUAL(iec104_logic::type36BatchSize(20), iec104_logic::MAX_TYPE36_EVENTS_PER_ASDU);
    CHECK_EQUAL(iec104_logic::type36BatchSize(7), static_cast<std::size_t>(7));
}

// IEC104-1
TEST_CASE(live_batches_keep_remaining_events_in_fifo_order)
{
    std::deque<int> events;
    for (int i = 0; i < 20; ++i)
    {
        events.push_back(i);
    }

    const auto batch_limit = iec104_logic::type36BatchSize(20);
    const auto first = iec104_logic::takeFrontBatch(events, batch_limit);
    const auto second = iec104_logic::takeFrontBatch(events, batch_limit);

    CHECK_EQUAL(first.size(), static_cast<std::size_t>(16));
    CHECK_EQUAL(second.size(), static_cast<std::size_t>(4));
    CHECK(events.empty());
    for (std::size_t i = 0; i < first.size(); ++i)
    {
        CHECK_EQUAL(first[i], static_cast<int>(i));
    }
    for (std::size_t i = 0; i < second.size(); ++i)
    {
        CHECK_EQUAL(second[i], static_cast<int>(i + 16));
    }
}

TEST_CASE(cp56_time_round_trips_local_timestamp)
{
    const auto expected = localTime(2024, 2, 29, 12, 34, 56, 789);
    std::uint8_t encoded[7]{};
    iec104_logic::encodeCp56Time2a(encoded, expected);

    system_clock::time_point actual;
    CHECK(iec104_logic::decodeCp56Time2a(encoded, actual));
    CHECK(actual == expected);
}

TEST_CASE(cp56_time_rejects_invalid_fields_and_calendar_dates)
{
    const std::array<std::uint8_t, 7> invalid_milliseconds = { 0x60, 0xEA, 0, 0, 1, 1, 24 };
    const std::array<std::uint8_t, 7> invalid_month = { 0, 0, 0, 0, 1, 13, 24 };
    const std::array<std::uint8_t, 7> impossible_date = { 0, 0, 0, 0, 30, 2, 24 };
    system_clock::time_point decoded;

    CHECK(!iec104_logic::decodeCp56Time2a(nullptr, decoded));
    CHECK(!iec104_logic::decodeCp56Time2a(invalid_milliseconds.data(), decoded));
    CHECK(!iec104_logic::decodeCp56Time2a(invalid_month.data(), decoded));
    CHECK(!iec104_logic::decodeCp56Time2a(impossible_date.data(), decoded));
}

TEST_CASE(csv_escaping_quotes_delimiters_and_line_breaks)
{
    CHECK_EQUAL(iec104_logic::escapeCsv("Channel"), "Channel");
    CHECK_EQUAL(iec104_logic::escapeCsv("A; \"B\"\r\n"), "\"A; \"\"B\"\"\r\n\"");
}
