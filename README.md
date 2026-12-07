# M3 Expressive — Pebble Time 2 (emery) watchface

A Material 3 "alarm card" watchface (Thanks to Sam Beckman for the design): huge condensed hour digits, smaller
minutes, AM/PM (hidden in 24h mode, following the watch's system setting),
a Monday-first weekday word with today underlined, and a pill at the bottom
right showing the next sunrise/sunset, today's steps or the weather.

## Build

```
python3 tools/gen_bitmaps.py      # only after changing digit sizes/fonts
pebble build
pebble install --emulator emery
pebble screenshot --no-open --emulator emery screenshot_emery.png
pebble emu-app-config             # open the Clay settings page
```


## Settings (Clay)

- Theme: Green (default), Blue, Purple, Teal, Red/Rose, Orange, Custom seed
- Dark mode
- Bottom-right: next sunrise/sunset (default), steps, weather
- Greyscale when disconnected (on by default): neutral greys while the phone
  is out of reach, back to colour when it reconnects
- Quiet Time icon (on by default): a small crescent moon in the top left

Weather comes from the Pebble app's built-in weather source
(`Pebble.subscribeToSource`, `weather/location`): the user's provider, first
weather location and units. It is pushed on change, so there is no API key,
no polling and no update interval.

## Languages

The face follows the watch's language automatically; there is no setting.
English, Dutch, German, French, Spanish, Italian, Portuguese, Swedish,
Danish, Norwegian and Finnish are supported; other languages use English.

- Weekday letters, Monday first: `MTWTFSS` (en), `MDWDVZZ` (nl), `MDMDFSS`
  (de), `LMMJVSD` (fr), `LMXJVSD` (es), `LMMGVSD` (it), `STQQSSD` (pt),
  `MTOTFLS` (sv, da, no), `MTKTPLS` (fi). Rows that are wider than the space
  before the pill start further left, and only then close up.
- Decimal mark in the step count: `12.3k` in English, `12,3k` elsewhere.
- The settings page is translated too, using the watch's language as the
  phone reports it (`Pebble.getActiveWatchInfo().language`).

Battery: the watch reads its locale once at start-up and re-checks it only
when the day changes; the weekday row is measured once per language and
cached, so per-minute drawing does no extra work.

## Colour roles (Pebble 64-colour palette)

| Theme  | Light container / text / pill | Dark container / text / pill |
|--------|-------------------------------|------------------------------|
| Green  | AAFFAA / 005500 / 005500      | 005500 / AAFFAA / AAFFAA     |
| Blue   | AAAAFF / 000055 / 0000AA      | 000055 / AAAAFF / AAAAFF     |
| Purple | FFAAFF / 550055 / 5500AA      | 550055 / FFAAFF / FFAAFF     |
| Teal   | AAFFFF / 005555 / 005555      | 005555 / AAFFFF / AAFFFF     |
| Red    | FFAAAA / 550000 / AA0000      | 550000 / FFAAAA / FFAAAA     |
| Orange | FFAA55 / 550000 / 550000      | 550000 / FFAA55 / FFAA55     |

All text/background pairs are >= 7:1 (WCAG AAA). Custom seeds are checked
on the watch and fall back to black/white text below 4.5:1.

## Pebble Time 2 only

- Built for emery (200x228, 64 colours) only; no fallbacks for older watches.
- Colours were tuned on the emery display simulation, which renders the
  palette as soft pastels.
- Timeline Quick View: the digits move up above the panel and the bottom row
  hides, so the time is never covered.
- Uses the modern `usesPermissions` (Location, Health) only, without the
  legacy `location`/`health` capabilities.

## Battery

- `MINUTE_UNIT` tick only (fires at :00 of each minute); a single canvas layer.
- Digit bitmaps reloaded only when that digit changes, recoloured in place.
- Sunrise/sunset and weather both come from the Pebble app's weather source
  (`weather/location`), so the sun times always match the weather location and
  update whenever the Pebble app refreshes it. pkjs subscribes only in sun or
  weather mode and forwards data only when it actually changed; the watch keeps
  the next four sun events, so it rarely needs to ask.
- Phone connection changes arrive as system events (no polling). The
  firmware reports a disconnect after a short grace period, so brief dropouts
  don't make the face flicker.
- Quiet Time is read once per minute inside the tick that redraws anyway (the
  SDK has no Quiet Time event), so the moon can appear up to a minute late.
- The pill is a pre-rendered anti-aliased capsule, tinted per theme.
- The card is full-bleed, so the Pebble Time 2's own screen corners round it.
- Steps are read once per minute, and only in steps mode. No health event
  subscription, no accelerometer, no timers.

## Licence

The code, images and store art are released under the MIT License (see
`LICENSE`): anyone may use, change and share them, also commercially.

## Credits

- Design: Sam Beckman (https://www.youtube.com/watch?v=BZy7DKrNbDU)
- Antonio font, SIL Open Font License 1.1 (`resources/fonts/OFL.txt`). The
  font files keep their own licence.

## Appstore

Listing text, screenshots, banner and icons are in `store/` (see
`store/STORE.md`). `tools/make_store_art.py` regenerates the banner/icons.
