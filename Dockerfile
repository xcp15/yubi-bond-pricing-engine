
# Build stage: pinned GCC 14 image
FROM gcc:14-bookworm@sha256:5e927c284bf55a7dc796262e311a0703344f62f41f5621eb56843111b1d37e15 AS build

# Use a fixed Debian snapshot for reproducible package resolution.
# Only the Bookworm main and updates repositories are needed for CMake.
RUN printf '%s\n' \
    'Types: deb' \
    'URIs: https://snapshot.debian.org/archive/debian/20261206T000000Z' \
    'Suites: bookworm bookworm-updates' \
    'Components: main' \
    'Signed-By: /usr/share/keyrings/debian-archive-keyring.gpg' \
    > /etc/apt/sources.list.d/debian.sources \
    && apt-get -o Acquire::Check-Valid-Until=false update \
    && apt-get install -y --no-install-recommends cmake=3.25.1-1 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

# Configure, compile and test.
RUN cmake --version \
    && cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j2 \
    && ctest --test-dir build --output-on-failure

# Runtime stage: same pinned GCC image for libstdc++ compatibility.
FROM gcc:14-bookworm@sha256:5e927c284bf55a7dc796262e311a0703344f62f41f5621eb56843111b1d37e15 AS runtime

WORKDIR /app

COPY --from=build /app/build/bond_pricer /usr/local/bin/bond_pricer

ENTRYPOINT ["bond_pricer"]
CMD ["--demo"]
