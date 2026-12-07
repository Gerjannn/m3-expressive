# M3 Expressive: Pebble appstore listing

Everything needed for the submission. Upload in the Developer Dashboard
(https://developer.repebble.com/dashboard) or with `pebble login` + `pebble publish`.

| Field | Value |
|---|---|
| App name | M3 Expressive |
| Type | Watchface (listed under Faces automatically) |
| Platform | emery (Pebble Time 2) |
| Version | 1.0.2 |
| UUID | 83e2b318-faf6-4f5d-935f-501ac3a38622 |
| .pbw | `build/m3-expressive.pbw` (690 KB, limit 4.4 MB) |

## Images

| Image | File | Size |
|---|---|---|
| Screenshot 1 | `screenshots_emery/1_green_sunrise.png` | 200×228 |
| Screenshot 2 | `screenshots_emery/2_purple_dark_weather.png` | 200×228 |
| Screenshot 3 | `screenshots_emery/3_blue_24h_steps.png` | 200×228 |
| Screenshot 4 | `screenshots_emery/4_orange_sunset.png` | 200×228 |
| Screenshot 5 | `screenshots_emery/5_all_themes.gif` (animated) | 200×228 |
| Banner (emery) | `banner_720x320.png` | 720×320 |
| Icons (optional, website/socials; the store generates watchface icons) | `icon_144x144.png`, `icon_80x80.png` | 144×144, 80×80 |

Screenshots are real emulator captures, unframed, as the store requires.
Regenerate the banner and icons with `python3 tools/make_store_art.py`.

## Description (plain text, paste as-is)

```
M3 Expressive brings Google's Material 3 design to your Pebble Time 2: one bold, full-screen colour card with huge, tall, condensed digits you can read at a glance.

FEATURES
• Giant condensed hours with top-aligned minutes, inspired by the Material 3 alarm card
• AM/PM shown automatically when your watch uses 12-hour time, hidden in 24-hour mode
• Weekday row (M T W T F S S) with today underlined
• Info pill: next sunrise or sunset (default), today's steps, or the current weather
• Weather and sunrise/sunset from the Pebble app's own weather service: your provider, location and units, with no API key and no extra setup
• 6 Material 3 colour themes: Green, Blue, Purple, Teal, Red/Rose and Orange
• Light and dark mode for every theme
• Custom theme: pick one seed colour and M3 Expressive derives the card, text and pill tones for you
• Readable in every theme: all preset colour pairs exceed a 7:1 contrast ratio, and custom colours are checked automatically
• Turns greyscale when your phone is disconnected, so you see at a glance that notifications won't arrive (can be switched off)
• Small moon icon in the top left while Quiet Time is on (can be switched off)
• Adapts to Timeline Quick View: the time moves up so it is never covered
• Speaks your language: weekday letters and settings follow your watch's language (English, Dutch, German, French, Spanish, Italian, Portuguese, Swedish, Danish, Norwegian, Finnish)
• Settings apply instantly and are remembered on the watch

BATTERY FRIENDLY
• Updates once per minute, exactly at the start of the minute
• No seconds, animations, timers or sensors running
• Weather and sun times are pushed by the Pebble app only when they change, so there is no polling

Made for Pebble Time 2. Digits set in Antonio (SIL Open Font License).
```

## Release notes (1.0.2)

```
The face turns greyscale while your phone is disconnected, and a small moon appears in the top left during Quiet Time. Both are on by default and can be switched off in the settings.
```

## Release notes (1.0.1)

```
Speaks your language: weekday letters, the step count and the settings page follow your watch's language (English, Dutch, German, French, Spanish, Italian, Portuguese, Swedish, Danish, Norwegian, Finnish). Sunrise and sunset now come from the Pebble app's weather location.
```

## Release notes (1.0.0)

```
First release: Material 3 alarm-card watchface with 6 themes, light/dark mode, custom seed colour, and sunrise/sunset, steps or weather in the info pill.
```

## Permissions the user is asked for

- **Location** (optional): the weather source, which also provides sunrise and sunset
- **Health** (optional): today's step count

No internet permission is needed.
