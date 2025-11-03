#!/bin/bash
cd ../..
mkdir -p build_standalone && cd build_standalone || exit
cmake -G "Unix Makefiles" "$@" .. -DCSP_NODE_ADDR=1 -DDEBUG_GDB=ON -DCSP_DEBUG_APP=ON -D__DEBUG=ON -DBUILD_TYPE=app-standalone
make -j "$(nproc)"