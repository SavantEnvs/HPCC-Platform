# syntax=docker/dockerfile:1.7
# Commit image for HPCC-Platform's jlib fuzz targets. Upstream's CMake build needs its vcpkg tree
# (hours to build), so mayhem/build.sh compiles jlib's own source list against Debian -dev packages;
# jwt-cpp (header-only, not in Debian) is fetched once, pinned, into /opt/toolchains/deps.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -yq --no-install-recommends \
        make liblz4-dev libyaml-dev libprotobuf-dev libcurl4-openssl-dev nlohmann-json3-dev \
        opentelemetry-cpp-dev libzstd-dev libssl-dev zlib1g-dev liburing-dev \
 && rm -rf /var/lib/apt/lists/*

ARG JWT_CPP_VER=0.7.1
ARG JWT_CPP_SHA256=e52f247d5e62fac5da6191170998271a70ce27f747f2ce8fde9b09f96a5375a4
RUN d=/opt/toolchains/deps/jwt-cpp-${JWT_CPP_VER} && mkdir -p "$d/src" \
 && curl -fsSL -o /tmp/jwt.tgz https://github.com/Thalhammer/jwt-cpp/archive/refs/tags/v${JWT_CPP_VER}.tar.gz \
 && echo "${JWT_CPP_SHA256}  /tmp/jwt.tgz" | sha256sum -c - \
 && tar -xzf /tmp/jwt.tgz --strip-components=1 -C "$d/src" && rm -f /tmp/jwt.tgz \
 && ln -s src/include "$d/include" && chmod -R a+rX "$d"
USER mayhem

WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
