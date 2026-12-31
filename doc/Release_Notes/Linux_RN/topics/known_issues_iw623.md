[Link to index page](../index.md)

# Known issues

**Wi-Fi**
- Interop issues seen with iPhone 18 Pro and iPhone 17 when uAP performs ECSA to new channel from 6GHz to 5GHz band and vice versa
- False radar detected under UDP Tx traffic in HE40 CH60 JP W53 Type6.
- uap0 TX path stops transmitting after high-rate UDP overload and AP restart on DFS channel 52, causing ping/ARP failures with the associated STA.
- Known issue with open source wpa_supplicant v2.11- AP fails to start on new DFS channel after Radar Detection.
- Dynamic Bandwith operation is being optimized
- Channel avoidance operation for LTE Coex is being optimized further

**Bluetooth/BLE**
- During LE CIS+HFP, Observed HFP Connection drop during HFP + 2-CIS, when 01 EarBud moved OOR & again back to range followed by re-connection & resuming audio stream
- During LE CIS + PBAP + Classic HID, Observed minor audio glitches on CIS SNK while HID & PBAP data is ongoing
- During LE CIS+HFP, CIS sink fails to reconnect to the DUT, when turned OFF/ON particular earbud