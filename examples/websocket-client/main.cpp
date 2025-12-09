// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#include <ceenet/client/wsclient.h>

#include <chrono>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>

#include <cstdlib>
#include <unistd.h>
#include <getopt.h>
#include <signal.h>

enum OptSwitch {
	noSSL = 1,
	selfSigned,
	policy,
	protocol,
	address,
	path
};

static constexpr const char *shortOpts = "c:p:hv";
static constexpr option longOpts[] = {
	{ "port", required_argument, 0, 'p' },
	{ "cert", required_argument, 0, 'c' },
	{ "no-ssl", no_argument, 0, OptSwitch::noSSL },
	{ "allow-self-signed", no_argument, 0, OptSwitch::selfSigned },
	{ "policy", required_argument, 0, OptSwitch::policy },
	{ "protocol", required_argument, 0, OptSwitch::protocol },
	{ "address", required_argument, 0, OptSwitch::address },
	{ "path", required_argument, 0, OptSwitch::path },
	{ "help", no_argument, 0, 'h' },
	{ "usage", no_argument, 0, 'h' },
	{ "version", no_argument, 0, 'v' },
	{ 0, 0, 0, 0 },
};

static void PrintUsage(char *progname)
{
	std::cout << "Usage: " << progname << " [options]\n\n" <<
		"Options:\n" <<
		'\t' << "-p, --port=PORT         Port to use (default: 8443)\n" <<
		'\t' << "-c, --cert=FILE         File path to SSL certificate\n" <<
		'\t' << "--no-ssl                Don\'t use SSL\n" <<
		'\t' << "--allow-self-sigend     Allow self signed SSL certificates\n" <<
		'\t' << "--policy=FILE           File path to json policy\n" <<
		'\t' << "--protocol=NAME         Name of protocol to use\n" <<
		'\t' << "--address=DOMAIN        Destinaion address\n" <<
		'\t' << "--path=PATH             Endpoint path\n" <<
		'\t' << "-h, --help              Print this message\n" <<
		'\t' << "    --usage\n" <<
		'\t' << "-v, --version           Print program version" << std::endl;
}

static void PrintVersion(char *progname)
{
	std::cout << progname << " version 1.0.0" << std::endl;
}

static void ParseCommandLine(int argc, char *argv[], cee::WSClientInfo &info)
{
	char opt = 0;
	int optIdx = 0;
	opterr = 0;
	while ((opt = getopt_long(argc, argv, shortOpts, longOpts, &optIdx)) != -1) {
		switch (opt) {
			case 'p': {
				int port = std::atoi(optarg);
				if (port < 1 || port > std::numeric_limits<uint16_t>::max()) {
					std::cerr << "Invalid port provided: \"" << optarg << '\"' << std::endl;
					std::exit(1);
				}
				info.port = port;
			} break;

			case 'c':
				info.ssl_ca = optarg;
				break;

			case OptSwitch::noSSL:
				info.flags = (cee::ConnectionFlags)((int)info.flags &
					~((int)cee::ConnectionFlags::UseSSL));
				break;

			case OptSwitch::selfSigned:
				info.flags = (cee::ConnectionFlags)((int)info.flags |
					(int)cee::ConnectionFlags::AllowSelfSigned);
				break;

			case OptSwitch::policy:
				info.policy = optarg;
				break;

			case OptSwitch::protocol:
				info.protocol = optarg;
				break;

			case OptSwitch::address:
				info.address = optarg;
				break;

			case OptSwitch::path:
				info.path = optarg;
				break;

			case 'h':
				PrintUsage(argv[0]);
				std::exit(0);

			case 'v':
				PrintVersion(argv[0]);
				std::exit(0);

			default:
				std::cerr << "Invalid option: " << argv[optind - 1] << '\n';
				std::cerr << "\tRun " << argv[0] << " --help for more information" << std::endl;
				std::exit(1);
		}
	}
}

static int running;
static std::unique_ptr<cee::WSClient> client;

static int Run(cee::WSClientInfo &clientInfo) noexcept
{
	try {
		client = std::make_unique<cee::WSClient>(clientInfo);
	} catch (const std::exception &e) {
		std::cerr << "Caught exception\n\twhat(): " << e.what() << std::endl;
		return 1;
	}

	auto sigHandler = [](int sig){
		running = 0;
		const char *msg = "Signal handler called\n";
		const int len = strlen(msg);
		write(STDERR_FILENO, msg, len);
		client->Stop();
		const char *msg2 = "Stop handler called\n";
		const int len2 = strlen(msg2);
		write(STDERR_FILENO, msg2, len2);
	};
	signal(SIGINT, sigHandler);
	running = 1;
	client->Start();

	cee::Connection& conn = client->GetConnection();
	conn.EnqueueMessage<cee::TextMessage>("{\n"
									   "\t\"MsgVer\": \"1.0\",\n"
									   "\t\"DeviceId\": \"Dev-1\",\n"
									   "\t\"Location\": \"Room-1\"\n"
									   "}");
	conn.EnqueueMessage<cee::TextMessage>("{ \"Val\": \"134\" }");
	conn.EnqueueMessage<cee::TextMessage>("{ \"Val\": \"68\" }");
	conn.EnqueueMessage<cee::TextMessage>("{ \"Val\": \"222\" }");

	while (running && client->Active() && client->Status() >= 0)
		std::this_thread::sleep_for(std::chrono::milliseconds(250)); // nop

	return client->Status() < 0 ? client->Status() * -1 : client->Status();
}

static void ConnectCallback(cee::Connection *c)
{
	std::cout << "Connected: 0x" << std::ios::hex << c << '\n';
}

static void DisconnectCallback(cee::Connection *c)
{
	std::cout << "Disonnected\n";
}

static void RecvCallback(cee::Connection *c, void *msg, size_t len)
{
	std::cout << "Recv: " << std::string_view((char *)msg, len) << '\n';
}

static void SendCallback(cee::Connection *c, cee::Message *msg)
{
	std::cout << "Message Sent\n";
}

static void ErrorCallback(cee::Connection *c, void *msg, size_t len)
{
	std::cerr << std::string_view((char *)msg, len) << '\n';
}

int main(int argc, char *argv[])
{
	static const auto errorCallback = [](cee::Connection *c, void *msg, size_t len) {
		std::cerr << std::string_view((char *)msg, len) << '\n';
	};
	static const auto recvCallback = [](cee::Connection *c, void *msg, size_t len) {
		std::cout << "Recv: " << std::string_view((char *)msg, len) << '\n';
	};
	cee::WSClientInfo clientInfo = {
		.port = 8443,
		.flags = cee::ConnectionFlags::UseSSL,
		.path = "/",

		.DefaultCallbacks = {
			.ConnectCallback = ConnectCallback,
			.DisconnectCallback = DisconnectCallback,
			.RecvCallback = RecvCallback,
			.SendCallback = SendCallback,
			.ErrorCallback = ErrorCallback
		}
	};

	ParseCommandLine(argc, argv, clientInfo);

	if (clientInfo.address.empty()) {
		std::cerr << "Error: No address provided" << std::endl;
		return 1;
	}

	if (!clientInfo.ssl_ca.empty())
		std::cout << "Using SSL certificate: " << clientInfo.ssl_ca << '\n';
	if (!clientInfo.policy.empty())
		std::cout << "Using policy: " << clientInfo.policy << '\n';
	std::cout << "Using protocol: " << clientInfo.protocol << '\n';

	std::cout << "Connecting to " << clientInfo.address;
	if (clientInfo.port != 443 || clientInfo.port != 80)
		std::cout << ':' << clientInfo.port;
	std::cout << clientInfo.path << std::endl;

	return Run(clientInfo);
}

