// SPDX-License-Identifier: MIT
// Copyright (C) 2025 Chloe Eather

#include <ceenet/server/wsserver.h>

#include <chrono>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>

#include <cstdlib>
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

static constexpr const char *shortOpts = "k:c:p:hv";
static constexpr option longOpts[] = {
	{ "port", required_argument, 0, 'p' },
	{ "cert", required_argument, 0, 'c' },
	{ "private-key", required_argument, 0, 'k' },
	{ "policy", required_argument, 0, OptSwitch::policy },
	{ "protocol", required_argument, 0, OptSwitch::protocol },
	{ "address", required_argument, 0, OptSwitch::address },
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
		'\t' << "-k, --private-key=FILE  File path to SSL certificate\n" <<
		'\t' << "--policy=FILE           File path to json policy\n" <<
		'\t' << "--protocol=NAME         Name of protocol to use\n" <<
		'\t' << "--address=DOMAIN        Destinaion address\n" <<
		'\t' << "-h, --help              Print this message\n" <<
		'\t' << "    --usage\n" <<
		'\t' << "-v, --version           Print program version" << std::endl;
}

static void PrintVersion(char *progname)
{
	std::cout << progname << " version 1.0.0" << std::endl;
}

static void ParseCommandLine(int argc, char *argv[], cee::WSServerInfo &info)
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
				info.ssl_certificate = optarg;
				break;

			case 'k':
				info.ssl_private_key = optarg;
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

int running = 0;
static std::unique_ptr<cee::WSServer> server;

static int Run(const cee::WSServerInfo &serverInfo) noexcept
{
	try {
		server = std::make_unique<cee::WSServer>(serverInfo);
	} catch (const std::exception &e) {
		std::cerr << "Caught exception\n\twhat(): " << e.what() << std::endl;
		return 1;
	}

	auto sigHandler = [](int sig){
		running = 0;
		server->Stop();
	};
	signal(SIGINT, sigHandler);
	running = 1;
	server->Start();

	while (running && server->Active() && server->Status() >= 0)
		std::this_thread::sleep_for(std::chrono::milliseconds(250)); // nop

	return server->Status() < 0 ? server->Status() * -1 : server->Status();
}

static void ConnectCallback(cee::Connection *c)
{
	std::cout << "Connected: 0x" << std::ios::hex << c << '\n';
}

static void DisconnectCallback(cee::Connection *c)
{
	std::cout << "Disonnected\n";
}

static void RecvCallback(cee::Connection *c, void *data, size_t len)
{
	const char *msg = reinterpret_cast<const char *>(data);
	std::cout << "Recv: " << std::string_view(msg, len) << '\n';

	std::cout << "Echoing\n";
	c->EnqueueMessage<cee::TextMessage>(msg, len);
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
	cee::WSServerInfo serverInfo = {
		.port = 8443,

		.DefaultCallbacks = {
			.ConnectCallback = ConnectCallback,
			.DisconnectCallback = DisconnectCallback,
			.RecvCallback = RecvCallback,
			.SendCallback = SendCallback,
			.ErrorCallback = ErrorCallback
		}
	};

	ParseCommandLine(argc, argv, serverInfo);

	if (serverInfo.address.empty()) {
		std::cerr << "Error: No address provided" << std::endl;
		return 1;
	}

	if (!serverInfo.ssl_certificate.empty())
		std::cout << "Using SSL certificate: " << serverInfo.ssl_certificate << '\n';
	if (!serverInfo.ssl_certificate.empty())
		std::cout << "Using SSL private key: " << serverInfo.ssl_private_key << '\n';
	if (!serverInfo.policy.empty())
		std::cout << "Using policy: " << serverInfo.policy << '\n';
	std::cout << "Using protocol: " << serverInfo.protocol << '\n';

	std::cout << "Listening on " << serverInfo.address;
	if (serverInfo.port != 443 || serverInfo.port != 80)
		std::cout << ':' << serverInfo.port;
	std::cout << std::endl;

	return Run(serverInfo);
}
