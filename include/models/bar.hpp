/**
 * @file bar.hpp
 * Defines the data model for a single market data bar ingested from SQS.
 */
#pragma once

#include <optional>
#include <string>

namespace andromeda::models {

struct Bar {
    std::string asset_symbol;
    std::string asset_class;
    std::string bar_time;   // ISO8601 timestamp
    std::string interval;
    double open_price{};
    double high_price{};
    double low_price{};
    double close_price{};
    long long volume{};
    std::string currency;
    std::string data_source;
    std::string ingested_at; // ISO8601 timestamp
};

} // namespace andromeda::models
