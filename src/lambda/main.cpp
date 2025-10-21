#include "lambda/sqs_ingestion_handler.hpp"

#include "services/dynamodb_service.hpp"

#include <aws/core/Aws.h>
#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/utils/logging/LogMacros.h>
#include <aws/dynamodb/DynamoDBClient.h>
#include <aws/lambda-runtime/runtime.h>

#include <cstdlib>
#include <memory>
#include <string>

namespace {
constexpr char kLoggerTag[] = "AndromedaIngestionMain";

std::string get_env(const char* key) {
    const char* value = std::getenv(key);
    return value ? std::string(value) : std::string{};
}

} // namespace

int main() {
    Aws::SDKOptions options;
    Aws::InitAPI(options);
    int exit_code = 0;

    try {
        const auto table_name = get_env("ANDROMEDA_DDB_TABLE");
        if (table_name.empty()) {
            AWS_LOGSTREAM_FATAL(kLoggerTag,
                                "Environment variable ANDROMEDA_DDB_TABLE is required but not set");
            Aws::ShutdownAPI(options);
            return 1;
        }

        Aws::Client::ClientConfiguration client_config;
        const auto region = get_env("AWS_REGION");
        if (!region.empty()) {
            client_config.region = region;
        }

        auto dynamo_client = std::make_shared<Aws::DynamoDB::DynamoDBClient>(client_config);
        auto storage_service =
            std::make_shared<andromeda::services::DynamoDbService>(std::move(dynamo_client), table_name);
        const andromeda::lambda::SqsIngestionHandler handler(std::move(storage_service));

        const auto handler_callable =
            [handler](aws::lambda_runtime::invocation_request const& request) { return handler(request); };

        aws::lambda_runtime::run_handler(handler_callable);

    } catch (const std::exception& ex) {
        AWS_LOGSTREAM_FATAL(kLoggerTag, "Unhandled exception during initialization: " << ex.what());
        exit_code = 1;
    }

    Aws::ShutdownAPI(options);
    return exit_code;
}
