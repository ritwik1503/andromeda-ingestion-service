/**
 * @file market_data_event.hpp
 * Utilities for parsing market data SQS payloads.
 */
#pragma once

#include "models/bar.hpp"

#include <nlohmann/json.hpp>

#include <optional>
#include <string>
#include <vector>

namespace andromeda::models {

struct MarketDataMeta {
    std::string utc;
    std::string interval;
    std::size_t bars_count{};
    std::vector<std::string> symbols;
    std::string bridge_version;
};

struct MarketDataEvent {
    MarketDataMeta meta;
    std::vector<Bar> bars;

    static MarketDataEvent from_json(const nlohmann::json& json_payload);
};

std::string build_partition_key(const Bar& bar);
std::string build_sort_key(const Bar& bar);

} // namespace andromeda::models
