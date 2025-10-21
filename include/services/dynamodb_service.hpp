/**
 * @file dynamodb_service.hpp
 * Simple DynamoDB persistence layer for market data bars.
 */
#pragma once

#include "models/bar.hpp"

#include <memory>
#include <string>

namespace Aws {
namespace DynamoDB {
class DynamoDBClient;
} // namespace DynamoDB
} // namespace Aws

namespace andromeda::services {

class DynamoDbService {
public:
    explicit DynamoDbService(std::shared_ptr<Aws::DynamoDB::DynamoDBClient> client,
                             std::string table_name);

    void put_bar(const models::Bar& bar) const;

private:
    std::shared_ptr<Aws::DynamoDB::DynamoDBClient> client_;
    std::string table_name_;
};

} // namespace andromeda::services
