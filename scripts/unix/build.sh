#!/bin/bash
cd ../..
mkdir -p build && cd build || exit
cmake -G "Unix Makefiles" "$@" .. -DCSP_NODE_ADDR=1 -DDEBUG_GDB=ON -DCSP_DEBUG_APP=ON -D__DEBUG=ON -DBUILD_TYPE=app
make -j "$(nproc)"