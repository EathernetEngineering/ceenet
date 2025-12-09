# SPDX-License-Identifier: MIT
# Copyright (C) 2025 Chloe Eather

cmake_minimum_required(VERSION 4.1)

find_package(libwebsockets CONFIG REQUIRED)

require_lws_config(LWS_ROLE_H1 1 requirements)
require_lws_config(LWS_ROLE_WS 1 requirements)
require_lws_config(LWS_WITHOUT_CLIENT 0 requirements)
require_lws_config(LWS_WITH_SECURE_STREAMS 1 requirements)
require_lws_config(LWS_WITH_SECURE_STREAMS_STATIC_POLICY_ONLY 0 requirements)
require_lws_config(LWS_WITH_TLS 1 requirements)

if (requirements)
	add_library(net-common connection.cpp)
	set_target_properties(net-common PROPERTIES
		CXX_STANDARD 20
		CXX_STANDARD_REQUIRED ON)
	target_include_directories(net-common PUBLIC ${CMAKE_SOURCE_DIR}/include)

	if (websockets_shared)
		target_link_libraries(net-common websockets_shared ${LIBWEBSOCKETS_DEP_LIBS})
		add_dependencies(net-common websockets_shared)
	else(websockets_shared)
		target_link_libraries(net-common websockets ${LIBWEBSOCKETS_DEP_LIBS})
	endif(websockets_shared)
endif(requirements)

