// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#ifndef CEE_WS_CLIENT_H_
#define CEE_WS_CLIENT_H_

#include <ceenet/common/connection.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include <libwebsockets.h>

namespace cee {
struct WSClientInfo {
	int port = 0;
	ConnectionFlags flags = ConnectionFlags::None;
	std::string policy;
	std::string address;
	std::string path;
	std::string protocol = "ceenet";
	std::string ssl_ca;

	ConnectionCallbacks DefaultCallbacks;
};

class WSClient {
	struct PerSession {
		Connection conn;
	};
public:
	WSClient(const WSClientInfo &info);
	~WSClient();

	void Start();
	void Stop();

	int Status() const { 
		return m_Status.load(std::memory_order_acquire);
	}

	int Active() const { 
		return m_Active.load(std::memory_order_acquire);
	}

	Connection &GetConnection()
	{
		auto ptr = reinterpret_cast<PerSession *>(lws_wsi_user(m_Wsi));
		return ptr->conn;
	}

	const Connection &GetConnection() const
	{
		auto ptr = reinterpret_cast<PerSession *>(lws_wsi_user(m_Wsi));
		return ptr->conn;
	}

private:
	void ThreadFunc();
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
	lws *m_Wsi;
	std::string m_ProtocolName;
	std::vector<Connection *> m_Connections;
	std::mutex m_ConnectionsMutex;

	ConnectionCallbacks m_DefCallbacks;
};
}

#endif

