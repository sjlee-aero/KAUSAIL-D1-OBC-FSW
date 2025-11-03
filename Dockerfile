FROM debian:12-slim
LABEL authors="Zapadlik"

ARG toolchain_file=gcc-arm-none-eabi-10.3-2021.10-x86_64-linux.tar.bz2
ARG toolchain_path=https://developer.arm.com/-/media/Files/downloads/gnu-rm/10.3-2021.10/
ARG cmake_file=cmake-3.25.1-linux-x86_64.sh
ARG cmake_path=https://cmake.org/files/v3.25/

RUN apt-get update && apt-get install -y bzip2 git && apt-get clean

# download the toolchain
ADD ${toolchain_path}/${toolchain_file} /opt/
# download the cmake
ADD ${cmake_path}/${cmake_file} /opt/

# One action for the better cache hit. Toolchain file tar is removed to save space.
RUN tar -x -f /opt/${toolchain_file} -C /opt/ && rm /opt/${toolchain_file}

# Make .sh install executable and install it. Delete script afterwards
RUN chmod +x /opt/${cmake_file} && /opt/${cmake_file} --prefix=/usr/local --skip-license && rm /opt/${cmake_file}

# Add cmake into bin
RUN ln -s /usr/local/bin/cmake /usr/bin/cmake

ENV PATH="/opt/gcc-arm-none-eabi-10.3-2021.10/bin:$PATH"

# Echo the CMake version during the build
RUN echo "CMake version:" && cmake --version

# Install make
RUN \
    apt-get update && \
    apt-get install -y make=4.3-4.1 && \
    apt-get clean
