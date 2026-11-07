FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y build-essential cmake curl && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY CMakeLists.txt .
COPY src/ src/
COPY libs/ libs/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build --config Release

RUN mkdir -p /app/data

CMD ["./build/WeatherBot"]
