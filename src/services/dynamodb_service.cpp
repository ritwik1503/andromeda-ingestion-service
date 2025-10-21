#include "services/dynamodb_service.hpp"

#include "models/market_data_event.hpp"

#include <aws/core/utils/StringUtils.h>
#include <aws/dynamodb/DynamoDBClient.h>
#include <aws/dynamodb/model/AttributeValue.h>
#include <aws/dynamodb/model/PutItemRequest.h>

#include <stdexcept>

namespace andromeda::services {
namespace {

Aws::DynamoDB::Model::AttributeValue to_string_attr(const std::string& value) {
    Aws::DynamoDB::Model::AttributeValue attr;
    attr.SetS(value);
    return attr;
}

Aws::DynamoDB::Model::AttributeValue to_number_attr(double value) {
    Aws::DynamoDB::Model::AttributeValue attr;
    attr.SetN(Aws::Utils::StringUtils::to_string(value));
    return attr;
}

Aws::DynamoDB::Model::AttributeValue to_integer_attr(long long value) {
    Aws::DynamoDB::Model::AttributeValue attr;
    attr.SetN(Aws::Utils::StringUtils::to_string(value));
    return attr;
}

} // namespace

DynamoDbService::DynamoDbService(std::shared_ptr<Aws::DynamoDB::DynamoDBClient> client,
                                 std::string table_name)
    : client_(std::move(client)), table_name_(std::move(table_name)) {
    if (!client_) {
        throw std::invalid_argument("DynamoDbService requires a non-null client");
    }
    if (table_name_.empty()) {
        throw std::invalid_argument("DynamoDbService requires a table name");
    }
}

void DynamoDbService::put_bar(const models::Bar& bar) const {
    Aws::DynamoDB::Model::PutItemRequest request;
    request.SetTableName(table_name_);

    request.AddItem("pk", to_string_attr(models::build_partition_key(bar)));
    request.AddItem("sk", to_string_attr(models::build_sort_key(bar)));

    request.AddItem("interval", to_string_attr(bar.interval));
    request.AddItem("open_price", to_number_attr(bar.open_price));
    request.AddItem("high_price", to_number_attr(bar.high_price));
    request.AddItem("low_price", to_number_attr(bar.low_price));
    request.AddItem("close_price", to_number_attr(bar.close_price));
    request.AddItem("volume", to_integer_attr(bar.volume));
    request.AddItem("currency", to_string_attr(bar.currency));
    request.AddItem("asset_class", to_string_attr(bar.asset_class));
    request.AddItem("asset_symbol", to_string_attr(bar.asset_symbol));
    request.AddItem("data_source", to_string_attr(bar.data_source));
    request.AddItem("ingested_at", to_string_attr(bar.ingested_at));

    const auto outcome = client_->PutItem(request);
    if (!outcome.IsSuccess()) {
        throw std::runtime_error(outcome.GetError().GetMessage());
    }
}

} // namespace andromeda::services
