FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ARG QT_VERSION=6.12.1
ARG AQT_VERSION=3.3.0
ARG QTLOCATION_URL=https://download.qt.io/online/qtsdkrepository/linux_x64/desktop/qt6_6121/qt6_6121_qtlocation/qt.qt6.6121.addons.qtlocation.linux_gcc_64/6.12.1-0-202611180427qtlocation-Linux-RHEL_9_6-GCC-Linux-RHEL_9_6-X86_64.7z
ARG QTLOCATION_SHA256=cfb8bf045e192e25a5f6d0c4601f80dbcf89834d7f32d3e1846b2ebaf35d8e11

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        cmake \
        curl \
        libdbus-1-3 \
        libegl1-mesa-dev \
        libfontconfig1 \
        libgl1-mesa-dev \
        libglib2.0-0 \
        libvulkan-dev \
        libxcb1 \
        libxkbcommon-dev \
        libxkbcommon-x11-0 \
        ninja-build \
        p7zip-full \
        pkg-config \
        python3-pip \
        python3-venv \
    && rm -rf /var/lib/apt/lists/*

RUN python3 -m venv /tmp/aqt-venv \
    && /tmp/aqt-venv/bin/pip install --no-cache-dir "aqtinstall==${AQT_VERSION}" \
    && /tmp/aqt-venv/bin/aqt install-qt linux desktop ${QT_VERSION} linux_gcc_64 \
        -O /opt/qt \
        -m qtpositioning \
        --archives icu qtbase qtdeclarative qtsvg qttools \
    && curl -fsSL "${QTLOCATION_URL}" -o /tmp/qtlocation.7z \
    && echo "${QTLOCATION_SHA256}  /tmp/qtlocation.7z" | sha256sum -c - \
    && if 7z l /tmp/qtlocation.7z | grep -q "gcc_64/"; then \
           7z x /tmp/qtlocation.7z -o/opt/qt/${QT_VERSION} -y >/dev/null; \
       else \
           7z x /tmp/qtlocation.7z -o/opt/qt/${QT_VERSION}/gcc_64 -y >/dev/null; \
       fi \
    && rm -rf /tmp/aqt-venv /tmp/qtlocation.7z

ENV LC_ALL=C.UTF-8
ENV LANG=C.UTF-8
ENV CMAKE_PREFIX_PATH=/opt/qt/${QT_VERSION}/gcc_64
ENV CMAKE_GENERATOR=Ninja
ENV CMAKE_BUILD_TYPE=Release
ENV PATH="/opt/qt/${QT_VERSION}/gcc_64/bin:${PATH}"

WORKDIR /workspace
COPY . /workspace

RUN cmake -S . -B build && cmake --build build

CMD ["sh", "-c", "cmake -S . -B build && cmake --build build"]
