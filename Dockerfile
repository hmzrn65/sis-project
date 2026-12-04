# syntax=docker/dockerfile:1
#
# Two-stage build for the SIS application container.
#
#   build stage   : compiles the C++17 sources against libpqxx
#   runtime stage : carries only the binary and the PostgreSQL client library
#
# Ubuntu 22.04 is used on purpose: the project is developed and tested against
# its libpqxx 6.4.5 package, so the image links exactly the same library version.

# ---------------------------------------------------------------------------
# Build stage
# ---------------------------------------------------------------------------
FROM ubuntu:22.04 AS build

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      build-essential \
      cmake \
      pkg-config \
      libpqxx-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src

# Copy only what the build needs, so that editing docs or scripts does not
# invalidate the dependency layer above.
COPY CMakeLists.txt ./
COPY cmake ./cmake
COPY db ./db
COPY include ./include
COPY src ./src

RUN cmake -S . -B build \
      -DCMAKE_BUILD_TYPE=Release \
      -DBUILD_TESTING=OFF \
 && cmake --build build -j"$(nproc)" \
 && cmake --install build --prefix /opt/sis

# ---------------------------------------------------------------------------
# Runtime stage
# ---------------------------------------------------------------------------
FROM ubuntu:22.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive

# libpqxx-6.4 pulls in libpq5 transitively; ca-certificates is only useful if
# the connection string ever needs TLS, but it keeps the image future-proof.
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      libpqxx-6.4 \
      ca-certificates \
 && rm -rf /var/lib/apt/lists/* \
 && useradd --system --create-home --home-dir /home/sis \
      --shell /usr/sbin/nologin sis \
 && mkdir -p /var/log/sis \
 && chown -R sis:sis /var/log/sis

COPY --from=build /opt/sis/bin/sis /usr/local/bin/sis

ENV SIS_LOG_LEVEL=INFO

USER sis
WORKDIR /home/sis

# The container is a long-lived execution target: orchestration scripts create
# it once and then run "docker exec sis-app sis <command>" through the ./sis
# wrapper. Keeping it alive with sleep keeps startup cost out of every CRUD
# call and makes start.sh idempotent.
CMD ["sleep", "infinity"]
