# andromeda-ingestion-service

Serverless ingestion Lambda for the Andromeda quant research system. The function is triggered by Amazon SQS, parses batched minute-bar messages, and persists each bar into DynamoDB.

## Architecture

- **Runtime**: AWS Lambda (C++20, `aws-lambda-cpp` runtime)
- **Trigger**: Amazon SQS events (batch delivery supported)
- **Storage**: DynamoDB table keyed by:
  - `pk = asset_class#asset_symbol` (e.g. `US_EQUITY#AAPL`)
  - `sk = interval#bar_time` (e.g. `1m#2025-10-19T12:30:00Z`)
- **Dependencies**:
  - [AWS SDK for C++](https://github.com/aws/aws-sdk-cpp) (`dynamodb`, `core`)
  - [aws-lambda-cpp runtime](https://github.com/awslabs/aws-lambda-cpp)
  - [nlohmann/json](https://github.com/nlohmann/json)
  - [Catch2](https://github.com/catchorg/Catch2) for unit tests

## Build

```bash
cmake -S . -B build
cmake --build build
```

The `sqs_ingestion_lambda` target produces the Lambda bootstrap binary. Package it with the runtime support libraries as required by your deployment tooling.

## Configuration

Set the following environment variable for the Lambda:

- `ANDROMEDA_DDB_TABLE`: DynamoDB table name used for persistence.

`AWS_REGION` is read automatically from the execution environment and can be overridden if needed.

## Local Testing

```bash
cmake -S . -B build -DANDROMEDA_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

## Sample Payload

```json
{
  "meta": {
    "utc": "2025-10-19T12:35:00Z",
    "interval": "1m",
    "bars_count": 2,
    "symbols": ["AAPL", "BTCUSDT"],
    "bridge_ver": "1.0.0"
  },
  "bars": [
    {
      "asset_symbol": "AAPL",
      "bar_time": "2025-10-19T12:30:00Z",
      "interval": "1m",
      "open_price": 324.15,
      "high_price": 325.00,
      "low_price": 323.10,
      "close_price": 324.85,
      "volume": 893241,
      "currency": "USD",
      "asset_class": "US_EQUITY",
      "data_source": "finnhub",
      "ingested_at": "2025-10-19T12:30:02Z"
    }
  ]
}
```
