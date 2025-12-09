# SPDX-License-Identifier: MIT
# Copyright (C) 2025 Chloe Eather

cmake_minimum_required(VERSION 4.1)

add_library(net-server wsserver.cpp)
target_link_libraries(net-server net-common)
set_target_properties(net-server PROPERTIES
		CXX_STANDARD 20
		CXX_STANDARD_REQUIRED ON)
target_include_directories(net-server PUBLIC ${CMAKE_SOURCE_DIR}/include)

