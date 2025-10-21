cmake_minimum_required(VERSION 3.20)

project(andromeda-ingestion-service VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(ANDROMEDA_WARNING_FLAGS -Wall -Wextra -Werror)

include(FetchContent)

FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.tar.xz
    URL_HASH SHA256=8c4b26bf4b422252e13f332bc5e388ec0ab5c3443d24399acb675e68278d341f
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_GetProperties(json)
if(NOT json_POPULATED)
    FetchContent_Populate(json)
    add_library(nlohmann_json INTERFACE)
    target_include_directories(nlohmann_json INTERFACE ${json_SOURCE_DIR}/include)
endif()

FetchContent_Declare(aws-lambda-runtime
    GIT_REPOSITORY https://github.com/awslabs/aws-lambda-cpp.git
    GIT_TAG v0.2.8
)
FetchContent_MakeAvailable(aws-lambda-runtime)
if (TARGET aws-lambda-runtime)
    target_compile_options(aws-lambda-runtime PRIVATE -Wno-error=deprecated-declarations)
endif()

find_package(AWSSDK REQUIRED COMPONENTS dynamodb core)

add_library(andromeda_models
    src/models/market_data_event.cpp
)
target_include_directories(andromeda_models PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_compile_options(andromeda_models PRIVATE ${ANDROMEDA_WARNING_FLAGS})
target_link_libraries(andromeda_models PUBLIC nlohmann_json)

add_library(andromeda_services
    src/services/dynamodb_service.cpp
)
target_include_directories(andromeda_services PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_compile_options(andromeda_services PRIVATE ${ANDROMEDA_WARNING_FLAGS})
target_link_libraries(andromeda_services
    PUBLIC
    andromeda_models
    ${AWSSDK_LINK_LIBRARIES}
)

add_library(andromeda_lambda
    src/lambda/sqs_ingestion_handler.cpp
)
target_include_directories(andromeda_lambda PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_compile_options(andromeda_lambda PRIVATE ${ANDROMEDA_WARNING_FLAGS})
target_link_libraries(andromeda_lambda
    PUBLIC
    andromeda_services
    aws-lambda-runtime
)

add_executable(sqs_ingestion_lambda
    src/lambda/main.cpp
)
target_link_libraries(sqs_ingestion_lambda
    PRIVATE
    andromeda_lambda
)
target_compile_options(sqs_ingestion_lambda PRIVATE ${ANDROMEDA_WARNING_FLAGS})

include(CTest)
option(ANDROMEDA_BUILD_TESTS "Build unit tests" ON)

if (ANDROMEDA_BUILD_TESTS AND BUILD_TESTING)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.4.0
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(market_data_event_tests
        tests/test_market_data_event.cpp
    )
    target_link_libraries(market_data_event_tests
        PRIVATE
        andromeda_models
        Catch2::Catch2WithMain
    )
    target_compile_options(market_data_event_tests PRIVATE ${ANDROMEDA_WARNING_FLAGS})

    add_test(NAME market_data_event_tests COMMAND market_data_event_tests)
endif()
