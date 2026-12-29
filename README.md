# EXCDS Bridge

EXCDS-Bridge is the EuroScope plugin that connects **VAATS** to EuroScope. VAATS is the Electron ops display in [LiamS16/vaats-releases](https://github.com/LiamS16/vaats-releases). The plugin sends flight plans, radar targets, and controller state to VAATS, and applies strip commands from VAATS back into EuroScope.

## What it is

The Bridge is written in C++ using the EuroScope plugin API and the [Socket.IO C++ Client](https://github.com/socketio/socket.io-client-cpp).

It connects VAATS to EuroScope on loopback `127.0.0.1` port `7501`. VAATS hosts the Socket.IO server and writes a handshake token to `%APPDATA%\VAATS\excds-bridge.token`. The plugin reads that token and sends it as Socket.IO auth together with `protocolVersion` `1.0.0`. Plugin version `2.5.0` must match the VAATS bridge version. The protocol revision is independent of that plugin version.

Command and event names are vendored from iidsv2 `shared/protocol` into [`protocol/`](protocol). `bind_events` and `PLUGIN_VERSION` use [`protocol/BridgeProtocol.h`](protocol/BridgeProtocol.h). After a protocol change, run `pnpm protocol:vendor` in iidsv2, then `scripts/check-protocol.ps1` so the copy matches `protocol.lock`.

Unexpected plugin failures are also reported to Sentry project `vaats` when the DLL is built with `SENTRY_DSN`. Plugin faults write `%APPDATA%\VAATS\excds-bridge.dmp` without replacing EuroScope’s crash handler. Sentry Native crash backend stays off. Local failures still go to `%APPDATA%\VAATS\excds-bridge.log`. Release Win32 builds need CMake so `scripts/build-sentry-native.ps1` can compile the static Sentry Native library. The build also applies `patches/socket.io-deferred-ack.patch` so inbound commands can acknowledge after they run on the EuroScope thread.

## Install

1. Start VAATS first.
2. Install `EXCDS-Bridge.dll` from the VAATS launcher, or extract `EXCDS-Bridge.zip` from the same GitHub release into the EuroScope plugins folder.
3. In EuroScope: **OTHER SET** → **Plug-ins…** → **Load**, then select the DLL.
4. Reload the plugin after a VAATS or plugin update. Close EuroScope if the DLL is locked.

Written by [Liam Shaw (LiamS16)](https://github.com/LiamS16).

## License

The bridge is covered under the
`Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)` license
(details can be found at: https://creativecommons.org/licenses/by-sa/4.0/).

The full license is located in this repository and can be found [here](LICENSE).
