// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#include <ceenet/server/wsserver.h>

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

#include <libwebsockets.h>

namespace cee {
static void ServerLog(int level, const char *line)
{
	std::cerr << "LWS LOG [" << level << "]: " << line << '\n';
}

WSServer::WSServer(const WSServerInfo &info)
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

	ci.port = info.port;
	ci.options = LWS_SERVER_OPTION_DO_SSL_GLOBAL_INIT;
	ci.protocols = m_Protocols.data();
	if (!info.ssl_certificate.empty())
		ci.ssl_cert_filepath = info.ssl_certificate.c_str();
	if (!info.ssl_private_key.empty())
		ci.ssl_private_key_filepath = info.ssl_private_key.c_str();
	ci.user = this;
	
	lws_set_log_level(LLL_USER | LLL_ERR | LLL_WARN | LLL_NOTICE | LLL_CLIENT,
		ServerLog);

	m_LwsCtx = lws_create_context(&ci);
	if (!m_LwsCtx) {
		m_Status.store(-1);
		throw std::runtime_error("failed to create context");
	}

	// m_LwsVHost = lws_get_vhost(m_LwsCtx);
	// if (!m_LwsVHost) {
	// 	m_Status.store(-1);
	// 	throw std::runtime_error("failed to create vhost");
	// }

	m_Active = 1;
}

WSServer::~WSServer()
{
	Stop();

	if (m_LwsCtx) {
		lws_context_destroy(m_LwsCtx);
		m_LwsCtx = nullptr;
	}
}

void WSServer::Start()
{
	auto run = [this](){
		while (m_Active.load(std::memory_order_acquire) &&
			m_Status.load(std::memory_order_acquire) >= 0)
		{
			{
				std::scoped_lock lock(m_ConnectionsMutex);
				for (auto conn : m_Connections) {
					if (conn->Connected()) {
						if (!conn->m_OutgoingMessages.empty()) {
							lws_callback_on_writable(conn->m_Wsi);
						}
					}
				}
			}
			lws_service(m_LwsCtx, 50);
		}
	};
	m_Thread = std::thread(run);
}

void WSServer::Stop()
{
	m_Active.store(0);
	lws_cancel_service(m_LwsCtx);
	if (m_Thread.joinable())
		m_Thread.join();
}

int WSServer::CCallback(lws *wsi, lws_callback_reasons reason, void *user, void *in, size_t len)
{
	lws_context *ctx = lws_get_context(wsi);
	WSServer *inst = reinterpret_cast<WSServer *>(lws_context_user(ctx));
	Connection *c = &reinterpret_cast<PerSession *>(user)->conn;
	switch (reason) {
		case LWS_CALLBACK_ESTABLISHED:
			c = new (c) Connection(wsi);
			c->m_Connected = 1;
			{
				std::scoped_lock lock(inst->m_ConnectionsMutex);
				inst->m_Connections.push_back(c);
			}
			if (inst->m_DefCallbacks.ConnectCallback)
				c->m_Callbacks.ConnectCallback = inst->m_DefCallbacks.ConnectCallback;
			if (inst->m_DefCallbacks.DisconnectCallback)
				c->m_Callbacks.DisconnectCallback = inst->m_DefCallbacks.DisconnectCallback;
			if (inst->m_DefCallbacks.RecvCallback)
				c->m_Callbacks.RecvCallback = inst->m_DefCallbacks.RecvCallback;
			if (inst->m_DefCallbacks.SendCallback) {
				c->m_Callbacks.SendCallback = inst->m_DefCallbacks.SendCallback;
				lws_callback_on_writable(wsi);
			}
			if (inst->m_DefCallbacks.ErrorCallback)
				c->m_Callbacks.ErrorCallback = inst->m_DefCallbacks.ErrorCallback;
			if (c->m_Callbacks.ConnectCallback)
				c->m_Callbacks.ConnectCallback(c);
			std::cout << "Client connection\n";
			break;

		case LWS_CALLBACK_RECEIVE:
			if (c->m_Callbacks.RecvCallback)
				c->m_Callbacks.RecvCallback(c, in, len);
			break;

		case LWS_CALLBACK_SERVER_WRITEABLE:
			SendMessage(wsi, c);
		break;

		case LWS_CALLBACK_CLIENT_CONNECTION_ERROR:
			inst->m_Status = -1;
			if (c && c->m_Callbacks.ErrorCallback)
				c->m_Callbacks.ErrorCallback(c, in, len);
			else if (inst->m_DefCallbacks.ErrorCallback)
				inst->m_DefCallbacks.ErrorCallback(nullptr, in, len);
			break;

		case LWS_CALLBACK_CLOSED: {
			c->m_Connected = 0;
			if (c->m_Callbacks.DisconnectCallback)
				c->m_Callbacks.DisconnectCallback(c);
			c->~Connection();
			
			{
				std::scoped_lock lock(inst->m_ConnectionsMutex);
				auto it = std::find(inst->m_Connections.begin(), inst->m_Connections.end(), c);
				if (it != inst->m_Connections.end())
					inst->m_Connections.erase(it);
				if (inst->m_Connections.size() == 0)
					inst->m_Active = 0;
			}
		} break;

		default:
			break;
	}
	return 0;
}

void WSServer::SendMessage(lws *wsi, Connection *conn)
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
		lws_write(wsi, buf + LWS_PRE, msg->size() + LWS_PRE, msg->type());
	}

	if (conn->m_Callbacks.SendCallback)
		conn->m_Callbacks.SendCallback(conn, msg.get());
}
}

