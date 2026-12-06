FROM gcc:14-bookworm AS build
WORKDIR /app
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2 && ctest --test-dir build --output-on-failure
FROM debian:bookworm-slim
COPY --from=build /app/build/bond_pricer /usr/local/bin/bond_pricer
ENTRYPOINT ["bond_pricer", "--demo"]
