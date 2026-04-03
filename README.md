# QtTcpPlotStreamer

Qt Widgets desktop app (C++/Qt) that demonstrates **real-time TCP streaming** of numerical data from a **Transmitter** to a **Receiver**, with live plotting via **QCustomPlot**.

You can run it as:

- **One app showing both sides** (handy for demos)
- **Two separate windows/processes** (feels like two computers talking)

## Features

- **TCP networking**: `QTcpServer` (TX) + `QTcpSocket` (RX)
- **Two protocol modes**:
  - **Framed double (recommended)**: size-prefixed payload to safely handle TCP fragmentation/batching
  - **Raw double stream**: 8 bytes per sample (no framing)
- **Live plot**: scrolling time window (configurable) and auto Y-scale
- **Multi-client TX**: transmitter streams to multiple connected receivers
- **CSV logging**: receiver can log `t_seconds,value` to a `.csv`

## Project layout

- `main.cpp` — parses `--role=tx|rx|both`
- `mainwindow.*` — single window host; can show TX only, RX only, or Both
- `transmitter.*` — TCP server, generator, send timer, multi-client streaming
- `receiver.*` — TCP client, stream parser, QCustomPlot, CSV logging
- `qcustomplot.h/.cpp` — vendored QCustomPlot sources

## Requirements

- **Qt 6** (preferred) or **Qt 5.15+**
- C++17 compiler (AppleClang works)
- If building in terminal: **CMake**

## Build (Qt Creator) — easiest on macOS

- Open this folder as a CMake project.
- Configure with your installed Qt (Qt6 recommended; Qt5 supported).
- Build & run.

## Build (Terminal)

```bash
cd ~/Documents/QtTcpPlotStreamer
cmake -S . -B build
cmake --build build -j
```

## Run

### Run as a single window (Both)

```bash
./build/QtTcpPlotStreamer
```

This shows TX (left) and RX (right). It also has buttons to launch separate windows.

### Run as two separate “systems” (two processes)

In two terminals:

```bash
./build/QtTcpPlotStreamer --role=tx
```

```bash
./build/QtTcpPlotStreamer --role=rx
```

### Demo steps (loopback)

- Click **Start** on the Transmitter (defaults to port `45454`, rate `20 Hz`).
- Click **Connect** on the Receiver (defaults to `127.0.0.1:45454`).
- The graph scrolls the last ~10 seconds and auto-scales on Y.

## Important: match protocol modes

Transmitter **Mode** and Receiver **Mode** must match:

- TX “Framed double (size-prefixed)” ↔ RX “Framed double (size-prefixed)”
- TX “Raw double stream (8 bytes/sample)” ↔ RX “Raw double stream (8 bytes/sample)”

If you’re not sure, use **Framed** (it’s robust).

## CSV logging

On the Receiver side:

- Click **Start CSV log…** and choose a file
- It writes: `t_seconds,value`
- Click **Stop CSV log** to close the file cleanly

## Troubleshooting

- **CMake not found**: install it with `brew install cmake`
- **Can’t connect**:
  - Ensure TX is **Start**’ed and listening on the same port RX uses
  - Check RX IP is correct (`127.0.0.1` for same machine)
- **No plot movement**:
  - Ensure RX is connected and both sides use the same **Mode**

## License

This project is released under the [MIT License](LICENSE).

```
MIT License

Copyright (c) 2026 Akshit Bhalla

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```


