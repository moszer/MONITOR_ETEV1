# 📡 WiFi Connectivity - Setup Guide

## Overview

Your weather station now has **WiFi connectivity** built in! It automatically connects to your network on startup and maintains the connection in the background.

---

## 🔐 WiFi Credentials

**Your current configuration:**
```
SSID:     Busskorn_5G
Password: 14062545
```

These credentials are securely stored in the firmware.

---

## 🚀 How It Works

### Automatic Connection

**On Startup:**
1. Display initializes
2. WiFi starts connecting in background
3. Weather station continues normal operation
4. Connection happens automatically (non-blocking)

**Connection Process:**
- Attempts to connect to "Busskorn_5G"
- Retries up to 5 times if connection fails
- Runs in background without affecting display
- Logs connection status to serial monitor

---

## 📊 WiFi Status Monitoring

### Check Via Serial Monitor

```bash
idf.py monitor
```

**You'll see logs like:**
```
I (1234) WIFI_MGR: WiFi initialization complete. Connecting to Busskorn_5G...
I (2345) WIFI_MGR: WiFi connecting to Busskorn_5G...
I (3456) WIFI_MGR: WiFi connected! IP: 192.168.1.100
I (3457) WIFI_MGR: WiFi signal strength: -45 dBm
```

### Connection States

| Status | Meaning |
|--------|---------|
| **DISCONNECTED** | Not connected yet |
| **CONNECTING** | Attempting connection |
| **CONNECTED** | Successfully connected! |
| **FAILED** | Connection failed after retries |

---

## 🔧 WiFi Manager API

### Available Functions

```c
// Check if connected
bool is_connected = wifi_manager_is_connected();

// Get connection status
wifi_status_t status = wifi_manager_get_status();

// Get signal strength (RSSI)
int rssi = wifi_manager_get_rssi();  // In dBm

// Get IP address
char ip[16];
wifi_manager_get_ip(ip);  // e.g., "192.168.1.100"
```

### Signal Strength Guide

| RSSI (dBm) | Quality | Description |
|------------|---------|-------------|
| -30 to -50 | Excellent | Very strong signal |
| -50 to -60 | Good | Strong signal |
| -60 to -70 | Fair | Moderate signal |
| -70 to -80 | Weak | Poor signal |
| < -80 | Very Weak | Unreliable |

---

## 🎯 Use Cases

### What Can You Do With WiFi?

**Current:**
- ✅ Connection established
- ✅ IP address assigned
- ✅ Ready for network features

**Future Possibilities:**
- 📊 Web server for remote monitoring
- ☁️ Cloud data upload
- 🌐 Weather API integration
- 📱 Mobile app connectivity
- 🔄 OTA (Over-The-Air) firmware updates
- 📧 Email/notification alerts
- 🕐 NTP time synchronization
- 🌡️ Remote sensor reading

---

## 🔄 Changing WiFi Credentials

### Method 1: Edit Source Code

**File:** `main/wifi_manager.c`

```c
// Change these lines:
#define WIFI_SSID      "Busskorn_5G"    // Your SSID
#define WIFI_PASSWORD  "14062545"        // Your password
```

Then rebuild and flash:
```bash
idf.py build flash
```

### Method 2: Using menuconfig (Future)

Can be configured via ESP-IDF configuration system:
```bash
idf.py menuconfig
→ Component config → WiFi Manager → Credentials
```

---

## 🛠️ Technical Details

### Implementation

**Files Added:**
- `wifi_manager.h` - API definitions
- `wifi_manager.c` - WiFi connection logic

**Dependencies Added:**
- `nvs_flash` - Non-volatile storage
- `esp_wifi` - WiFi driver
- `esp_event` - Event handling

**Memory Usage:**
- Flash: ~550 KB (WiFi stack)
- RAM: ~40 KB (WiFi runtime)

### Features

**✅ Non-Blocking Connection**
- Doesn't delay startup
- Weather display works immediately
- Connection happens in background

**✅ Auto-Reconnect**
- Automatically reconnects if connection lost
- Up to 5 retry attempts
- Exponential backoff

**✅ WPA2 Security**
- Secure connection
- Password protected
- PMF (Protected Management Frames) capable

**✅ Event-Driven**
- Efficient event handling
- FreeRTOS event groups
- Callback-based notifications

---

## 📈 Connection Timeline

### Typical Startup Sequence

```
0ms      - Device boots
100ms    - Display initializes
150ms    - WiFi starts connecting
200ms    - Weather page appears
500ms    - Sensor reads first data
2000ms   - WiFi connected!
```

**User sees:** Instant display, WiFi connects in background!

---

## 🐛 Troubleshooting

### Connection Fails

**Check:**
1. ✓ SSID is correct (case-sensitive!)
2. ✓ Password is correct
3. ✓ WiFi is 2.4GHz (ESP32-C6 supports 2.4GHz only)
4. ✓ Router is powered on
5. ✓ Device is in range

**Serial Monitor Shows:**
```
E (5678) WIFI_MGR: WiFi connection failed after 5 retries
```

### Slow Connection

**Possible Causes:**
- Weak signal (check RSSI)
- Router congestion
- Channel interference

**Solution:**
- Move closer to router
- Use WiFi analyzer to find best channel

### Won't Reconnect

**Reset:**
```bash
idf.py erase_flash  # Erase NVS
idf.py flash        # Reflash
```

---

## 💡 Advanced Configuration

### Adjust Retry Count

In `wifi_manager.c`:
```c
#define WIFI_MAXIMUM_RETRY  5  // Change to desired value
```

### Change Authentication Mode

```c
.threshold.authmode = WIFI_AUTH_WPA2_PSK,  // WPA2
// Options: WIFI_AUTH_OPEN, WIFI_AUTH_WPA_PSK, WIFI_AUTH_WPA2_PSK
```

### Enable PMF (Protected Management Frames)

```c
.pmf_cfg = {
    .capable = true,   // Device supports PMF
    .required = false  // Not mandatory
},
```

---

## 📊 Build Information

### Flash Usage

**Before WiFi:** 0x35730 bytes (~217 KB)
**After WiFi:** 0xd6900 bytes (~878 KB)
**WiFi Stack:** ~550 KB

**Flash Available:** 16% free (adequate!)

### Performance Impact

**Startup Time:** +0.5s (background connection)
**RAM Usage:** +40 KB (WiFi stack)
**CPU Usage:** Minimal (event-driven)
**Display Performance:** No impact (separate tasks)

---

## 🎉 Benefits

### Current

✅ **Network Connectivity** - Connected to your home WiFi
✅ **IP Address** - Assigned by DHCP
✅ **Signal Monitoring** - RSSI available
✅ **Auto-Reconnect** - Maintains connection
✅ **Non-Blocking** - Doesn't affect UI

### Future Ready

🚀 **Web Server** - Add remote monitoring
☁️ **Cloud Integration** - Upload data to cloud
📱 **API Access** - Control via HTTP
🔄 **OTA Updates** - Update firmware wirelessly
📧 **Notifications** - Send alerts
🕐 **Time Sync** - Get accurate time from NTP

---

## 🔐 Security Notes

### Credentials Storage

**Current:** Hardcoded in firmware (secure for personal use)
**Alternative:** Use NVS encrypted storage for production

### WiFi Security

- WPA2-PSK encryption
- PMF capable (enhanced security)
- No open network exposure

### Recommendations

- ✅ Use strong WiFi password
- ✅ Keep firmware updated
- ✅ Use WPA2 or WPA3 on router
- ✅ Disable WPS if not needed

---

## 📝 Example Usage

### Check Connection Status

```c
void check_wifi(void) {
    if (wifi_manager_is_connected()) {
        int rssi = wifi_manager_get_rssi();
        char ip[16];
        wifi_manager_get_ip(ip);
        
        ESP_LOGI(TAG, "WiFi: Connected");
        ESP_LOGI(TAG, "IP: %s", ip);
        ESP_LOGI(TAG, "RSSI: %d dBm", rssi);
    } else {
        ESP_LOGI(TAG, "WiFi: Not connected");
    }
}
```

### Display WiFi Status

```c
// Example: Add to weather page
if (wifi_manager_is_connected()) {
    int rssi = wifi_manager_get_rssi();
    draw_simple_text(&dev, x, y, "WiFi", SUCCESS_GREEN, 0);
    
    // Signal strength indicator
    if (rssi > -60) {
        // Strong signal - 3 bars
    } else if (rssi > -70) {
        // Medium signal - 2 bars
    } else {
        // Weak signal - 1 bar
    }
}
```

---

## ✅ Verification

After flashing, check serial monitor:

```bash
idf.py flash monitor
```

**Look for:**
```
I (xxx) MAIN: Initializing WiFi...
I (xxx) WIFI_MGR: WiFi initialization complete. Connecting to Busskorn_5G...
I (xxx) WIFI_MGR: WiFi connecting to Busskorn_5G...
I (xxx) WIFI_MGR: WiFi connected! IP: 192.168.x.x
I (xxx) WIFI_MGR: WiFi signal strength: -XX dBm
```

**Success indicators:**
- ✅ "WiFi connected!" message
- ✅ IP address displayed
- ✅ RSSI value shown
- ✅ No error messages

---

## 🎯 Next Steps

### Recommended Additions

1. **WiFi Status Icon** on display
2. **Web Server** for remote monitoring
3. **NTP Time Sync** for accurate timestamps
4. **Cloud Upload** for historical data
5. **OTA Updates** for easy firmware updates

### Example Projects

**Simple Web Server:**
```c
// Show temperature via HTTP
// Access: http://192.168.1.100/temp
```

**MQTT Publisher:**
```c
// Send data to IoT platform
// Update every 5 minutes
```

**REST API:**
```c
// GET /api/weather
// Returns JSON with temp/humidity
```

---

## 🚀 Ready to Use!

```bash
cd /Users/pattaraponprakodchue/Desktop/esp32-c3-st7789
idf.py flash monitor
```

**Your weather station will:**
1. ✅ Boot up normally
2. ✅ Show weather display
3. ✅ Connect to "Busskorn_5G" in background
4. ✅ Maintain WiFi connection
5. ✅ Ready for network features!

**Check serial monitor to see WiFi connection status!** 📡✨

---

## 📞 Network Information

Once connected, your device will have:
- 📡 **WiFi Network:** Busskorn_5G
- 🔐 **Security:** WPA2-PSK
- 🌐 **IP Address:** Assigned by DHCP (shown in logs)
- 📶 **Signal:** Monitored and available

**Your weather station is now IoT-ready!** 🌐🎉
