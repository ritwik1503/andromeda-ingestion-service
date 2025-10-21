#include "models/market_data_event.hpp"

#include <stdexcept>
#include <sstream>

namespace andromeda::models {

namespace {

template <typename T>
T get_required(const nlohmann::json& json, const char* key) {
    if (!json.contains(key)) {
        std::ostringstream oss;
        oss << "Missing required field '" << key << "'";
        throw std::runtime_error(oss.str());
    }
    try {
        return json.at(key).get<T>();
    } catch (const nlohmann::json::exception& ex) {
        std::ostringstream oss;
        oss << "Invalid type for field '" << key << "': " << ex.what();
        throw std::runtime_error(oss.str());
    }
}

Bar parse_bar(const nlohmann::json& json_bar) {
    Bar bar;
    bar.asset_symbol = get_required<std::string>(json_bar, "asset_symbol");
    bar.asset_class = get_required<std::string>(json_bar, "asset_class");
    bar.bar_time = get_required<std::string>(json_bar, "bar_time");
    bar.interval = get_required<std::string>(json_bar, "interval");
    bar.open_price = get_required<double>(json_bar, "open_price");
    bar.high_price = get_required<double>(json_bar, "high_price");
    bar.low_price = get_required<double>(json_bar, "low_price");
    bar.close_price = get_required<double>(json_bar, "close_price");
    bar.volume = get_required<long long>(json_bar, "volume");
    bar.currency = get_required<std::string>(json_bar, "currency");
    bar.data_source = get_required<std::string>(json_bar, "data_source");
    bar.ingested_at = get_required<std::string>(json_bar, "ingested_at");
    return bar;
}

MarketDataMeta parse_meta(const nlohmann::json& json_meta) {
    MarketDataMeta meta;
    meta.utc = get_required<std::string>(json_meta, "utc");
    meta.interval = get_required<std::string>(json_meta, "interval");
    meta.bars_count = get_required<std::size_t>(json_meta, "bars_count");
    meta.bridge_version = get_required<std::string>(json_meta, "bridge_ver");

    if (json_meta.contains("symbols")) {
        meta.symbols = json_meta.at("symbols").get<std::vector<std::string>>();
    }

    return meta;
}

} // namespace

MarketDataEvent MarketDataEvent::from_json(const nlohmann::json& json_payload) {
    if (!json_payload.contains("meta") || !json_payload.contains("bars")) {
        throw std::runtime_error("Payload missing 'meta' or 'bars'");
    }

    MarketDataEvent event;
    event.meta = parse_meta(json_payload.at("meta"));

    const auto& bars_json = json_payload.at("bars");
    if (!bars_json.is_array()) {
        throw std::runtime_error("'bars' must be an array");
    }

    event.bars.reserve(bars_json.size());
    for (const auto& json_bar : bars_json) {
        event.bars.emplace_back(parse_bar(json_bar));
    }

    if (event.meta.bars_count != event.bars.size()) {
        std::ostringstream oss;
        oss << "bars_count " << event.meta.bars_count
            << " does not match bars array size " << event.bars.size();
        throw std::runtime_error(oss.str());
    }

    return event;
}

std::string build_partition_key(const Bar& bar) {
    return bar.asset_class + "#" + bar.asset_symbol;
}

std::string build_sort_key(const Bar& bar) {
    return bar.interval + "#" + bar.bar_time;
}

} // namespace andromeda::models
