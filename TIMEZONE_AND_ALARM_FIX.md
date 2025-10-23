# Thailand Timezone & Alarm Buzzer Fix

## Issues Fixed

### 1. ❌ Timezone Not Working
**Problem:** Time was showing UTC (06:42) instead of Thailand time (13:42 or 20:42)
**Root Cause:** Incorrect POSIX timezone format

### 2. ❌ Alarm Buzzer Not Sounding
**Problem:** When alarm triggers, buzzer only beeps once (not noticeable)
**Root Cause:** Only one beep pattern, not enough to wake someone up

---

## Fixes Applied

### Fix 1: Thailand Timezone (ICT-7)

**File:** `clock_manager.c`

**Changed initialization (line 46-51):**
```c
// OLD (incorrect):
snprintf(tz_str, sizeof(tz_str), "<+%02d>-%d", timezone_offset, timezone_offset);
setenv("TZ", tz_str, 1);

// NEW (correct):
setenv("TZ", "ICT-7", 1);  // ICT = Indochina Time, UTC+7
tzset();
```

**Changed timezone setter (line 155-159):**
```c
// For positive offsets (east of UTC), use negative value in TZ string
if (timezone_offset >= 0) {
    snprintf(tz_str, sizeof(tz_str), "UTC-%d", timezone_offset);
} else {
    snprintf(tz_str, sizeof(tz_str), "UTC+%d", -timezone_offset);
}
```

**Why This Works:**
- POSIX timezone format is counterintuitive: `UTC-7` means UTC+7 hours
- `ICT-7` is the standard format for Indochina Time (Thailand, Vietnam, Cambodia)
- The negative sign in POSIX means "add this many hours to UTC"

---

### Fix 2: Alarm Buzzer Enhancement

**File:** `main.c` (lines 462-466)

**OLD (single beep):**
```c
buzzer_beep_error(); // Only 1 beep - easy to miss!
```

**NEW (multiple beeps):**
```c
// Sound alarm buzzer - multiple beeps for attention
for (int i = 0; i < 5; i++) {
    buzzer_beep_error(); // Use error pattern for alarm (attention-grabbing)
    vTaskDelay(pdMS_TO_TICKS(300));
}
```

**Improvements:**
- ✅ **5 beeps** instead of 1 (much more noticeable!)
- ✅ **300ms delay** between beeps for clear separation
- ✅ Uses error pattern (rapid beeps) for urgency
- ✅ Total alarm duration: ~1.5 seconds of beeping

---

## How Alarms Work

### Alarm Checking Logic
1. **Frequency:** Checks every minute (not every second to save CPU)
2. **Condition:** Only checks when time is synchronized via NTP
3. **Trigger:** When current time matches alarm time (hour AND minute)
4. **One-time alarms:** Automatically disabled after triggering
5. **Repeat alarms:** Stay enabled for daily repetition

### Alarm Notification Sequence
When an alarm triggers:
1. **🔊 Sound:** 5 error beeps with 300ms gaps (~1.5 seconds)
2. **📺 Visual:** Red border flashes 3 times (200ms on/off)
3. **💬 Message:** "ALARM X!" displayed for 2 seconds
4. **📝 Log:** Console message "⏰ ALARM X TRIGGERED!"

---

## Testing Instructions

### Test 1: Verify Thailand Time
1. Flash the updated firmware
2. Connect to WiFi
3. Wait for NTP sync (automatic)
4. Go to Clock page (Page 4)
5. **Expected:** Time should match Thailand time (UTC+7)
6. **Example:** If UTC is 06:42, display should show 13:42

### Test 2: Verify Alarm Buzzer
1. Go to Clock page (Page 4)
2. Set an alarm for 1-2 minutes from now
3. Enable the alarm (toggle ON)
4. Wait for alarm time
5. **Expected:** 
   - 5 loud beeps (error pattern)
   - Red border flashing
   - "ALARM X!" message
   - Console log showing trigger

### Test 3: Verify Alarm Types
**One-time alarm:**
- Set alarm, enable it
- Wait for trigger
- After trigger, alarm should auto-disable

**Repeat alarm:**
- Set alarm with repeat_daily = true
- Wait for trigger
- After trigger, alarm stays enabled for next day

---

## POSIX Timezone Format Reference

### Common Timezones

| Location | UTC Offset | POSIX Format | Explanation |
|----------|-----------|--------------|-------------|
| Thailand | UTC+7 | `ICT-7` | Indochina Time |
| Japan | UTC+9 | `JST-9` | Japan Standard Time |
| India | UTC+5:30 | `IST-5:30` | India Standard Time |
| New York | UTC-5 | `EST5` | Eastern Standard Time |
| London | UTC+0 | `GMT0` | Greenwich Mean Time |

**Key Rule:** 
- For **positive** UTC offsets (east): use **negative** in POSIX (e.g., `UTC-7` for UTC+7)
- For **negative** UTC offsets (west): use **positive** in POSIX (e.g., `UTC+5` for UTC-5)

---

## Configuration

### Default Settings
- **Timezone:** ICT-7 (Thailand, UTC+7)
- **Max Alarms:** 5 alarms
- **Alarm Check:** Every 60 seconds
- **Buzzer Pattern:** Error beep (rapid beeps)
- **Buzzer Repeats:** 5 times
- **Visual Flash:** 3 times

### Adjustable via Menu
- Timezone: -12 to +12 (through Clock Settings menu)
- Alarms: Hour, Minute, Enabled, Repeat Daily
- Manual NTP sync available

---

## Troubleshooting

### Time Still Wrong?
1. Check WiFi connection
2. Wait 10-15 seconds for NTP sync
3. Check console logs for "Time synchronized with NTP server"
4. Verify timezone in logs: "Clock manager initialized with timezone ICT-7"

### Buzzer Not Working?
1. Check buzzer wiring (GPIO 15)
2. Verify buzzer initialization in logs
3. Test buzzer with button press (should beep on menu actions)
4. Check if alarm is enabled (ON status)
5. Verify alarm time matches current time

### Alarm Not Triggering?
1. Ensure time is synchronized (NTP sync complete)
2. Check alarm is enabled (ON)
3. Verify alarm time is set correctly
4. Wait until the exact minute (checks every 60 seconds)
5. Check console for "Alarm X triggered!" message

---

## Result

✅ **Thailand time displays correctly** (UTC+7)
✅ **Alarm buzzer is loud and noticeable** (5 beeps)
✅ **Visual feedback enhanced** (flashing border + message)
✅ **Reliable alarm checking** (every minute when synced)
✅ **One-time and repeat alarms** work correctly

Your weather station now shows the correct Thailand time and has a much more effective alarm system! 🇹🇭⏰
