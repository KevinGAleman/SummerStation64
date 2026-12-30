FROM debian:trixie-slim
RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential git python3 python3-pil wget ca-certificates nodejs \
    && rm -rf /var/lib/apt/lists/*
RUN wget -q -O /tmp/toolchain.deb "https://github.com/n64brew/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-$(dpkg --print-architecture | sed 's/amd64/x86_64/').deb" \
    && dpkg -i /tmp/toolchain.deb \
    && rm /tmp/toolchain.deb
ENV N64_INST=/opt/libdragon
RUN git config --system --add safe.directory '*'
COPY . /usr/src/libdragon
RUN cd /usr/src/libdragon && ./build.sh --no-examples && rm -rf build
