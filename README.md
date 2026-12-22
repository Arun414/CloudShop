
# CloudShop - C++ AWS Three-Tier Application

A hands-on e-commerce application built using C++ and AWS.

## Technology Stack

- C++17
- Drogon REST Framework
- CMake
- Docker
- PostgreSQL (upcoming)
- AWS (upcoming)
- Terraform (upcoming)
- GitHub Actions (upcoming)

## Current Features

- GET /health
- GET /api/products
- GET /api/products/1
- Dockerized C++ REST API

## Run Locally

Build Docker image:

```bash
docker build -t cloudshop-api -f backend/Dockerfile .
```

Run application:

```bash
docker run --rm -d -p 8080:8080 --name cloudshop-api cloudshop-api
```

Test:

```bash
curl http://localhost:8080/health
```

## Project Roadmap

- [x] C++ application setup
- [x] CMake build
- [x] Drogon REST API
- [x] Docker containerization
- [ ] PostgreSQL integration
- [ ] CRUD operations
- [ ] React frontend
- [ ] AWS three-tier architecture
- [ ] Terraform infrastructure
- [ ] GitHub Actions CI/CD
- [ ] CloudWatch monitoring
