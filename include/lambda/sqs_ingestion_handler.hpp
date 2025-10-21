/**
 * @file sqs_ingestion_handler.hpp
 * Lambda entry point logic for SQS-triggered market data ingestion.
 */
#pragma once

#include "services/dynamodb_service.hpp"

#include <aws/lambda-runtime/runtime.h>

#include <memory>

namespace andromeda::lambda {

class SqsIngestionHandler {
public:
    explicit SqsIngestionHandler(std::shared_ptr<services::DynamoDbService> storage_service);

    aws::lambda_runtime::invocation_response
    operator()(aws::lambda_runtime::invocation_request const& request) const;

private:
    std::shared_ptr<services::DynamoDbService> storage_service_;
};

} // namespace andromeda::lambda
