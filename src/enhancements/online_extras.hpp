#pragma once
// Online additions around the game's own online modes (not in the original game), over the
// shared network platform (PcNetworkPlatform: every port with online play), on a worker thread:
//  - upnp=1                  ports 41455..41457 (TCP and UDP) forwarded on the router while the
//                            game is online (UPnP IGD: SSDP discovery, SOAP AddPortMapping), so a
//                            player behind NAT can host; removed again when off or at exit.
//  - server_notifications=1  the online_server's game list (http://<server>/servers.json, every
//                            30 s): "<name> started hosting a lobby!" when one appears.
//  - online_chat=0           the online_server's chat room (ws://<server>/ws): messages shown a
//                            few seconds over the game, sent from the chat box (online screens).
// Only while online_server is set and the player is signed in.
#include "enhancements/config.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace outrun::platform { struct PcNetworkPlatform; }
namespace outrun::enhancements {
struct OnlineLine { std::string text; std::uint32_t colour{}; double age{}; };   // age: seconds since it came
// The pad's presses (new this frame) for the chat box; `toggle` opens and closes it (L).
struct OnlineChatPad { bool toggle{},up{},down{},left{},right{},type{},erase{},send{}; };
#if OR2_ENHANCEMENTS
bool online_upnp();
bool server_notifications();
bool online_chat();
// Once a frame (the network tick): starts the worker on the first signed-in frame with an online
// server, and hands it the server and the player's online name.
void online_extras_tick(const platform::PcNetworkPlatform&,const std::string& server,const std::string& user_name,bool signed_in);
// Once a frame (the host's input): L or the Y key opens / closes the chat box in the online screens (online_chat
// on); while it is open it takes the pad (D-pad over the on-screen keyboard, A types, B erases,
// Start sends) and the PC keyboard (dik: the 256 DirectInput key states, or null) and returns true:
// the game gets no input this frame.
bool online_chat_input(bool online_screen,const OnlineChatPad&,const std::uint8_t* dik);
bool online_chat_box_open();
// The rows to draw over the game now, oldest first: messages and notices younger than a few
// seconds, or while the chat box is open the recent messages, the draft and the keyboard.
std::vector<OnlineLine> online_extras_panel();
// A chat message from this player (ignored while the chat is off or not connected).
void online_chat_send(const std::string& text);
// The worker's state for the status line of the menu rows: UPnP ("forwarded", "no router",
// "off"), the number of reachable hosted lobbies (-1 not known yet), the chat connection.
std::string online_upnp_status();
int online_lobby_count();
bool online_chat_connected();
// At exit: the port forwards removed (waits for the worker, a few seconds at most).
void online_extras_shutdown();
#else
inline bool online_upnp(){return false;}
inline bool server_notifications(){return false;}
inline bool online_chat(){return false;}
inline void online_extras_tick(const platform::PcNetworkPlatform&,const std::string&,const std::string&,bool){}
inline bool online_chat_input(bool,const OnlineChatPad&,const std::uint8_t*){return false;}
inline bool online_chat_box_open(){return false;}
inline std::vector<OnlineLine> online_extras_panel(){return {};}
inline void online_chat_send(const std::string&){}
inline std::string online_upnp_status(){return "off";}
inline int online_lobby_count(){return -1;}
inline bool online_chat_connected(){return false;}
inline void online_extras_shutdown(){}
#endif
// Exposed for the unit test (pure functions, no network).
namespace online_detail {
std::string json_escape(const std::string&);
// Flat lookups in a JSON text: the string / bool member `key` of the top-level object, or of each
// object of the top-level array member `array` (empty when missing).
std::vector<std::string> json_array_strings(const std::string& json,const std::string& array,const std::string& key);
std::vector<bool> json_array_bools(const std::string& json,const std::string& array,const std::string& key);
std::string json_string(const std::string& json,const std::string& key);
std::string base64(const std::uint8_t* data,std::size_t size);
std::string http_dechunk(const std::string& body);
// The <controlURL> of the first WANIPConnection / WANPPPConnection service of an IGD description,
// made absolute against base ("http://host:port"), and the service type found.
bool upnp_control_url(const std::string& xml,const std::string& base,std::string& url,std::string& service);
// The LOCATION header of an SSDP answer.
std::string ssdp_location(const std::string& answer);
}
}
