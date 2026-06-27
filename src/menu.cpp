#include "menu.hpp"
#include "deck-server.hpp"
#include "config.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

#include <string>
#include <thread>
#include <cstdlib>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#else
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#endif

namespace deck {

std::string lan_ip()
{
#if defined(_WIN32)
	// Minimal Windows path: ask the OS for a preferred outbound address.
	return "127.0.0.1"; // TODO: GetAdaptersAddresses if needed on Windows.
#else
	struct ifaddrs *ifaddr = nullptr;
	if (getifaddrs(&ifaddr) == -1)
		return "127.0.0.1";

	std::string best = "127.0.0.1";
	for (auto *ifa = ifaddr; ifa; ifa = ifa->ifa_next) {
		if (!ifa->ifa_addr ||
		    ifa->ifa_addr->sa_family != AF_INET ||
		    (ifa->ifa_flags & IFF_LOOPBACK))
			continue;

		char buf[INET_ADDRSTRLEN] = {0};
		auto *sa = reinterpret_cast<struct sockaddr_in *>(ifa->ifa_addr);
		inet_ntop(AF_INET, &sa->sin_addr, buf, sizeof(buf));
		std::string ip = buf;
		if (ip.rfind("169.254", 0) == 0) // link-local, skip
			continue;

		best = ip;
		// Prefer typical home-network ranges and stop early.
		if (ip.rfind("192.168", 0) == 0 || ip.rfind("10.", 0) == 0)
			break;
	}
	freeifaddrs(ifaddr);
	return best;
#endif
}

// Open a file path or URL with the OS default handler (detached).
static void os_open(const std::string &target)
{
#if defined(__APPLE__)
	std::string cmd = "open \"" + target + "\"";
#elif defined(_WIN32)
	std::string cmd = "start \"\" \"" + target + "\"";
#else
	std::string cmd = "xdg-open \"" + target + "\"";
#endif
	std::thread([cmd] { std::system(cmd.c_str()); }).detach();
}

static std::string deck_url()
{
	return "http://" + lan_ip() + ":" + std::to_string(kPort);
}

void menu_register()
{
	// Tools ▸ "OBS Deck: Open on phone": opens the deck at the LAN URL so
	// the page shows the exact address (and you can read/scan it off-screen).
	obs_frontend_add_tools_menu_item(
		"OBS Deck: Open on phone",
		[](void *) {
			std::string url = deck_url();
			blog(LOG_INFO, "[obs-deck] phone URL: %s", url.c_str());
			os_open(url);
		},
		nullptr);

	// Tools ▸ "OBS Deck: Configure": opens the visual button editor.
	obs_frontend_add_tools_menu_item(
		"OBS Deck: Configure",
		[](void *) {
			std::string url = deck_url() + "/editor.html";
			blog(LOG_INFO, "[obs-deck] editor URL: %s", url.c_str());
			os_open(url);
		},
		nullptr);
}

} // namespace deck
