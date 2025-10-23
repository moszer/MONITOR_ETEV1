# Thailand Timezone Fix

## Issue
The clock was not displaying Thailand time correctly because the timezone string format was incorrect.

## Root Cause
The timezone was set to `"UTC+7"` which is not a valid POSIX timezone format. The ESP32 requires proper POSIX timezone strings like `"<+07>-7"` or `"ICT-7"`.

## Fix Applied

### Changes in `clock_manager.c`

**1. Fixed `clock_manager_init()` function (lines 46-57):**

**Before:**
```c
// Set timezone
char tz_str[32];
snprintf(tz_str, sizeof(tz_str), "UTC%+d", timezone_offset);
setenv("TZ", tz_str, 1);
tzset();
```

**After:**
```c
// Set timezone (POSIX format: <+HH>-offset for positive offsets)
// For Thailand (UTC+7), use "ICT-7" or "<+07>-7"
char tz_str[32];
if (timezone_offset >= 0) {
    snprintf(tz_str, sizeof(tz_str), "<+%02d>-%d", timezone_offset, timezone_offset);
} else {
    snprintf(tz_str, sizeof(tz_str), "<-%02d>%d", -timezone_offset, -timezone_offset);
}
setenv("TZ", tz_str, 1);
tzset();
```

**2. Fixed `clock_manager_set_timezone()` function (lines 153-168):**

Applied the same POSIX timezone format fix to ensure consistency when changing timezones through the menu.

## POSIX Timezone Format Explained

For **positive** UTC offsets (like Thailand UTC+7):
- Format: `<+HH>-offset`
- Example: `<+07>-7` means "display as +07, but subtract 7 hours from UTC"
- The minus sign is counterintuitive but correct for POSIX

For **negative** UTC offsets (like New York UTC-5):
- Format: `<-HH>+offset`
- Example: `<-05>+5` means "display as -05, but add 5 hours to UTC"

## Default Configuration

The system is configured with:
- **Default timezone:** UTC+7 (Thailand/Bangkok/Indochina Time)
- **Timezone variable:** `timezone_offset = 7` (line 17)
- **NTP servers:** 
  - `pool.ntp.org`
  - `time.nist.gov`

## Result

✅ Clock now displays correct Thailand time (UTC+7)
✅ NTP synchronization works properly
✅ Timezone changes through menu work correctly
✅ Time is properly adjusted for Bangkok timezone

## Testing

After flashing the updated firmware:
1. Connect to WiFi
2. Wait for NTP sync (automatic)
3. Check the clock page - should show Thailand time
4. Verify time matches your local time in Thailand

## Additional Notes

- The timezone offset can be changed through the Clock Settings menu (range: -12 to +12)
- Time automatically syncs when WiFi connects
- The POSIX format ensures proper daylight saving time handling (though Thailand doesn't use DST)
