
#include <drogon/drogon.h>
#include <json/json.h>

int main()
{
    // Health-check endpoint
    drogon::app().registerHandler(
        "/health",
        [](const drogon::HttpRequestPtr&,
           std::function<void(const drogon::HttpResponsePtr&)>&& callback)
        {
            Json::Value response;
            response["status"] = "healthy";
            response["application"] = "CloudShop";

            auto httpResponse =
                drogon::HttpResponse::newHttpJsonResponse(response);

            callback(httpResponse);
        },
        {drogon::Get}
    );

    // Return all products
    drogon::app().registerHandler(
        "/api/products",
        [](const drogon::HttpRequestPtr&,
           std::function<void(const drogon::HttpResponsePtr&)>&& callback)
        {
            Json::Value products(Json::arrayValue);

            Json::Value product;
            product["id"] = 1;
            product["name"] = "Laptop";
            product["price"] = 55000;

            products.append(product);

            auto httpResponse =
                drogon::HttpResponse::newHttpJsonResponse(products);

            callback(httpResponse);
        },
        {drogon::Get}
    );

    // Return one product
    drogon::app().registerHandler(
        "/api/products/1",
        [](const drogon::HttpRequestPtr&,
           std::function<void(const drogon::HttpResponsePtr&)>&& callback)
        {
            Json::Value product;
            product["id"] = 1;
            product["name"] = "Laptop";
            product["price"] = 55000;

            auto httpResponse =
                drogon::HttpResponse::newHttpJsonResponse(product);

            callback(httpResponse);
        },
        {drogon::Get}
    );

    // Start HTTP server
    drogon::app().addListener("0.0.0.0", 8080);
    drogon::app().run();

    return 0;
}
