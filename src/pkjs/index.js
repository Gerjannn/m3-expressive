var Clay = require('@rebble/clay');
var clayConfig = require('./config');

// Show the seed picker only for "Custom".
function customClay() {
  var clay = this;
  clay.on(clay.EVENTS.AFTER_BUILD, function() {
    var theme = clay.getItemByMessageKey('THEME');
    var seed = clay.getItemByMessageKey('SEED');
    function sync() {
      if (theme.get() === '6') { seed.show(); } else { seed.hide(); }
    }
    theme.on('change', sync);
    sync();
  });
}

var clay = new Clay(clayConfig.build('en'), customClay, { autoHandleEvents: false });

// The settings page follows the watch's language (the same one the watch
// uses for the weekday letters), falling back to the phone's, then English.
function watchLanguage() {
  var info = null;
  try { info = Pebble.getActiveWatchInfo && Pebble.getActiveWatchInfo(); } catch (e) { /* older app */ }
  return (info && info.language) ||
    (typeof navigator !== 'undefined' && navigator.language) || 'en';
}

Pebble.addEventListener('showConfiguration', function() {
  clay.config = clayConfig.build(watchLanguage());  // only the texts differ
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) { return; }
  var s = clay.getSettings(e.response, false);  // also stores to localStorage
  function val(k) { return s[k] && typeof s[k] === 'object' ? s[k].value : s[k]; }
  var msg = {
    THEME: parseInt(val('THEME'), 10) || 0,
    DARK: val('DARK') ? 1 : 0,
    SEED: Number(val('SEED')) || 0x00AA00,
    INFO: parseInt(val('INFO'), 10) || 0,
    // on by default: only an explicit "off" turns them off
    GREY_OFFLINE: val('GREY_OFFLINE') === false ? 0 : 1,
    QUIET_ICON: val('QUIET_ICON') === false ? 0 : 1
  };
  send(msg);
  setInfo(msg.INFO);
});

// ---------------------------------------------------------------------------
// Message queue: one AppMessage in flight at a time.
var queue = [];
var busy = false;
function send(msg) {
  queue.push(msg);
  pump();
}
function pump() {
  if (busy || !queue.length) { return; }
  busy = true;
  var msg = queue[0];
  Pebble.sendAppMessage(msg, function() {
    queue.shift(); busy = false; pump();
  }, function() {
    // drop after failure; the watch re-requests on its own schedule
    queue.shift(); busy = false; pump();
  });
}

// ---------------------------------------------------------------------------
// The Pebble app's built-in weather source (weather/location) provides both
// the weather and the sunrise/sunset times for the user's first weather
// location, from the provider and in the units they chose. It pushes data on
// subscribe and again whenever it changes: no polling, no API key, and the
// sun times always follow the same location as the weather.
var WX_CODES = {
  sun: 0, partly_cloudy: 1, cloudy: 2,
  light_rain: 3, heavy_rain: 3,
  light_snow: 4, heavy_snow: 4,
  rain_and_snow: 5, unknown: 6
};
var INFO_SUN = 0, INFO_WEATHER = 2;
var sub = null;
var info = 0;
var latest = { weather: null, sun: null };
var sentKey = { weather: '', sun: '' };
var loggedSunShape = false;

function savedInfo() {
  try {
    var st = JSON.parse(localStorage.getItem('clay-settings')) || {};
    return parseInt(st.INFO, 10) || 0;
  } catch (e) {
    return 0;
  }
}

// Seconds since the epoch from a timestamp value (accepts s or ms).
function toSec(v) {
  v = Number(v);
  if (!isFinite(v) || v <= 0) { return 0; }
  return Math.floor(v > 1e12 ? v / 1000 : v);
}

// All timestamps in a property: a series (daily_*) or a single timestamp.
function timestamps(prop) {
  if (!prop) { return []; }
  if (prop.series && prop.series.timestamp && prop.series.timestamp.values) {
    return prop.series.timestamp.values.map(toSec);
  }
  if (prop.timestamp) {
    var t = prop.timestamp;
    return [toSec(typeof t === 'object' ? (t.value !== undefined ? t.value : t.timestamp) : t)];
  }
  return [];
}

function buildSun(p) {
  var now = Math.floor(Date.now() / 1000), events = [], seen = {};
  function add(list, isSet) {
    list.forEach(function(t) {
      if (t > now && !seen[t]) { seen[t] = 1; events.push({ t: t, set: isSet }); }
    });
  }
  add(timestamps(p.daily_sunrise).concat(timestamps(p.sunrise)), false);
  add(timestamps(p.daily_sunset).concat(timestamps(p.sunset)), true);
  events.sort(function(a, b) { return a.t - b.t; });
  events = events.slice(0, 4);
  if (!events.length) { return null; }  // e.g. polar night / missing data
  var msg = { SUN_KINDS: 0, SUN0: 0, SUN1: 0, SUN2: 0, SUN3: 0 };
  events.forEach(function(e, i) {
    msg['SUN' + i] = e.t;
    if (e.set) { msg.SUN_KINDS |= (1 << i); }
  });
  return msg;
}

function buildWeather(p) {
  var t = p.temperature, c = p.condition_code;
  if (!t || !t.numericValue) { return null; }
  var code = c && c.shortText ? WX_CODES[c.shortText.text] : undefined;
  return { TEMP: Math.round(t.numericValue.value), WX_CODE: code === undefined ? 6 : code };
}

// Forward only what the selected mode shows, and only when it changed,
// so the watch is not woken for nothing.
function flush(force) {
  var kind = info === INFO_WEATHER ? 'weather' : (info === INFO_SUN ? 'sun' : null);
  if (!kind || !latest[kind]) { return; }
  var key = JSON.stringify(latest[kind]);
  if (!force && key === sentKey[kind]) { return; }
  sentKey[kind] = key;
  send(latest[kind]);
}

function onData(update) {
  var here = update.instances && update.instances[0];  // user's first location
  if (!here) { return; }
  var p = here.properties || {};
  if (!loggedSunShape) {
    loggedSunShape = true;
    console.log('sun data: ' + JSON.stringify({ daily_sunrise: p.daily_sunrise, sunrise: p.sunrise }).slice(0, 400));
  }
  latest.weather = buildWeather(p) || latest.weather;
  latest.sun = buildSun(p) || latest.sun;
  flush(false);
}

function setInfo(newInfo) {
  info = newInfo;
  var wanted = info === INFO_SUN || info === INFO_WEATHER;
  if (wanted && !sub) {
    sub = Pebble.subscribeToSource({
      category: 'weather',
      item: 'location',
      properties: ['temperature', 'condition_code', 'sunrise', 'sunset', 'daily_sunrise', 'daily_sunset'],
      onData: onData,
      onError: function(err) {
        console.log('weather source unavailable: ' + err.code + ' ' + err.message);
      }
    });
  } else if (!wanted && sub) {
    sub.unsubscribe();
    sub = null;
  }
  flush(true);
}

// ---------------------------------------------------------------------------
Pebble.addEventListener('ready', function() {
  send({ JS_READY: 1 });
  setInfo(savedInfo());
});

Pebble.addEventListener('appmessage', function(e) {
  // The watch asks again when its sun times run out; resend the latest.
  if (e.payload.REQUEST === 2) { flush(true); }
});
