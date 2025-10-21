#include "lambda/sqs_ingestion_handler.hpp"

#include "models/market_data_event.hpp"

#include <aws/core/utils/logging/LogMacros.h>

#include <nlohmann/json.hpp>

#include <sstream>
#include <utility>
#include <stdexcept>

using aws::lambda_runtime::invocation_request;
using aws::lambda_runtime::invocation_response;

namespace andromeda::lambda {

namespace {
constexpr char kLoggerTag[] = "SqsIngestionHandler";

invocation_response failure_response(const std::string& message, const std::string& type) {
    AWS_LOGSTREAM_ERROR(kLoggerTag, "Failure: " << message);
    return invocation_response::failure(message, type);
}

} // namespace

SqsIngestionHandler::SqsIngestionHandler(std::shared_ptr<services::DynamoDbService> storage_service)
    : storage_service_(std::move(storage_service)) {}

invocation_response SqsIngestionHandler::operator()(invocation_request const& request) const {
    if (!storage_service_) {
        return failure_response("Storage service not configured", "ConfigurationError");
    }

    try {
        const auto event_json = nlohmann::json::parse(request.payload);

        if (!event_json.contains("Records") || !event_json.at("Records").is_array()) {
            return failure_response("SQS event missing Records array", "InvalidPayload");
        }

        const auto& records = event_json.at("Records");
        std::size_t processed_bars = 0;
        std::ostringstream error_stream;

        for (const auto& record : records) {
            try {
                const auto& body_json = record.at("body");
                if (!body_json.is_string()) {
                    throw std::runtime_error("Record body must be a string");
                }

                const auto payload_json = nlohmann::json::parse(body_json.get<std::string>());
                const auto market_data_event = models::MarketDataEvent::from_json(payload_json);

                for (const auto& bar : market_data_event.bars) {
                    storage_service_->put_bar(bar);
                    ++processed_bars;
                }

                AWS_LOGSTREAM_INFO(kLoggerTag,
                                   "Processed record with " << market_data_event.bars.size() << " bars");

            } catch (const std::exception& ex) {
                if (error_stream.tellp() > 0) {
                    error_stream << " | ";
                }
                error_stream << "Record failed: " << ex.what();
            }
        }

        if (error_stream.tellp() > 0) {
            return failure_response(error_stream.str(), "PartialFailure");
        }

        std::ostringstream success_payload;
        success_payload << "{\"processed_bars\":" << processed_bars << "}";
        AWS_LOGSTREAM_INFO(kLoggerTag, "Successfully processed " << processed_bars << " bars");

        return invocation_response::success(success_payload.str(), "application/json");

    } catch (const std::exception& ex) {
        return failure_response(ex.what(), "UnhandledException");
    }
}

} // namespace andromeda::lambda
