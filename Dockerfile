FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates cmake g++ make libboost-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt ./
COPY src/server.cpp src/server.cpp
RUN cmake -S . -B build -DBUILD_DESKTOP=OFF -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel

FROM debian:bookworm-slim
RUN useradd --system --no-create-home --uid 10001 relay
COPY --from=build /app/build/server /usr/local/bin/request-server
USER relay
EXPOSE 12345
ENTRYPOINT ["/usr/local/bin/request-server"]
