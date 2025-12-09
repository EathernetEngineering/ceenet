// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#ifndef CEE_WS_SERVER_H_
#define CEE_WS_SERVER_H_

#include <ceenet/common/connection.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include <libwebsockets.h>

namespace cee {
struct WSServerInfo {
	int port = 0;
	std::string policy;
	std::string address;
	std::string protocol = "ceenet";
	std::string ssl_certificate;
	std::string ssl_private_key;

	ConnectionCallbacks DefaultCallbacks;
};

class WSServer {
	struct PerSession {
		Connection conn;
	};
public:
	WSServer(const WSServerInfo &info);
	~WSServer();

	int Status() const { 
		return m_Status.load(std::memory_order_acquire);
	}
	int Active() const { 
		return m_Active.load(std::memory_order_acquire);
	}

	void Start();
	void Stop();

private:
	static int CCallback(lws *wsi, lws_callback_reasons reason,
					  void *user,
					  void *in, size_t len);
	static void SendMessage(lws *wsi, Connection *conn);

private:
	std::atomic<int> m_Status;
	std::atomic<int> m_Active;
	std::thread m_Thread;
	std::vector<lws_protocols> m_Protocols;
	lws_context *m_LwsCtx;
	lws_vhost *m_LwsVHost;
	std::string m_ProtocolName;
	std::vector<Connection *> m_Connections;
	std::mutex m_ConnectionsMutex;

	ConnectionCallbacks m_DefCallbacks;
};
}

#endif

