# Stage 1: Build
FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y \
    cmake \
    g++ \
    make \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN mkdir -p build && cd build \
    && cmake .. -DCMAKE_BUILD_TYPE=Release \
    && make -j$(nproc)

# Stage 2: Runtime (static binary — no extra libs needed)
FROM debian:bookworm-slim

WORKDIR /app
COPY --from=builder /app/build/event_engine .

CMD ["./event_engine"]
