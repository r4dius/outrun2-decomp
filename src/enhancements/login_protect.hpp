#pragma once
// Port enhancement (protect_login_data, enhancements/tweaks.hpp): the online accounts the game
// remembers in the common save. After a successful login 438AF0's request copies the account
// name into 7C205C + i * 0x10 and the password into 7C20DC + i * 8 (eight accounts), and 4164D0
// writes them to common.dat in plain text. With the option on, the eight password fields are
// stored encrypted with a per-device key; the names, the file size and the rest of the save are
// unchanged. A side file common.dat.login carries the nonce and the check value; without it the
// file reads as the original plain save. A save from another device (or a damaged side file)
// loads with blank passwords: the player types theirs again.
#include "enhancements/config.hpp"
#include "platform/frontend_profiles.hpp"
#include <array>
#include <cstdint>
#include <string>
namespace outrun::platform {
constexpr std::size_t CommonAccountNames=0x10864u,CommonAccountPasswords=0x108e4u,CommonAccountPasswordBytes=0x40u;
using PcCommonSave=std::array<std::uint8_t,PcCommonSaveBytes>;
// Before common.dat is written: with protect on, encrypts the passwords of `file` (the bytes about
// to be written) and writes the side file (dir/common.dat.login); off, removes the side file so
// the plain save reads as the original. False when the side file could not be written (the
// passwords are then left plain).
bool login_protect_before_write(PcCommonSave& file,const std::string& dir,bool protect);
// After common.dat is read: decrypts the passwords when the side file is present and matches
// this device, blanks them when it does not; a save without side file is used as it is.
void login_protect_after_read(PcCommonSave& common,const std::string& dir);
// A device identity mixed into the key (Linux: /etc/machine-id by default; a port may supply
// its console's serial). Windows protects the key file with DPAPI instead.
void login_protect_set_device_id(const std::string& id);
// The protect_login_data option (read at boot; on by default).
void login_protect_set_enabled(bool on);
bool login_protect_enabled();
#if !OR2_ENHANCEMENTS
// The original game: the login stays as the save holds it.
inline bool login_protect_before_write(PcCommonSave&,const std::string&,bool){return true;}
inline void login_protect_after_read(PcCommonSave&,const std::string&){}
inline void login_protect_set_device_id(const std::string&){}
inline void login_protect_set_enabled(bool){}
inline bool login_protect_enabled(){return false;}
#endif
}
