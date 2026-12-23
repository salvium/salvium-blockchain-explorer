# Pin the build and runtime base to one reviewed multi-architecture image.
FROM ubuntu:24.04@sha256:168a88cc61bdd95c8f871e3903d4e0a525e340c2b28a70dadd6d1503ecc7c391 AS builder

# Exact Salvium revision used for the explorer build. Override deliberately
# with --build-arg SALVIUM_REF=<full commit> when updating.
ARG SALVIUM_REF=46115d1bcf2c70ddc7c60ef544359f16f57b75f5

# Added DEBIAN_FRONTEND=noninteractive to workaround tzdata prompt on installation
ENV DEBIAN_FRONTEND="noninteractive"

# Install dependencies for monerod and xmrblocks compilation
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
    git \
    build-essential \
    cmake \
    miniupnpc \
    graphviz \
    doxygen \
    gperf \
    libtool \
    autotools-dev \
    automake \
    bsdmainutils \
    python3-zmq \
    libdbus-1-dev \
    libharfbuzz-dev \
    pkg-config \
    ca-certificates \
    curl \
    zip \
    libboost-all-dev \
    libunbound-dev \
    libunwind8-dev \
    libssl-dev \
    libcurl4-openssl-dev \
    libgtest-dev \
    libreadline-dev \
    libzmq3-dev \
    libsodium-dev \
    libhidapi-dev \
    libhidapi-libusb0 \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

# Set compilation environment variables
ENV CFLAGS='-fPIC'
ENV CXXFLAGS='-fPIC'
ENV USE_SINGLE_BUILDDIR=1
ENV BOOST_DEBUG=1
ENV MONERO_DIR="/root/salvium"

WORKDIR /root

# Clone and compile Salvium with all available threads.
ARG NPROC
RUN git clone https://github.com/salvium/salvium.git \
    && cd salvium \
    && git checkout --detach "${SALVIUM_REF}" \
    && git submodule update --init --recursive \
    && test -z "$NPROC" && nproc > /nproc || echo -n "$NPROC" > /nproc \
    && if [ "${SALVIUM_REF}" = "9aece4900ba42742d5957ea5ebda96478f1268b3" ]; then \
         cmake -S . -B build/release \
           -D CMAKE_BUILD_TYPE=Release \
           -D BUILD_TESTS=OFF \
           -D BUILD_DOCUMENTATION=OFF \
           -D BUILD_SHARED_LIBS=OFF \
           -D USE_DEVICE_TREZOR=OFF \
         && cmake --build build/release --parallel "$(cat /nproc)" \
         && echo -n "/root/salvium/build/release" > /monero-build-dir; \
       else \
         make -j"$(cat /nproc)" depends target=x86_64-unknown-linux-gnu \
         && echo -n "/root/salvium/build/x86_64-unknown-linux-gnu/release" > /monero-build-dir; \
       fi

# Bound explorer compilation separately without invalidating the cached core build.
ARG EXPLORER_NPROC=2
# Copy and cmake/make xmrblocks.
COPY . /root/salvium-blockchain-explorer/
WORKDIR /root/salvium-blockchain-explorer/build
RUN export MONERO_DIR=/root/salvium \
    && export MONERO_BUILD_DIR="$(cat /monero-build-dir)" \
    && DEPENDS_PREFIX=/root/salvium/contrib/depends/x86_64-unknown-linux-gnu \
    && if [ -f "${DEPENDS_PREFIX}/lib/cmake/Boost-1.92.0/BoostConfig.cmake" ]; then \
         cmake .. \
           -DBoost_DIR="${DEPENDS_PREFIX}/lib/cmake/Boost-1.92.0" \
           -DBoost_INCLUDE_DIR="${DEPENDS_PREFIX}/include" \
           -DBoost_NO_SYSTEM_PATHS=ON \
           -DBoost_USE_STATIC_LIBS=ON \
           -DBUILD_SECURITY_TESTS=ON \
         && grep -Fq \
           "=${DEPENDS_PREFIX}/lib/cmake/Boost-1.92.0" \
           CMakeCache.txt; \
       else \
         cmake .. -DBUILD_SECURITY_TESTS=ON; \
       fi \
    && make -j"${EXPLORER_NPROC}" \
    && ctest --output-on-failure

# Use ldd and awk to bundle up dynamic libraries for the final image
RUN zip /lib.zip $(ldd xmrblocks | grep -E '/[^\ ]*' -o)

# Use the exact same reviewed base for the final image.
FROM ubuntu:24.04@sha256:168a88cc61bdd95c8f871e3903d4e0a525e340c2b28a70dadd6d1503ecc7c391

# Added DEBIAN_FRONTEND=noninteractive to workaround tzdata prompt on installation
ENV DEBIAN_FRONTEND="noninteractive"

# Install unzip to handle bundled libs from builder stage
RUN apt-get update \
    && apt-get install -y --no-install-recommends unzip \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /lib.zip .
RUN unzip -o lib.zip && rm -rf lib.zip

# Add user and setup directories for salviumd and xmrblocks
RUN useradd -ms /bin/bash salvium \
    && mkdir -p /home/salvium/.salvium \
    && chown -R salvium:salvium /home/salvium/.salvium
USER salvium

# Switch to home directory and install newly built xmrblocks binary
WORKDIR /home/salvium
COPY --chown=salvium:salvium --from=builder /root/salvium-blockchain-explorer/build/xmrblocks .
COPY --chown=salvium:salvium --from=builder /root/salvium-blockchain-explorer/build/templates ./templates/

# Expose volume used for lmdb access by xmrblocks
VOLUME /home/salvium/.salvium

# Expose default explorer http port
EXPOSE 8081

ENTRYPOINT ["/home/salvium/xmrblocks"]

# Set sane defaults that are overridden if the user passes any commands
CMD ["--bindaddr=127.0.0.1", "--enable-json-api", "--enable-autorefresh-option"]
