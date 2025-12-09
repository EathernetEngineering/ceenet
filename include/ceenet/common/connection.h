// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#ifndef CEE_COMMON_CONNECTION_H_
#define CEE_COMMON_CONNECTION_H_

#include <ceenet/common/mtqueue.h>

#include <functional>
#include <memory>
#include <string>

#include <libwebsockets.h>
#include <type_traits>

namespace cee {
class Connection;

enum class ConnectionFlags : uint32_t {
	None                    = 0,
	UseSSL                  = (1 << 0),
	AllowSelfSigned         = (1 << 1),
	SkipCheckSSLHostname    = (1 << 2),
	AllowExpired            = (1 << 3),
	AllowInsecure           = (1 << 4)
};

inline constexpr int ConFlagsToLws(ConnectionFlags f) {
	int r = 0;

	if ((int)f & (int)ConnectionFlags::UseSSL)
		r |= LCCSCF_USE_SSL;
	if ((int)f & (int)ConnectionFlags::SkipCheckSSLHostname)
		r |= LCCSCF_SKIP_SERVER_CERT_HOSTNAME_CHECK;
	if ((int)f & (int)ConnectionFlags::AllowSelfSigned)
		r |= LCCSCF_ALLOW_SELFSIGNED;
	if ((int)f & (int)ConnectionFlags::AllowExpired)
		r |= LCCSCF_ALLOW_EXPIRED;
	if ((int)f & (int)ConnectionFlags::AllowInsecure)
		r |= LCCSCF_ALLOW_INSECURE;

	return r;
}

struct Message {
	virtual std::size_t size() const
	{
		return 0;
	}

	virtual const uint8_t *data() const
	{
		return nullptr;
	}

	virtual lws_write_protocol type() const
	{
		return LWS_WRITE_BINARY;
	}
};

struct BinaryMessage : Message {
	void *bin;
	size_t length;

	virtual std::size_t size() const override
	{
		return length;
	}

	virtual const uint8_t *data() const override
	{
		return reinterpret_cast<uint8_t *>(bin);
	}

	virtual lws_write_protocol type() const override
	{
		return LWS_WRITE_BINARY;
	}

	BinaryMessage()
	 : bin(nullptr), length(0)
	{}

	BinaryMessage(uint8_t *d, size_t len)
	 : bin(d), length(len)
	{}
};

struct TextMessage : Message {
	std::string message;

	virtual std::size_t size() const override
	{
		return message.size();
	}

	virtual const uint8_t *data() const override
	{
		return reinterpret_cast<const uint8_t *>(message.data());
	}

	virtual lws_write_protocol type() const override
	{
		return LWS_WRITE_TEXT;
	}

	TextMessage() = default;

	explicit TextMessage(const std::string &msg)
	 : message(msg)
	{}

	explicit TextMessage(std::string &&msg)
	 : message(std::move(msg))
	{}

	explicit TextMessage(const char *msg, std::size_t len)
	 : message(msg, len)
	{}
};

struct ConnectionCallbacks {
	std::function<void(Connection *)> ConnectCallback;
	std::function<void(Connection *)> DisconnectCallback;
	std::function<void(Connection *, void *, size_t)> RecvCallback;
	std::function<void(Connection *, Message *)> SendCallback;
	std::function<void(Connection *, void *, size_t)> ErrorCallback;
};

class Connection {
public:
	Connection();
	explicit Connection(void *conn);
	explicit Connection(ConnectionCallbacks callbacks);
	explicit Connection(void *conn, ConnectionCallbacks callbacks);
	~Connection();

	bool Connected() const noexcept { return m_Connected; }
	void Disconnect();

	ConnectionCallbacks& Callbacks() noexcept { return m_Callbacks; }

	template<typename Msg, typename... Args>
	requires std::is_base_of_v<Message, Msg> &&
		std::is_constructible_v<Msg, Args...>
	void EnqueueMessage(Args &&...args)
	{
		auto ptr = std::make_unique<Msg>(std::forward<Args>(args)...);
		m_OutgoingMessages.push_back(std::move(ptr));
	}

	template<typename Msg>
	requires std::is_base_of_v<Message, Msg>
	void EnqueueMessage(std::unique_ptr<Msg>&& msg) {
		m_OutgoingMessages.push_back(std::move(msg));
	}

	template<typename Msg, typename... Args>
	requires std::is_base_of_v<Message, Msg> &&
		std::is_constructible_v<Msg, Args...>
	void EnqueuePriorityMessage(Args &&...args)
	{
		auto ptr = std::make_unique<Msg>(std::forward<Args>(args)...);
		m_OutgoingMessages.push_front(std::move(ptr));
	}

	template<typename Msg>
	requires std::is_base_of_v<Message, Msg>
	void EnqueuePriorityMessage(std::unique_ptr<Msg>&& msg) {
		m_OutgoingMessages.push_front(std::move(msg));
	}

	mtqueue<std::unique_ptr<Message>>& GetIncomingMessages()
	{
		return m_IncomingMessages;
	}

	const mtqueue<std::unique_ptr<Message>>& GetIncomingMessages() const
	{
		return m_IncomingMessages;
	}

private:
	lws *m_Wsi;
	ConnectionCallbacks m_Callbacks;

	bool m_Connected;

	mtqueue<std::unique_ptr<Message>> m_IncomingMessages;
	mtqueue<std::unique_ptr<Message>> m_OutgoingMessages;

private:
	friend class WSClient;
	friend class WSServer;
};
}

#endif 
