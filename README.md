# EXCDS Bridge

If you know what the project is for, the title is probably self explanatory.

This EuroScope plugin is used for connecting the EXCDS program (link coming soon) to EuroScope. This allows the program to execute
commands into EuroScope. You can click a button in EXCDS and see the change in EuroScope right away!

## What it is
The Bridge is written in C++ (language supported by EuroScope) using the EuroScope library. We are also using the
[Socket.IO C++ Client](https://github.com/socketio/socket.io-client-cpp) to communicate between the programs.

The socket.io protocol can be used in almost any programming language which makes it very accessable. This will allow other services
to communicate with the bridge if they wish.

It uses loopback `127.0.0.1` port `7501`. VAATS hosts the Socket.IO server and writes a handshake token to `%APPDATA%\VAATS\excds-bridge.token`. The plugin reads that token and sends it as Socket.IO auth. Plugin version `2.3.0` must match VAATS `2.3.0`.

Unexpected plugin failures are also reported to Sentry project `vaats` when the DLL is built with `SENTRY_DSN`. The plugin does not install a crash handler inside EuroScope. Local failures still go to `%APPDATA%\VAATS\excds-bridge.log`. Release Win32 builds need CMake so `scripts/build-sentry-native.ps1` can compile the static Sentry Native library. The build also applies `patches/socket.io-deferred-ack.patch` so inbound commands can acknowledge after they run on the EuroScope thread.

## Frontend
Probably the most important part of this project is the actual program itself. Once a link is available, it will be put here.

Written by [Liam Shaw (LiamS16)](https://github.com/LiamS16).

## License
The bridge (to be clear, this is not including the actual EXCDS program) is covered under the
`Attribution-ShareAlike 4.0 International (CC BY-SA 4.0)` license 
(details can be found at: https://creativecommons.org/licenses/by-sa/4.0/).

The full license is located in this repository and can be found [here](LICENSE).