
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# Install build tools and database dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libjsoncpp-dev \
    uuid-dev \
    zlib1g-dev \
    libssl-dev \
    libpq-dev \
    && rm -rf /var/lib/apt/lists/*

# Download Drogon framework
RUN git clone --depth 1 --recurse-submodules \
    https://github.com/drogonframework/drogon.git /tmp/drogon

# Build Drogon with PostgreSQL ORM support
RUN cmake -S /tmp/drogon -B /tmp/drogon/build \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_EXAMPLES=OFF \
    -DBUILD_CTL=OFF \
    -DBUILD_ORM=ON \
    -DBUILD_POSTGRESQL=ON \
    -DBUILD_SHARED_LIBS=OFF \
    && cmake --build /tmp/drogon/build -j2 \
    && cmake --install /tmp/drogon/build \
    && rm -rf /tmp/drogon

WORKDIR /app

COPY CMakeLists.txt .
COPY backend ./backend

# Build CloudShop
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j2

EXPOSE 8080

CMD ["./build/cloudshop"]
