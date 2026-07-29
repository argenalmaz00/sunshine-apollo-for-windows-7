FROM debian@sha256:b1a741487078b369e78119849663d7f1a5341ef2768798f7b7406c4240f86aef
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates curl git nodejs npm nsis=3.08-3+deb12u1 python3 python3-pefile wine wine64 xz-utils && rm -rf /var/lib/apt/lists/*
RUN apt-get update && apt-get install -y --no-install-recommends zstd && rm -rf /var/lib/apt/lists/*
COPY docker/windows7/install_msys2_packages.py /usr/local/bin/install-msys2-packages
RUN install-msys2-packages mingw-w64-x86_64-boost mingw-w64-x86_64-cmake mingw-w64-x86_64-curl-winssl mingw-w64-x86_64-MinHook mingw-w64-x86_64-miniupnpc mingw-w64-x86_64-ninja mingw-w64-x86_64-onevpl mingw-w64-x86_64-openssl mingw-w64-x86_64-opus mingw-w64-x86_64-pkgconf mingw-w64-x86_64-gcc mingw-w64-x86_64-winpthreads mingw-w64-x86_64-nlohmann_json
ENV WINEDEBUG=-all WINEPREFIX=/opt/wineprefix
ENV PATH=/opt/msys64/mingw64/bin:$PATH
RUN wineboot --init
RUN curl -fsSLO https://nodejs.org/dist/v22.14.0/node-v22.14.0-linux-x64.tar.xz \
 && curl -fsSLO https://nodejs.org/dist/v22.14.0/SHASUMS256.txt \
 && grep " node-v22.14.0-linux-x64.tar.xz$" SHASUMS256.txt | sha256sum -c - \
 && tar -xJf node-v22.14.0-linux-x64.tar.xz -C /usr/local --strip-components=1 \
 && rm node-v22.14.0-linux-x64.tar.xz SHASUMS256.txt
COPY docker/windows7/build.sh /usr/local/bin/build-apollo-win7
WORKDIR /src
ENTRYPOINT ["/usr/local/bin/build-apollo-win7"]
