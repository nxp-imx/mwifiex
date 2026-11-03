[Link to index page](../index.md)

# Bug fixes/feature enhancements

## Firmware version 18.99.2.p19.15 to 18.99.2.p66.10

Wi-Fi

- Wake-up card timeout is observed when the DUT AP changes the channels during TWT execution.
- The DUT-STA does not stop sending the periodic null frames after executing TWT Teardown.

## Firmware version 18.99.2.p66.10 to 18.99.2.p66.18

Wi-Fi

- The DUT-AP keeps sending RTS to the external device \(in switched off state\) until the age-out timer expires.
- Firmware fatal automatic recovery failed in long run stress testing.
- DUT wakeup interval found unexpected for successive wakeups in TWT session of specific Service period which can be more than 10 minutes.
- In DUTSTA Command 802\_11\_SCAN\_EXT \[0x107\], timeout is seen when performing scan while doing Auto-TX.

Bluetooth

- When A2DP steaming is initiated during an ongoing HFP call, A2DP link loss is observed due to LMP response timeout \(frequency of occurrence 4/5 times\).
- Link instability in presence of multiple Bluetooth links under optimization.
- When Bluetooth Scatternet and eSCO link run for a long time, the DUT may hang.

## Firmware version 18.99.2.p66.18 to 18.99.3.p10.1

Wi-Fi

- STAUT does not follow the configured wake-up duration.
- DUTAP hang observed during youtube stress test within ~20 mins with ch 36 Open Noisy Environment.
- DUTSTA sends deauth due to unspecified reason and observed hang in disconnected state.
- In DUT STA mode, scan command timeout was observed during WPA3-FT PSK rssi-based roaming test on long run.

## Firmware version 18.99.3.p10.1 to 18.99.3.p15.10

Bluetooth

- When two Bluetooth ACL links are connected and HFP call is ongoing in one of these connections, and the DUT starts the scanning process, a disconnection with the second ACL link occurs.

Coexistence

- Audio cuts observed while running the DUT STA coex RVR test.
- Wi-Fi throughput goes 60% down when DUT working as slave role is connected to mobile phone.

LE audio

- In stress testing of 2-CIS, collision of ISO packet and ATT data affects ISO anchor point scheduling.
- DUT is generating BIG sync lost event randomly after some inactivity.
- Second CIS establishment always fails when creating 2 CIS over one ACL with interleaved packing.
- Sometimes the connection timeout for CIS establishment event is observed on the second CIS link while creating all 2 CIS together.

## Firmware version 18.99.3.p15.10 to 18.99.3.p21.10

Wi-Fi

- In the DRCS test, DUT AP sent fewer beacons resulting ext. STA disconnections when the DUT-STA is already performing a scan operation.

- In the DRCS test, the DUT AP sent fewer beacons resulting ext. STA disconnections when the DUT-STA is already performing a scan operation.

- In the DRCS test, connection failures are seen when a mobile tries to associate with DUT AP and DUT-STA tries to connect with an ext AP using the wrong password.

- During TX power and regulatory test, kernel warning observed when `tx-power` values are not the same for 20 MHz, 40 MHz, and 80 MHz bonded channels.


Coexistence

- Audio cuts observed while running the DUT STA coex. RVR test

## Firmware version 18.99.3.p21.10 to 18.99.3.p23.6

Wi-Fi

- Observed the DUT platform reboot issue when the external client connected to the DUT-AP is streaming, and in parallel the DUT-STA is scanning.

Coexistence

- Wi-Fi throughput numbers degraded by 35% when LE audio stream 1-BIS is running in the background.

## Firmware version 18.99.3.p23.6 to 18.99.3.p25.7

Wi-Fi

- Firmware auto recovery failures occur during long run stress test in DUT-AP mode.
- firmware command timeout error \[0x107\] observed during long-term stress testing of legacy roaming.
- TX timeout error was observed during long-term stress testing of legacy roaming.
- Firmware crash observed in the long run test when AP is enabled and STA is connected to an external AP.

Bluetooth

- DUT hang observed randomly while connected with the peer device on Bluetooth/Bluetooth LE link for a long time duration.
- When 251 bytes of data set as extended advertisement data, over the air data length is set as 242 bytes.

Coexistence

- DUT fails to start the mobile hotspot when Bluetooth and OpenThread traffic is ongoing.

## Firmware version 18.99.3.p25.7 to 18.99.3.p25.10

**Wi-Fi**
- In the DUT AP mode, DHCP timeout observed on the external STA when switching security from one enterprise to another enterprise.
- In automatic firmware recovery, random kernal crash observed during stress test.
- One of the pattern for ETSI Type 3 ETSI pulses has detection rate of 0% during the CAC period on specific setup

**Bluetooth**
- The firmware fails to assign connection handles during BIG (Broadcast Isochronous Group) creation.

## Firmware version 18.99.3.p25.10 to 18.99.3.p26.7

**Wi-Fi**
- Addressed an inconsistency in background scan reporting where RSSI values were occasionally misreported as above threshold despite actual signal strength being lower
- Addressed malfunction in offloading support for ARP, ICMP ping, and IPv6 Neighbor Solicitation.

**Bluetooth**
- Fixed the issue where the DUT did not respond to the LL_FEATURE_REQ command.
- Fixed a delay in the first eSCO connection caused by the controller not transmitting max_slot and max_slot_req over the air.
- Fixed an issue where no Disconnection Complete event was received for eSCO from the controller, causing the controller to enter a hang state.

**Wi-Fi and Bluetooth coexistence**
- Wi-Fi command timeout is seen when there is A2DP streaming from phone.

## Firmware version 18.99.3.p26.7 to 18.99.3.p26.10

**Wi-Fi**
- FW crash is observed during RFTM TX.
- False radar detections (2/10) observed during full-buffer UDP Tx traffic in JP W53 region under HE80 mode.
- Firmware dump triggered when RF test mode configurations are applied

## Firmware version 18.99.3.p26.10 to 18.99.3.p26.11

**Wi-Fi**
- False secondary GI detection and throughput drop observed when duplicate RTS feature is enabled.
- uAP and STA fail to perform ranging in associated mode under FTM.
- Added validations for bandwidth configurations to avoid user errors in FTM Request.

**Bluetooth**
- Fixed issue where ISCAN/PSCAN re-enable was ineffective due to immediate disable after connection.

## Firmware version 18.99.3.p26.11 to 18.99.3.p27.6

**Wi-Fi**
- Fixed driver crash occurring during system suspend multiple test iterations in a cycle.
- Resolved an issue where the driver entered an infinite loop during WLAN firmware download, preventing the module from booting successfully.
- Fixed issue where the DUT remained stuck transmitting HE data frames using 802.11ax modulation and failed to fallback during long-range testing scenarios.
- Fixed scan timeout and device hang issue during active scanning operations.

**Bluetooth**
- No Command Complete event received from the controller for the LE Read Remote Transmit Power Level command
- LE Enhanced Read Transmit Power Level and LE Read Remote Transmit Power Level commands return status 0x11 (Unsupported Feature or Parameter Value).
- First eSCO link is delayed due to missing max_slot and max_slot_req transmissions from the controller over the air.
- No Disconnection Complete event received for eSCO from the controller, followed by the controller entering a hang state.
- No uplink audio is heard during the call.
- Unexpected power output observed during firmware reload and active scan disable operations.
Command credit is lost for the Create Connection command.
- Max Tx power value is not updated via the HCI_CMD_UPDATE_TX_MAX_PWR_LVL command during RF testing.
Crash occurs during execution of Bluetooth Classic TX/RX test.
- BLE link disconnects with a Connection Timeout error following the Data Length Update procedure.

## Firmware version 18.99.3.p27.6 to 18.99.8.p3
 
**Wi-Fi**
- Fixed kernel warning during netdevice unregistration for VLAN interfaces by adding proper mutex locking
- Fixed kernel crash in EasyMesh agent during bridge interface DHCP operations
- Fixed spectrum mask failure after channel switch from 36 to 100 (5GHz) when using rgpower.bin
- Resolved random scan command timeout issues with specific access points
- Improved power save mode handling to resolve ping latency and throughput degradation with legacy Wi-Fi 4 access points
- Fixed driver crash (woal_sdiommc_work) during WoWLAN suspend/resume testing
- Resolved firmware crash when establishing two CIS (Connected Isochronous Stream) connections
- Fixed ping packet loss in power save mode when connected to MBSSID (Multiple BSSID) access points
 
**Bluetooth**
- Resolved intermittent scan command timeouts observed during operation.
- Fixed an issue where the maximum TX power value was not updated when using the HCI_CMD_UPDATE_TX_MAX_PWR_LVL command during RF testing.
- Resolved a problem in which the DUT failed to provide a response to remote‑initiated data length request procedures.
- Resolved a problem in which BLE connections were terminated with a connection‑timeout event following the data length update sequence
- Resolved a problem in which the DUT did not acknowledge LE packets from the Central device, resulting in a connection‑timeout event.

## Firmware version 18.99.8.p3 to 18.99.8.p52
 
**Wi-Fi**
- Fixed STA setting wrong primary channel when external AP has incorrect secondary channel offset field.
- Fixed WPA3 STA datapath ping stuck until next reassociation; fixed DUT TX throughput dropping to 0 or getting stuck in pre-sleep state under stress.
- Fixed self-managed regulatory table not being generated in latest firmware release.
- Fixed CW Tone (Labtool CMD18) not working in ePA configuration.
- Fixed scan results taking more than 5 seconds to appear in AP+STA mode.
- Fixed 5GHz TCP TX throughput regression under good RSSI conditions.
- Fixed host not waking up on AP disconnect during host sleep, while driver incorrectly reports STA as connected.
- Added protection to prevent buffer double-free issues in SDIO driver.
- Implemented SDIO pad pull-up/pull-down configuration control to prevent back-feeding during partial I/O mode.
- Removed ADS timer and IEEE PS timer stop/resume procedure during DPD; fixed firmware crash during random stress test.
- Fixed RSSI_INFO (0xa4) command timeout when DUT is left idle for extended periods in AP+STA mode.
- Implemented WAR for S-MPDU no ACK issue.
- Fixed CLPC unable to be disabled via external calibration file.

**Bluetooth**
- Fixed DUT stopping polling to remote device and missing Disconnection Complete event during active call scenario.
- Fixed HCI_LE_Enable_Encryption failing with "Command Disallowed" error during BLE pairing stress test.
- Added mechanism to detect BT slave link FST on odd-numbered offset; fixed first LE link impacted during second LE link connect/disconnect.
- Fixed BLE link instability and increased latency when 10 BLE links are connected with short connection intervals (30–50ms).
- Fixed BTC ACL link disconnection due to CCM counter not being incremented during encryption; applied Coverity fixes for FC Bluetooth.
- Fixed firmware crash after host enables Battery Level CCCD during long-duration test.
- Fixed incorrect output for "Read Transmit Power Level" and "Read Enhanced Transmit Power Level" HCI commands.
- Fixed abnormal CIU_GPIO interrupt triggered after first sleep-to-wakeup transition; removed unused GPIO sleep/wakeup functions.
- Fixed disconnection due CCM counter not incremented.
- Fixed firmware crash observed after eSCO connection complete event.
- Fixed DUT hang while sending Read Remote Feature Request command in loop during pairing.
- Fixed DUT initiating LMP detach with response timeout even after receiving valid responses from remote.
- Fixed audio breaks in A2DP bridge mode during active call scenario.
- Fixed heavy AAC A2DP audio glitching and instability caused by enabling HID profile concurrently.
- Fixed controller not responding or responding with significant delay to Inquiry Cancel HCI command.
- Fixed A2DP bridge audio cuts not recovering when BT inquiry is triggered during streaming.
- Added mechanism to detect BT slave link FST on odd-numbered offset; fixed first LE link impacted during second LE link connect/disconnect.
- Fixed DUT failing to enter deep sleep after sleep command; cleared SSP RXD prior to enabling APU interrupt; added watchdog in DSM manager.
- Fixed link loss due to DUT not responding to Sniff request from remote in dual HFP scenario.
- Firmware hang occurring when BLE connection timeout (0x08) is observed.

## Firmware version 18.99.8.p52 to 18.99.8.p136
 
**Wi-Fi**
- Fixed 802.11mc FTM ranging negotiation and measurement failures seen with Aruba and Google access points across various channels.
- Fixed incorrect QoS Control field handling during IEEE 802.11 data-frame injection, ensuring injected frames carry the correct QoS information.
- Fixed SDIO-UART combo firmware load failure seen with FSDKs releases.
- Fixed a firmware crash triggered when entering RF Test Mode; the device now enters and runs RF Test Mode without crashing.
- Fixed ECSA (0xE4) firmware crash dumps reported from field devices; extended channel switch announcements are now handled without crashing.
- Fixed a use-after-free crash in the Wi-Fi receive path where throughput accounting ran after the network stack had already freed the packet buffer.
- Fixed 2.4 GHz receive rate dropping to legacy 11 Mbps so HT and HE capabilities stay consistent.
- Fixed mlanutl cfginfo showing incorrect 5 GHz power-table values.
- Documented the meaning of each dev_cap_mask bit (Bit0–Bit15) in the driver README.
- Fixed the firmware dump file growing without limit across reboots.
- Added support for RTT ranging with multiple APs in one request.
- Fixed command timeouts during Wi-Fi streaming even when an invalid receive length occurs on the command port.
- Fixed the self-managed regulatory table not regenerating after radio re-insert by avoiding overwriting channel information that already comes from OTP.
- Fixed antenna diversity failure caused by incorrect calibration-data parsing.

**Bluetooth**
- Fixed missing HCI Synchronous Connection Complete event when handling an eSCO connection request.
- Fixed BLE frontend-loss setting not taking effect in 0.5 dB steps.
- Enabled flow control and loopback mode for SCO-over-HCI, allowing correct SCO audio transport and validation over the HCI interface.
- Fixed two LE connections to different devices being established using the same connection handle.
- Fixed a Bluetooth power-off failure; BT now shuts down cleanly and reliably without getting stuck during power-off.


**Parent page:** [IW611/IW612 SDIO-UART)](../topics/sd-uart_iw612.md)