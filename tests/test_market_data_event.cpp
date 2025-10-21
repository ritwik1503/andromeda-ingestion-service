#include "models/market_data_event.hpp"

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

using andromeda::models::Bar;
using andromeda::models::MarketDataEvent;

namespace {

nlohmann::json sample_payload() {
    return nlohmann::json{
        {"meta",
         {{"utc", "2025-10-19T12:35:00Z"},
          {"interval", "1m"},
          {"bars_count", 1},
          {"symbols", {"AAPL"}},
          {"bridge_ver", "1.0.0"}}},
        {"bars",
         {{{"asset_symbol", "AAPL"},
           {"asset_class", "US_EQUITY"},
           {"bar_time", "2025-10-19T12:30:00Z"},
           {"interval", "1m"},
           {"open_price", 324.15},
           {"high_price", 325.00},
           {"low_price", 323.10},
           {"close_price", 324.85},
           {"volume", 893241},
           {"currency", "USD"},
           {"data_source", "finnhub"},
           {"ingested_at", "2025-10-19T12:30:02Z"}}}}};
}

} // namespace

TEST_CASE("MarketDataEvent parses payload") {
    const auto payload = sample_payload();
    const auto event = MarketDataEvent::from_json(payload);

    REQUIRE(event.meta.interval == "1m");
    REQUIRE(event.meta.bars_count == 1);
    REQUIRE(event.bars.size() == 1);

    const auto& bar = event.bars.front();
    REQUIRE(bar.asset_symbol == "AAPL");
    REQUIRE(bar.asset_class == "US_EQUITY");
    REQUIRE(bar.bar_time == "2025-10-19T12:30:00Z");
    REQUIRE(bar.volume == 893241);
}

TEST_CASE("Partition and sort keys are composed correctly") {
    const auto payload = sample_payload();
    const auto event = MarketDataEvent::from_json(payload);
    const auto& bar = event.bars.front();

    REQUIRE(andromeda::models::build_partition_key(bar) == "US_EQUITY#AAPL");
    REQUIRE(andromeda::models::build_sort_key(bar) == "1m#2025-10-19T12:30:00Z");
}
