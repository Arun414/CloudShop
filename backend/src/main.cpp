
#include <drogon/drogon.h>
#include <json/json.h>

#include <cstdlib>
#include <memory>
#include <string>

std::string getEnv(const char *name)
{
    const char *value = std::getenv(name);

    if (value == nullptr)
    {
        return "";
    }

    return std::string(value);
}

int main()
{
    // ==========================================
    // 1. PostgreSQL Database Configuration
    // ==========================================

    std::string dbHost = getEnv("DB_HOST");
    std::string dbName = getEnv("POSTGRES_DB");
    std::string dbUser = getEnv("POSTGRES_USER");
    std::string dbPassword = getEnv("POSTGRES_PASSWORD");

    if (dbHost.empty() || dbName.empty() ||
        dbUser.empty() || dbPassword.empty())
    {
        LOG_FATAL << "Database environment variables are missing";
        return 1;
    }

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

    // ==========================================
    // 2. Health Check Endpoint
    // ==========================================

    drogon::app().registerHandler(
        "/health",
        [](const drogon::HttpRequestPtr &,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback)
        {
            Json::Value responseJson;
            responseJson["application"] = "CloudShop";
            responseJson["status"] = "healthy";

            auto response =
                drogon::HttpResponse::newHttpJsonResponse(responseJson);

            callback(response);
        },
        {drogon::Get}
    );

    // ==========================================
    // 3. GET All Products
    // ==========================================

    drogon::app().registerHandler(
        "/api/products",
        [](const drogon::HttpRequestPtr &,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback)
        {
            auto dbClient = drogon::app().getDbClient();

            auto responseCallback =
                std::make_shared<
                    std::function<void(const drogon::HttpResponsePtr &)>>
                    (std::move(callback));

            dbClient->execSqlAsync(
                "SELECT id, name, description, price, stock "
                "FROM products ORDER BY id",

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

                [responseCallback](
                    const drogon::orm::DrogonDbException &error)
                {
                    LOG_ERROR << "GET products database error: "
                              << error.base().what();

                    Json::Value errorJson;
                    errorJson["error"] = "Unable to fetch products";

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(errorJson);

                    response->setStatusCode(
                        drogon::k500InternalServerError);

                    (*responseCallback)(response);
                }
            );
        },
        {drogon::Get}
    );

    // ==========================================
    // 4. POST Create New Product
    // ==========================================

    drogon::app().registerHandler(
        "/api/products",
        [](const drogon::HttpRequestPtr &req,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback)
        {
            auto json = req->getJsonObject();

            // Validate JSON structure and data types
            if (!json ||
                !json->isMember("name") ||
                !json->isMember("description") ||
                !json->isMember("price") ||
                !json->isMember("stock") ||
                !(*json)["name"].isString() ||
                !(*json)["description"].isString() ||
                !(*json)["price"].isNumeric() ||
                !(*json)["stock"].isInt())
            {
                Json::Value errorJson;
                errorJson["error"] = "Invalid product data";

                auto response =
                    drogon::HttpResponse::newHttpJsonResponse(errorJson);

                response->setStatusCode(drogon::k400BadRequest);

                callback(response);
                return;
            }

            std::string name = (*json)["name"].asString();
            std::string description =
                (*json)["description"].asString();

            double price = (*json)["price"].asDouble();
            int stock = (*json)["stock"].asInt();

            // Validate product values
            if (name.empty() || price < 0 || stock < 0)
            {
                Json::Value errorJson;
                errorJson["error"] = "Invalid product values";

                auto response =
                    drogon::HttpResponse::newHttpJsonResponse(errorJson);

                response->setStatusCode(drogon::k400BadRequest);

                callback(response);
                return;
            }

            auto dbClient = drogon::app().getDbClient();

            auto responseCallback =
                std::make_shared<
                    std::function<void(const drogon::HttpResponsePtr &)>>
                    (std::move(callback));

            // Insert product into PostgreSQL
            dbClient->execSqlAsync(
                "INSERT INTO products (name, description, price, stock) "
                "VALUES ($1, $2, $3, $4) RETURNING id",

                [responseCallback](const drogon::orm::Result &result)
                {
                    Json::Value responseJson;

                    responseJson["message"] = "Product created";
                    responseJson["id"] = result[0]["id"].as<int>();

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(responseJson);

                    response->setStatusCode(drogon::k201Created);

                    (*responseCallback)(response);
                },

                [responseCallback](
                    const drogon::orm::DrogonDbException &error)
                {
                    LOG_ERROR << "POST products database error: "
                              << error.base().what();

                    Json::Value errorJson;
                    errorJson["error"] = "Unable to create product";

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(errorJson);

                    response->setStatusCode(
                        drogon::k500InternalServerError);

                    (*responseCallback)(response);
                },

                name,
                description,
                price,
                stock
            );
        },
        {drogon::Post}
    );


// ==========================================
// 5. PUT Update Existing Product
// ==========================================

drogon::app().registerHandler(
    "/api/products/{1}",
    [](const drogon::HttpRequestPtr &req,
       std::function<void(const drogon::HttpResponsePtr &)> &&callback,
       int productId)
    {
        auto json = req->getJsonObject();

        if (!json ||
            !json->isMember("name") ||
            !json->isMember("description") ||
            !json->isMember("price") ||
            !json->isMember("stock") ||
            !(*json)["name"].isString() ||
            !(*json)["description"].isString() ||
            !(*json)["price"].isNumeric() ||
            !(*json)["stock"].isInt())
        {
            Json::Value error;
            error["error"] = "Invalid product data";

            auto response =
                drogon::HttpResponse::newHttpJsonResponse(error);

            response->setStatusCode(drogon::k400BadRequest);
            callback(response);
            return;
        }

        std::string name = (*json)["name"].asString();
        std::string description =
            (*json)["description"].asString();

        double price = (*json)["price"].asDouble();
        int stock = (*json)["stock"].asInt();

        if (productId <= 0 || name.empty() || price < 0 || stock < 0)
        {
            Json::Value error;
            error["error"] = "Invalid product values";

            auto response =
                drogon::HttpResponse::newHttpJsonResponse(error);

            response->setStatusCode(drogon::k400BadRequest);
            callback(response);
            return;
        }

        auto dbClient = drogon::app().getDbClient();

        auto responseCallback =
            std::make_shared<
                std::function<void(const drogon::HttpResponsePtr &)>>
                (std::move(callback));

        dbClient->execSqlAsync(
            "UPDATE products "
            "SET name = $1, description = $2, price = $3, stock = $4 "
            "WHERE id = $5 RETURNING id",

            [responseCallback](const drogon::orm::Result &result)
            {
                Json::Value responseJson;

                if (result.empty())
                {
                    responseJson["error"] = "Product not found";

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(responseJson);

                    response->setStatusCode(drogon::k404NotFound);
                    (*responseCallback)(response);
                    return;
                }

                responseJson["message"] = "Product updated";
                responseJson["id"] = result[0]["id"].as<int>();

                auto response =
                    drogon::HttpResponse::newHttpJsonResponse(responseJson);

                (*responseCallback)(response);
            },

            [responseCallback](const drogon::orm::DrogonDbException &error)
            {
                LOG_ERROR << "PUT product database error: "
                          << error.base().what();

                Json::Value errorJson;
                errorJson["error"] = "Unable to update product";

                auto response =
                    drogon::HttpResponse::newHttpJsonResponse(errorJson);

                response->setStatusCode(
                    drogon::k500InternalServerError);

                (*responseCallback)(response);
            },

            name,
            description,
            price,
            stock,
            productId
        );
    },
    {drogon::Put}
);


    // ==========================================
    // 6. DELETE Existing Product
    // ==========================================

    drogon::app().registerHandler(
        "/api/products/{1}",
        [](const drogon::HttpRequestPtr &,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback,
           int productId)
        {
            // Validate product ID
            if (productId <= 0)
            {
                Json::Value errorJson;
                errorJson["error"] = "Invalid product ID";

                auto response =
                    drogon::HttpResponse::newHttpJsonResponse(errorJson);

                response->setStatusCode(drogon::k400BadRequest);
                callback(response);
                return;
            }

            auto dbClient = drogon::app().getDbClient();

            auto responseCallback =
                std::make_shared<
                    std::function<void(const drogon::HttpResponsePtr &)>>
                    (std::move(callback));

            // Delete product from PostgreSQL
            dbClient->execSqlAsync(
                "DELETE FROM products WHERE id = $1 RETURNING id",

                [responseCallback](const drogon::orm::Result &result)
                {
                    Json::Value responseJson;

                    if (result.empty())
                    {
                        responseJson["error"] = "Product not found";

                        auto response =
                            drogon::HttpResponse::newHttpJsonResponse(responseJson);

                        response->setStatusCode(drogon::k404NotFound);

                        (*responseCallback)(response);
                        return;
                    }

                    responseJson["message"] = "Product deleted";
                    responseJson["id"] = result[0]["id"].as<int>();

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(responseJson);

                    (*responseCallback)(response);
                },

                [responseCallback](const drogon::orm::DrogonDbException &error)
                {
                    LOG_ERROR << "DELETE product database error: "
                              << error.base().what();

                    Json::Value errorJson;
                    errorJson["error"] = "Unable to delete product";

                    auto response =
                        drogon::HttpResponse::newHttpJsonResponse(errorJson);

                    response->setStatusCode(
                        drogon::k500InternalServerError);

                    (*responseCallback)(response);
                },

                productId
            );
        },
        {drogon::Delete}
    );



    // ==========================================
    // 7. Start CloudShop API Server
    // ==========================================

    drogon::app().addListener("0.0.0.0", 8080);

    LOG_INFO << "CloudShop API started on port 8080";

    drogon::app().run();

    return 0;
}
