
cmake_minimum_required(VERSION 3.20)

project(CloudShop VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Drogon CONFIG REQUIRED)

add_executable(cloudshop
    backend/src/main.cpp
)

target_link_libraries(cloudshop PRIVATE Drogon::Drogon)

message(STATUS "Building CloudShop C++ REST API")
