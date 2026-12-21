# IEC104 Server User Guide

## Overview

IEC104 Server is an Oxygen software-channel plugin that exposes selected Oxygen input channels to an IEC 60870-5-104 client over TCP. The plugin runs as a server: it listens for a client connection and sends measured values from Oxygen to that client.

The plugin supports one connected client at a time. It starts listening when Oxygen begins processing and stops when processing is stopped.

## Add and configure the plugin

1. In Oxygen, add the **IEC104 Server** channel from the **Data Output** group.
2. Select the input channels that should be available to the IEC104 client.
3. Configure the plugin properties described below.
4. Start processing in Oxygen.
5. Configure the IEC104 client to connect to the host running Oxygen, using the configured TCP port.
6. When the client connects, start data transfer using the IEC 104 STARTDT procedure. The plugin only sends live data while data transfer is active.

The plugin creates a status output channel named **IEC104 Client Connected 1**, with the instance number changing for additional plugin instances. It reports `Not connected`, `Connected`, or a server error.

## Configuration properties

Property keys use the `iec104_server_oxy.` prefix. The values below are the defaults used when a property is first created.

| Property | Default | Description |
| --- | ---: | --- |
| `iec104_server_oxy.Port` | `2404` | TCP port to listen on. Valid range: 1�65535. Port 2404 is the standard IEC 60870-5-104 port. |
| `iec104_server_oxy.CommonAddress` | `1` | Common address included in transmitted ASDUs. |
| `iec104_server_oxy.MaxValuesPerTelegram` | `16` | Requested maximum values per batch. Valid range: 1�20. Each type 36 ASDU is limited to 16 values; larger batches are sent across consecutive ASDUs. |
| `iec104_server_oxy.MaxTelegramsPerSecond` | `150` | Maximum sending rate for outgoing telegrams. Valid range: 1�500. |
| `iec104_server_oxy.TransmissionMode` | `Cyclic` | Selects `Cyclic` or `Spontaneous` value transmission. |
| `iec104_server_oxy.DefaultDeadband` | `1.0%` | In spontaneous mode, the percentage change required to report a value. Visible in spontaneous mode. |
| `iec104_server_oxy.DefaultCyclicSeconds` | `1.0 s` | Repetition interval for values in cyclic mode. Valid range: 0.05�3600 seconds. Visible in cyclic mode. |
| `iec104_server_oxy.MaxBufferedEvents` | `20000` | Maximum number of events buffered while data transfer is inactive or no client is connected. Valid range: 100�500000. If the limit is reached, the oldest buffered event is discarded. |
| `iec104_server_oxy.PublishedChannels` | Initially the selected input channels | Selects which configured inputs are published. |
| `iec104_server_oxy.ChannelMapCsvPath` | `iec104_channel_map.csv` | Destination for the automatically generated channel mapping CSV file. |

Configuration changes are read while the plugin is running. Changes to the set of published channels clear queued events for the previous selection.

## Transmission modes

### Cyclic

The plugin sends the latest value of each enabled input at the configured cyclic interval. If an input has no valid sample yet or its source is unavailable, the value is sent as `0` with the IEC quality invalid flag set.

### Spontaneous

The plugin sends a value when it changes by at least the configured deadband. The first valid value is reported. The deadband is a percentage relative to the preceding spontaneous value; near zero, a nonzero change is detected using a small numeric tolerance.

## Channel addressing and CSV mapping

The plugin assigns an Information Object Address (IOA) to each input, starting at `1000`. It exports the enabled mappings to the configured CSV file with these columns:

- `Channel`
- `Common Address`
- `IOA`
- `IEC104 Type`
- `Unit`

The exported IEC104 value type is `36 (M_ME_TF_1)`, a measured value with short floating-point value and CP56Time2a time tag. The CSV is updated automatically when its content or destination changes. If no path is specified, the file is written as `iec104_channel_map.csv` relative to the plugin process's working directory.

## Supported IEC 60870-5-104 operations

- TCP server operation on the configured port.
- STARTDT and STOPDT data-transfer control, plus TESTFR responses.
- General interrogation (type 100): the plugin confirms the request, sends a snapshot of enabled values, and terminates the interrogation.
- Measured values with short floating-point value and CP56Time2a time tag (type 36).
- Clock synchronization (type 103): the plugin uses the received time as an offset for timestamps it generates and confirms the request.

## Troubleshooting

### The client cannot connect

- Confirm Oxygen processing is running and the status channel does not show a server error.
- Confirm the client is connecting to the correct host and configured port.
- Check that the port is not already in use by another application.
- Check Windows Firewall and network rules to allow inbound TCP connections on the configured port.

### The client connects but does not receive live values

- Confirm the client has sent STARTDT and data transfer is active.
- Confirm the relevant inputs are enabled in `Published Input Channels`.
- In cyclic mode, check the cyclic interval and wait for the next send interval.
- In spontaneous mode, check the deadband; changes smaller than its threshold are not reported.

### The CSV mapping file is missing

- Check the configured output path and ensure the plugin process can write to its directory.
- A relative path is resolved from the plugin process's working directory, which may not be the same as the project folder.
