# SPDX-License-Identifier: MIT
# Copyright (C) 2025 Chloe Eather

cmake_minimum_required(VERSION 4.1)

add_executable(websocket-server-example main.cpp)
target_link_libraries(websocket-server-example net-server)
set_target_properties(websocket-server-example PROPERTIES
		CXX_STANDARD 20
		CXX_STANDARD_REQUIRED ON)
