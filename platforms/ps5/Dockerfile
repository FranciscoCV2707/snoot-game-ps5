# Toolchain reproducible para PS5: ps5-payload-sdk + SDL2 de ps5-payload-dev (T-881).
FROM ubuntu:24.04

ARG SDK_COMMIT=4122b714c7e7a9449d403812b9d640bf7a55af3f
ARG SDL_COMMIT=ee4c47dc0d617b3bc8f35108f9956baf228a1322
# libsamplerate 0.2.2, dependencia de audio que el port PS5 de SDL2 enlaza
# siempre (rama release-2.30.x-ps5); se compila estática con el mismo toolchain.
ARG SAMPLERATE_COMMIT=b9c20b93660c3683fda12e3c2a01f0021bf96c56
# libogg 1.3.5 y libvorbis 1.3.7, estáticas (vorbisfile para audio_native.c, T-907).
ARG OG_COMMIT=e1774cd77f471443541596e09078e78fdc342e4f
ARG VORBIS_COMMIT=0657aee69dec8508a0011f47f3b69d7538e9d262

ENV DEBIAN_FRONTEND=noninteractive
ENV PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk

RUN apt-get update && apt-get install -y --no-install-recommends \
    bash git cmake make python3 pkg-config ca-certificates file \
    clang-18 lld-18 llvm-18 \
    && rm -rf /var/lib/apt/lists/*

SHELL ["/bin/bash", "-c"]

# SDK fijado por commit (sin historial: solo el commit pedido).
RUN git init /opt/sdk-src \
    && git -C /opt/sdk-src remote add origin https://github.com/ps5-payload-dev/sdk.git \
    && git -C /opt/sdk-src fetch --depth 1 origin $SDK_COMMIT \
    && git -C /opt/sdk-src checkout --detach FETCH_HEAD \
    && make -C /opt/sdk-src DESTDIR=/opt/ps5-payload-sdk install

# libsamplerate (dependencia de audio de SDL2 en PS5) fijada por tag, estática.
RUN git init /opt/sr-src \
    && git -C /opt/sr-src remote add origin https://github.com/libsndfile/libsamplerate.git \
    && git -C /opt/sr-src fetch --depth 1 origin $SAMPLERATE_COMMIT \
    && git -C /opt/sr-src checkout --detach FETCH_HEAD \
    && . /opt/ps5-payload-sdk/toolchain/prospero.sh \
    && $CMAKE -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/ps5-payload-sdk -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DBUILD_SHARED_LIBS=OFF -DLIBSAMPLERATE_EXAMPLES=OFF -DLIBSAMPLERATE_INSTALL=ON -B /opt/sr-build -S /opt/sr-src \
    && $CMAKE --build /opt/sr-build -j$(nproc) \
    && env -u DESTDIR $CMAKE --install /opt/sr-build

# SDL2 fijado por commit, compilado con el toolchain del SDK (drivers PS5).
# SDL y el test son C puro: TRY_COMPILE a librería estática evita el check de
# enlace de CXX (libcxx.sh solo hace falta para payloads en C++).
# prospero.sh exporta DESTDIR=sysroot para empaquetar: se anula al instalar.
RUN git init /opt/sdl-src \
    && git -C /opt/sdl-src remote add origin https://github.com/ps5-payload-dev/SDL.git \
    && git -C /opt/sdl-src fetch --depth 1 origin $SDL_COMMIT \
    && git -C /opt/sdl-src checkout --detach FETCH_HEAD \
    && . /opt/ps5-payload-sdk/toolchain/prospero.sh \
    && $CMAKE -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/ps5-payload-sdk -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -B /opt/sdl-build -S /opt/sdl-src \
    && $CMAKE --build /opt/sdl-build -j$(nproc) \
    && env -u DESTDIR $CMAKE --install /opt/sdl-build

# libogg 1.3.5 estática (dependencia de libvorbis).
RUN git init /opt/og-src \
    && git -C /opt/og-src remote add origin https://github.com/xiph/ogg.git \
    && git -C /opt/og-src fetch --depth 1 origin $OG_COMMIT \
    && git -C /opt/og-src checkout --detach FETCH_HEAD \
    && . /opt/ps5-payload-sdk/toolchain/prospero.sh \
    && $CMAKE -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/ps5-payload-sdk -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF -DINSTALL_DOCS=OFF -B /opt/og-build -S /opt/og-src \
    && $CMAKE --build /opt/og-build -j$(nproc) \
    && env -u DESTDIR $CMAKE --install /opt/og-build

# libvorbis 1.3.7 estática (vorbisfile para audio_native.c).
# FindOgg.cmake es modo modulo (find_path/find_library): el toolchain re-enraiza
# la busqueda al sysroot, asi que se pasan las rutas ya resueltas y no se busca nada.
RUN git init /opt/vb-src \
    && git -C /opt/vb-src remote add origin https://github.com/xiph/vorbis.git \
    && git -C /opt/vb-src fetch --depth 1 origin $VORBIS_COMMIT \
    && git -C /opt/vb-src checkout --detach FETCH_HEAD \
    && . /opt/ps5-payload-sdk/toolchain/prospero.sh \
    && $CMAKE -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/ps5-payload-sdk -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DBUILD_SHARED_LIBS=OFF -DOGG_INCLUDE_DIR=/opt/ps5-payload-sdk/include -DOGG_LIBRARY=/opt/ps5-payload-sdk/lib/libogg.a -B /opt/vb-build -S /opt/vb-src \
    && $CMAKE --build /opt/vb-build -j$(nproc) \
    && env -u DESTDIR $CMAKE --install /opt/vb-build

# ELF mínimo de prueba: ventana 1920x1080, un rectángulo, lectura del mando.
COPY hello_sdl.c compat.c /src/
RUN . /opt/ps5-payload-sdk/toolchain/prospero.sh \
    && export PATH="/opt/ps5-payload-sdk/bin:$PATH" \
    && mkdir -p /out \
    && prospero-clang /src/hello_sdl.c /src/compat.c -o /out/hello_ps5.elf $(/opt/ps5-payload-sdk/bin/sdl2-config --cflags --libs) \
    && ls -l /out/hello_ps5.elf \
    && file /out/hello_ps5.elf \
    && (llvm-readelf-18 -h -d /out/hello_ps5.elf 2>/dev/null || /usr/lib/llvm-18/bin/llvm-readelf -h -d /out/hello_ps5.elf) | grep -E "Class|Machine|Type|NEEDED"
