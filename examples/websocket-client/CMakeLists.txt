# SPDX-License-Identifier: MIT
# Copyright (C) 2025 Chloe Eather

cmake_minimum_required(VERSION 4.1)

add_executable(websocket-client-example main.cpp)
target_link_libraries(websocket-client-example net-client)
set_target_properties(websocket-client-example PROPERTIES
		CXX_STANDARD 20
		CXX_STANDARD_REQUIRED ON)
