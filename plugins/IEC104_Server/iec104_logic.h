#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <deque>
#include <string>
#include <utility>
#include <vector>

namespace iec104_logic
{
    inline constexpr std::size_t MAX_TYPE36_EVENTS_PER_ASDU = (253 - 4 - 6) / 15;

    struct Type36Event
    {
        std::uint32_t ioa = 0;
        float value = 0.0f;
        std::uint8_t qds = 0;
        std::chrono::system_clock::time_point time;
    };

    inline std::size_t type36BatchSize(std::size_t configured_limit)
    {
        return std::min(configured_limit, MAX_TYPE36_EVENTS_PER_ASDU);
    }

    template <typename T>
    inline std::vector<T> takeFrontBatch(std::deque<T>& events, std::size_t max_count)
    {
        std::vector<T> batch;
        const std::size_t count = std::min(events.size(), max_count);
        batch.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            batch.push_back(std::move(events.front()));
            events.pop_front();
        }
        return batch;
    }

    inline std::string escapeCsv(const std::string& value)
    {
        if (value.find_first_of("\";\r\n") == std::string::npos)
        {
            return value;
        }

        std::string escaped;
        escaped.reserve(value.size() + 2);
        escaped.push_back('"');

        for (const char c : value)
        {
            if (c == '"')
            {
                escaped.push_back('"');
            }
            escaped.push_back(c);
        }

        escaped.push_back('"');
        return escaped;
    }

    inline void encodeCp56Time2a(std::uint8_t out[7], const std::chrono::system_clock::time_point& tp)
    {
        if (!out)
        {
            return;
        }

        const auto whole_seconds = std::chrono::duration_cast<std::chrono::seconds>(tp.time_since_epoch());
        const auto whole_second_time = std::chrono::system_clock::time_point{ whole_seconds };
        const int millisecond = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(tp - whole_second_time).count());
        const std::time_t t = std::chrono::system_clock::to_time_t(whole_second_time);

        std::tm tm_val{};
#if defined(_WIN32)
        localtime_s(&tm_val, &t);
#else
        localtime_r(&t, &tm_val);
#endif

        const int ms_of_minute = tm_val.tm_sec * 1000 + millisecond;
        out[0] = static_cast<std::uint8_t>(ms_of_minute & 0xFF);
        out[1] = static_cast<std::uint8_t>((ms_of_minute >> 8) & 0xFF);
        out[2] = static_cast<std::uint8_t>(tm_val.tm_min & 0x3F);
        out[3] = static_cast<std::uint8_t>(tm_val.tm_hour & 0x1F);

        const int weekday = (tm_val.tm_wday == 0) ? 7 : tm_val.tm_wday;
        out[4] = static_cast<std::uint8_t>((tm_val.tm_mday & 0x1F) | ((weekday & 0x07) << 5));
        out[5] = static_cast<std::uint8_t>((tm_val.tm_mon + 1) & 0x0F);
        out[6] = static_cast<std::uint8_t>((tm_val.tm_year % 100) & 0x7F);
    }

    inline bool decodeCp56Time2a(const std::uint8_t in[7], std::chrono::system_clock::time_point& tp)
    {
        if (!in)
        {
            return false;
        }

        const int ms = static_cast<int>(in[0]) | (static_cast<int>(in[1]) << 8);
        const int minute = in[2] & 0x3F;
        const int hour = in[3] & 0x1F;
        const int day = in[4] & 0x1F;
        const int month = in[5] & 0x0F;
        const int year = in[6] & 0x7F;

        if (ms > 59999 || minute > 59 || hour > 23 || day < 1 || day > 31 || month < 1 || month > 12)
        {
            return false;
        }

        std::tm tm_val{};
        tm_val.tm_year = year + 100;
        tm_val.tm_mon = month - 1;
        tm_val.tm_mday = day;
        tm_val.tm_hour = hour;
        tm_val.tm_min = minute;
        tm_val.tm_sec = ms / 1000;
        tm_val.tm_isdst = -1;

        const std::time_t tt = std::mktime(&tm_val);
        if (tt < 0 ||
            tm_val.tm_year != year + 100 ||
            tm_val.tm_mon != month - 1 ||
            tm_val.tm_mday != day ||
            tm_val.tm_hour != hour ||
            tm_val.tm_min != minute ||
            tm_val.tm_sec != ms / 1000)
        {
            return false;
        }

        tp = std::chrono::system_clock::from_time_t(tt) + std::chrono::milliseconds(ms % 1000);
        return true;
    }

    inline std::vector<std::uint8_t> buildType36Asdu(
        const std::vector<Type36Event>& events,
        std::uint8_t cot,
        std::uint16_t common_address)
    {
        if (events.empty() || events.size() > MAX_TYPE36_EVENTS_PER_ASDU)
        {
            return {};
        }

        std::vector<std::uint8_t> asdu;
        asdu.reserve(6 + events.size() * 15);
        asdu.push_back(36);
        asdu.push_back(static_cast<std::uint8_t>(events.size() & 0x7F));
        asdu.push_back(cot);
        asdu.push_back(0x00);
        asdu.push_back(static_cast<std::uint8_t>(common_address & 0xFF));
        asdu.push_back(static_cast<std::uint8_t>((common_address >> 8) & 0xFF));

        for (const auto& event : events)
        {
            asdu.push_back(static_cast<std::uint8_t>(event.ioa & 0xFF));
            asdu.push_back(static_cast<std::uint8_t>((event.ioa >> 8) & 0xFF));
            asdu.push_back(static_cast<std::uint8_t>((event.ioa >> 16) & 0xFF));

            std::uint32_t value_bits = 0;
            static_assert(sizeof(value_bits) == sizeof(event.value), "IEC104 values must be 32-bit floats");
            std::memcpy(&value_bits, &event.value, sizeof(value_bits));
            for (unsigned int byte = 0; byte < 4; ++byte)
            {
                asdu.push_back(static_cast<std::uint8_t>((value_bits >> (byte * 8)) & 0xFF));
            }

            asdu.push_back(event.qds);

            std::uint8_t cp56[7]{};
            encodeCp56Time2a(cp56, event.time);
            asdu.insert(asdu.end(), cp56, cp56 + 7);
        }

        if ((4 + asdu.size()) > 253)
        {
            return {};
        }

        return asdu;
    }

    inline std::vector<std::vector<std::uint8_t>> buildType36AsduChunks(
        const std::vector<Type36Event>& events,
        std::size_t configured_limit,
        std::uint8_t cot,
        std::uint16_t common_address)
    {
        const std::size_t batch_size = type36BatchSize(configured_limit);
        if (events.empty() || batch_size == 0)
        {
            return {};
        }

        std::vector<std::vector<std::uint8_t>> asdus;
        for (std::size_t offset = 0; offset < events.size(); offset += batch_size)
        {
            const std::size_t count = std::min(batch_size, events.size() - offset);
            const std::vector<Type36Event> batch(
                events.begin() + static_cast<std::ptrdiff_t>(offset),
                events.begin() + static_cast<std::ptrdiff_t>(offset + count));
            asdus.push_back(buildType36Asdu(batch, cot, common_address));
        }

        return asdus;
    }
}
