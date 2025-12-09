// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#include <ceenet/common/connection.h>

namespace cee {
Connection::Connection()
 : m_Wsi(nullptr), m_Connected(false)
{}

Connection::Connection(void *conn)
 : m_Wsi(reinterpret_cast<lws *>(conn)), m_Connected(true)
{}

Connection::Connection(ConnectionCallbacks callbacks)
 : m_Wsi(nullptr), m_Callbacks(std::move(callbacks)),
   m_Connected(false)
{}

Connection::Connection(void *conn, ConnectionCallbacks callbacks)
 : m_Wsi(reinterpret_cast<lws *>(conn)),
   m_Callbacks(std::move(callbacks)), m_Connected(true)
{}

Connection::~Connection()
{
	if (m_Connected)
		Disconnect();
}

void Connection::Disconnect()
{
	if (!m_Connected)
		return;

	lws_close_reason(m_Wsi, LWS_CLOSE_STATUS_NORMAL, nullptr, 0);

	m_Connected = false;
	if (m_Callbacks.DisconnectCallback)
		m_Callbacks.DisconnectCallback(this);
}
}

