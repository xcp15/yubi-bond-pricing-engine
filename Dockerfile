
# Stage 1: Build
FROM gcc:14-bookworm AS build

# Install CMake
RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Copy project source
COPY . .

# Configure, compile and run tests
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j2 \
    && ctest --test-dir build --output-on-failure

# Stage 2: Runtime
# Use the same GCC runtime to avoid GLIBCXX version mismatch
FROM gcc:14-bookworm AS runtime

WORKDIR /app

COPY --from=build /app/build/bond_pricer /usr/local/bin/bond_pricer

# Default execution
ENTRYPOINT ["bond_pricer"]
CMD ["--demo"]
