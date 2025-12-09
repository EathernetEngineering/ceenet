# SPDX-License-Identifier: MIT
# Copyright (C) 2025 Chloe Eather

cmake_minimum_required(VERSION 4.1)

add_library(net-client wsclient.cpp)
target_link_libraries(net-client net-common)
set_target_properties(net-client PROPERTIES
		CXX_STANDARD 20
		CXX_STANDARD_REQUIRED ON)
target_include_directories(net-client PUBLIC ${CMAKE_SOURCE_DIR}/include)

