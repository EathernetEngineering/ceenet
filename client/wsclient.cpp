// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#include <ceenet/client/wsclient.h>

#include <algorithm>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>

#include <libwebsockets.h>

namespace cee {
static void ClientLog(int level, const char *line)
{
	std::cerr << "LWS LOG [" << level << "]: " << line << '\n';
}

WSClient::WSClient(const WSClientInfo &info)
 : m_Status(0), m_LwsCtx(nullptr), m_ProtocolName(info.protocol),
   m_DefCallbacks(info.DefaultCallbacks)
{
	lws_context_creation_info ci;
	memset(&ci, 0, sizeof(ci));

	m_Protocols.push_back({
			.name = m_ProtocolName.c_str(),
			.callback = CCallback,
			.per_session_data_size = sizeof(PerSession),
			.rx_buffer_size = 0
		});
	m_Protocols.push_back(LWS_PROTOCOL_LIST_TERM);

	ci.port = -1;
	ci.options = LWS_SERVER_OPTION_DO_SSL_GLOBAL_INIT;
	ci.protocols = m_Protocols.data();
	if (!info.ssl_ca.empty())
		ci.client_ssl_ca_filepath = info.ssl_ca.c_str();
	ci.user = this;
	
	lws_set_log_level(LLL_USER | LLL_ERR | LLL_WARN | LLL_NOTICE | LLL_CLIENT,
		ClientLog);

	m_LwsCtx = lws_create_context(&ci);
	if (!m_LwsCtx) {
		m_Status.store(-1);
		throw std::runtime_error("failed to create context");
	}

	lws_client_connect_info conInfo = {
		.context = m_LwsCtx,
		.address = info.address.c_str(),
		.port = info.port,
		.ssl_connection = ConFlagsToLws(info.flags),
		.path = info.path.c_str(),
		.host = info.address.c_str(),
		.origin = info.address.c_str(),
		.protocol = m_ProtocolName.c_str()
	};

	m_Wsi = lws_client_connect_via_info(&conInfo);
	if (!m_Wsi) {
		m_Status.store(-1);
		throw std::runtime_error(std::format("failed to connect to \"{}:{}{}\"",
									   info.address, info.port, info.path));
	}
	m_Active = 1;
	void *pss = lws_wsi_user(m_Wsi);
	Connection *conn = &reinterpret_cast<PerSession *>(pss)->conn;
	conn = new (conn) Connection(m_Wsi, m_DefCallbacks);
}

WSClient::~WSClient()
{
	Stop();

	if (m_LwsCtx) {
		lws_context_destroy(m_LwsCtx);
		m_LwsCtx = nullptr;
	}
}

void WSClient::Start()
{
	m_Thread = std::thread(std::bind(&WSClient::ThreadFunc, this));
}

void WSClient::Stop()
{
	m_Active.store(0);
	{
		std::scoped_lock lock(m_ConnectionsMutex);
		for (auto &conn : m_Connections) {
			conn->Disconnect();
		}
	}
	lws_cancel_service(m_LwsCtx);
	if (m_Thread.joinable())
		m_Thread.join();
}

void WSClient::ThreadFunc()
{
	while (m_Active.load(std::memory_order_acquire) &&
		m_Status.load(std::memory_order_acquire) >= 0)
	{
		{
			std::scoped_lock lock(m_ConnectionsMutex);
			if (GetConnection().Connected()) {
				if (!GetConnection().m_OutgoingMessages.empty()) {
					lws_callback_on_writable(m_Wsi);
				}
			}
		}
		lws_service(m_LwsCtx, 50);
	}
};

int WSClient::CCallback(lws *wsi, lws_callback_reasons reason, void *user, void *in, size_t len)
{
	lws_context *ctx = lws_get_context(wsi);
	WSClient *inst = reinterpret_cast<WSClient *>(lws_context_user(ctx));
	Connection *c = &reinterpret_cast<PerSession *>(user)->conn;
	switch (reason) {
		case LWS_CALLBACK_CLIENT_ESTABLISHED:
			{
				std::scoped_lock lock(inst->m_ConnectionsMutex);
				inst->m_Connections.push_back(c);
			}
			if (c->m_Callbacks.ConnectCallback)
				c->m_Callbacks.ConnectCallback(c);
			break;

		case LWS_CALLBACK_CLIENT_RECEIVE:
			if (c->m_Callbacks.RecvCallback)
				c->m_Callbacks.RecvCallback(c, in, len);
			break;

		case LWS_CALLBACK_CLIENT_WRITEABLE:
			SendMessage(wsi, c);
		break;

		case LWS_CALLBACK_CLIENT_CONNECTION_ERROR:
			inst->m_Status = -1;
			if (c && c->m_Callbacks.ErrorCallback)
				c->m_Callbacks.ErrorCallback(c, in, len);
			else if (inst->m_DefCallbacks.ErrorCallback)
				inst->m_DefCallbacks.ErrorCallback(nullptr, in, len);
			break;

		case LWS_CALLBACK_CLIENT_CLOSED: {
			c->m_Connected = 0;
			if (c->m_Callbacks.DisconnectCallback)
				c->m_Callbacks.DisconnectCallback(c);
			c->~Connection();
			{	
				std::scoped_lock lock(inst->m_ConnectionsMutex);
				auto it = std::find(inst->m_Connections.begin(), inst->m_Connections.end(), c);
				if (it != inst->m_Connections.end())
					inst->m_Connections.erase(it);
				if (inst->m_Connections.empty()) {
					inst->m_Active = 0;
					lws_cancel_service(ctx);
				}
			}
		} break;

		default:
			break;
	}
	return 0;
}

void WSClient::SendMessage(lws *wsi, Connection *conn)
{
	auto &queue = conn->m_OutgoingMessages;
	uint8_t buf[LWS_PRE + 4096];
	uint8_t *largeBuf = nullptr;

	if (queue.empty())
		return;

	auto msg = queue.pop_front();
	if (msg->size() > 4096) {
		largeBuf = new uint8_t[LWS_PRE + msg->size()];
		std::copy(msg->data(), msg->data() + msg->size(), largeBuf + LWS_PRE);
		lws_write(wsi, largeBuf + LWS_PRE, msg->size(), msg->type());
		delete[] largeBuf;
	} else {
		std::copy(msg->data(), msg->data() + msg->size(), buf + LWS_PRE);
		lws_write(wsi, buf + LWS_PRE, msg->size(), msg->type());
	}

	if (conn->m_Callbacks.SendCallback)
		conn->m_Callbacks.SendCallback(conn, msg.get());
}
}
