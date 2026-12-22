
#include <drogon/drogon.h>

#include <cstdlib>
#include <functional>
#include <memory>
#include <string>

std::string getEnv(const char *name, const char *fallback)
{
    const char *value = std::getenv(name);
    return value ? value : fallback;
}

int main()
{
    // Database configuration from environment variables
    const std::string dbHost = getEnv("DB_HOST", "db");
    const std::string dbName = getEnv("POSTGRES_DB", "cloudshop");
    const std::string dbUser = getEnv("POSTGRES_USER", "cloudshop_user");
    const std::string dbPassword = getEnv("POSTGRES_PASSWORD", "");

    // Create PostgreSQL connection pool
    drogon::app().createDbClient(
        "postgresql",
        dbHost,
        5432,
        dbName,
        dbUser,
        dbPassword,
        1,
        "",
        "default",
        false,
        "",
        -1.0,
        false
    );

    // Health check endpoint
    drogon::app().registerHandler(
        "/health",
        [](const drogon::HttpRequestPtr &,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback)
        {
            Json::Value response;
            response["status"] = "healthy";
            response["application"] = "CloudShop";

            callback(
                drogon::HttpResponse::newHttpJsonResponse(response)
            );
        },
        {drogon::Get}
    );

    // Fetch products from PostgreSQL
    drogon::app().registerHandler(
        "/api/products",
        [](const drogon::HttpRequestPtr &,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback)
        {
            auto dbClient = drogon::app().getDbClient();

            auto responseCallback =
                std::make_shared<
                    std::function<void(const drogon::HttpResponsePtr &)>
                >(std::move(callback));

            dbClient->execSqlAsync(
                "SELECT id, name, description, price, stock "
                "FROM products ORDER BY id",

                // Successful database query
                [responseCallback](const drogon::orm::Result &result)
                {
                    Json::Value products(Json::arrayValue);

                    for (const auto &row : result)
                    {
                        Json::Value product;

                        product["id"] = row["id"].as<int>();
                        product["name"] = row["name"].as<std::string>();
                        product["description"] =
                            row["description"].as<std::string>();
                        product["price"] = row["price"].as<double>();
                        product["stock"] = row["stock"].as<int>();

                        products.append(product);
                    }

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(products);

                    (*responseCallback)(response);
                },

                // Database query error
                [responseCallback](const drogon::orm::DrogonDbException &e)
                {
                    Json::Value error;
                    error["error"] = "Database query failed";

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(error);

                    response->setStatusCode(
                        drogon::k500InternalServerError
                    );

                    (*responseCallback)(response);
                }
            );
        },
        {drogon::Get}
    );

    // Start HTTP server
    drogon::app().addListener("0.0.0.0", 8080);
    drogon::app().run();

    return 0;
}
