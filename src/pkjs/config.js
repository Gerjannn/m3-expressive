// Clay settings page. Theme options carry inline swatches (Clay renders
// radiogroup labels as HTML). Swatch = container colour with an
// onContainer ring, i.e. exactly what the watch will show in light mode.
function swatch(container, text, name) {
  return '<span style="display:inline-block;width:22px;height:22px;border-radius:11px;' +
    'background:' + container + ';border:4px solid ' + text + ';box-sizing:border-box;' +
    'vertical-align:middle;margin-right:10px"></span>' + name;
}

module.exports = [
  { type: 'heading', defaultValue: 'M3 Expressive' },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Theme' },
      {
        type: 'radiogroup',
        messageKey: 'THEME',
        label: 'Colour',
        defaultValue: '0',
        options: [
          { label: swatch('#AAFFAA', '#005500', 'Green'), value: '0' },
          { label: swatch('#AAAAFF', '#000055', 'Blue'), value: '1' },
          { label: swatch('#FFAAFF', '#550055', 'Purple'), value: '2' },
          { label: swatch('#AAFFFF', '#005555', 'Teal'), value: '3' },
          { label: swatch('#FFAAAA', '#550000', 'Red / Rose'), value: '4' },
          { label: swatch('#FFAA55', '#550000', 'Orange'), value: '5' },
          { label: swatch('conic-gradient(#FF5555,#FFFF55,#55FF55,#55FFFF,#5555FF,#FF55FF,#FF5555)', '#555555', 'Custom'), value: '6' }
        ]
      },
      {
        type: 'color',
        messageKey: 'SEED',
        label: 'Custom seed colour',
        defaultValue: '0x00AA00',
        sunlight: false,
        description: 'Card, text and pill tones are derived from this colour.'
      },
      {
        type: 'toggle',
        messageKey: 'DARK',
        label: 'Dark mode',
        description: 'Dark container with light text.',
        defaultValue: false
      }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Bottom right' },
      {
        type: 'select',
        messageKey: 'INFO',
        label: 'Show',
        defaultValue: '0',
        options: [
          { label: 'Next sunrise / sunset', value: '0' },
          { label: 'Steps today', value: '1' },
          { label: 'Weather', value: '2' }
        ]
      },
      {
        type: 'text',
        defaultValue: '<small>Weather and sunrise/sunset come from the Pebble app (your provider, location and units). ' +
          '12/24-hour format follows the watch\'s system setting.</small>'
      }
    ]
  },
  { type: 'submit', defaultValue: 'Save' }
];
