// Clay settings page, in the watch's language. Theme options carry inline
// swatches (Clay renders radiogroup labels as HTML). Swatch = container colour
// with an onContainer ring, i.e. exactly what the watch shows in light mode.
function swatch(container, text, name) {
  return '<span style="display:inline-block;width:22px;height:22px;border-radius:11px;' +
    'background:' + container + ';border:4px solid ' + text + ';box-sizing:border-box;' +
    'vertical-align:middle;margin-right:10px"></span>' + name;
}

// Keys: theme, colour, 7 colour names, seed, seedDesc, dark, darkDesc,
// corner, show, sun, steps, weather, note, save.
var STRINGS = {
  en: {
    theme: 'Theme', colour: 'Colour',
    names: ['Green', 'Blue', 'Purple', 'Teal', 'Red / Rose', 'Orange', 'Custom'],
    seed: 'Custom seed colour', seedDesc: 'Card, text and pill tones are derived from this colour.',
    dark: 'Dark mode', darkDesc: 'Dark container with light text.',
    corner: 'Bottom right', show: 'Show',
    sun: 'Next sunrise / sunset', steps: 'Steps today', weather: 'Weather',
    note: 'Weather and sunrise/sunset come from the Pebble app (your provider, location and units). ' +
      'The 12/24-hour format and the language follow your watch\'s settings.',
    save: 'Save'
  },
  nl: {
    theme: 'Thema', colour: 'Kleur',
    names: ['Groen', 'Blauw', 'Paars', 'Blauwgroen', 'Rood / Roze', 'Oranje', 'Eigen kleur'],
    seed: 'Eigen basiskleur', seedDesc: 'De tinten van de kaart, de tekst en het label worden van deze kleur afgeleid.',
    dark: 'Donkere modus', darkDesc: 'Donkere kaart met lichte tekst.',
    corner: 'Rechtsonder', show: 'Toon',
    sun: 'Volgende zonsopkomst / -ondergang', steps: 'Stappen vandaag', weather: 'Weer',
    note: 'Het weer en de tijden van zonsopkomst en zonsondergang komen uit de Pebble-app (jouw weerdienst, locatie en eenheden). ' +
      'De 12/24-uursnotatie en de taal volgen de instellingen van je horloge.',
    save: 'Opslaan'
  },
  de: {
    theme: 'Design', colour: 'Farbe',
    names: ['Grün', 'Blau', 'Lila', 'Türkis', 'Rot / Rosé', 'Orange', 'Eigene Farbe'],
    seed: 'Eigene Grundfarbe', seedDesc: 'Die Farbtöne für Karte, Text und Infofeld werden aus dieser Farbe abgeleitet.',
    dark: 'Dunkelmodus', darkDesc: 'Dunkle Karte mit heller Schrift.',
    corner: 'Unten rechts', show: 'Anzeigen',
    sun: 'Nächster Sonnenaufgang / -untergang', steps: 'Schritte heute', weather: 'Wetter',
    note: 'Wetter sowie Sonnenauf- und -untergang kommen aus der Pebble-App (dein Anbieter, Ort und Einheiten). ' +
      '12/24-Stunden-Format und Sprache folgen den Einstellungen deiner Uhr.',
    save: 'Speichern'
  },
  fr: {
    theme: 'Thème', colour: 'Couleur',
    names: ['Vert', 'Bleu', 'Violet', 'Bleu-vert', 'Rouge / Rose', 'Orange', 'Personnalisée'],
    seed: 'Couleur de base personnalisée', seedDesc: 'Les teintes de la carte, du texte et de la pastille sont dérivées de cette couleur.',
    dark: 'Mode sombre', darkDesc: 'Carte sombre avec texte clair.',
    corner: 'En bas à droite', show: 'Afficher',
    sun: 'Prochain lever / coucher du soleil', steps: 'Pas aujourd\'hui', weather: 'Météo',
    note: 'La météo et les heures de lever et de coucher du soleil viennent de l\'app Pebble (votre fournisseur, lieu et unités). ' +
      'Le format 12/24 h et la langue suivent les réglages de votre montre.',
    save: 'Enregistrer'
  },
  es: {
    theme: 'Tema', colour: 'Color',
    names: ['Verde', 'Azul', 'Morado', 'Verde azulado', 'Rojo / Rosa', 'Naranja', 'Personalizado'],
    seed: 'Color base personalizado', seedDesc: 'Los tonos de la tarjeta, el texto y la etiqueta se derivan de este color.',
    dark: 'Modo oscuro', darkDesc: 'Tarjeta oscura con texto claro.',
    corner: 'Abajo a la derecha', show: 'Mostrar',
    sun: 'Próximo amanecer / atardecer', steps: 'Pasos de hoy', weather: 'Tiempo',
    note: 'El tiempo y las horas de amanecer y atardecer vienen de la app de Pebble (tu proveedor, ubicación y unidades). ' +
      'El formato de 12/24 horas y el idioma siguen los ajustes de tu reloj.',
    save: 'Guardar'
  },
  it: {
    theme: 'Tema', colour: 'Colore',
    names: ['Verde', 'Blu', 'Viola', 'Verde acqua', 'Rosso / Rosa', 'Arancione', 'Personalizzato'],
    seed: 'Colore base personalizzato', seedDesc: 'Le tonalità di scheda, testo ed etichetta derivano da questo colore.',
    dark: 'Modalità scura', darkDesc: 'Scheda scura con testo chiaro.',
    corner: 'In basso a destra', show: 'Mostra',
    sun: 'Prossima alba / tramonto', steps: 'Passi di oggi', weather: 'Meteo',
    note: 'Il meteo e gli orari di alba e tramonto arrivano dall\'app Pebble (il tuo fornitore, posizione e unità). ' +
      'Il formato 12/24 ore e la lingua seguono le impostazioni del tuo orologio.',
    save: 'Salva'
  },
  pt: {
    theme: 'Tema', colour: 'Cor',
    names: ['Verde', 'Azul', 'Roxo', 'Verde-azulado', 'Vermelho / Rosa', 'Laranja', 'Personalizada'],
    seed: 'Cor base personalizada', seedDesc: 'Os tons do cartão, do texto e da etiqueta derivam desta cor.',
    dark: 'Modo escuro', darkDesc: 'Cartão escuro com texto claro.',
    corner: 'Canto inferior direito', show: 'Mostrar',
    sun: 'Próximo nascer / pôr do sol', steps: 'Passos hoje', weather: 'Tempo',
    note: 'O tempo e as horas do nascer e do pôr do sol vêm da app Pebble (o seu fornecedor, localização e unidades). ' +
      'O formato de 12/24 horas e o idioma seguem as definições do relógio.',
    save: 'Guardar'
  },
  sv: {
    theme: 'Tema', colour: 'Färg',
    names: ['Grön', 'Blå', 'Lila', 'Blågrön', 'Röd / Rosa', 'Orange', 'Egen färg'],
    seed: 'Egen grundfärg', seedDesc: 'Nyanserna för kortet, texten och etiketten härleds från den här färgen.',
    dark: 'Mörkt läge', darkDesc: 'Mörkt kort med ljus text.',
    corner: 'Nere till höger', show: 'Visa',
    sun: 'Nästa soluppgång / solnedgång', steps: 'Steg i dag', weather: 'Väder',
    note: 'Vädret och tiderna för soluppgång och solnedgång kommer från Pebble-appen (din leverantör, plats och enheter). ' +
      '12/24-timmarsformatet och språket följer klockans inställningar.',
    save: 'Spara'
  },
  da: {
    theme: 'Tema', colour: 'Farve',
    names: ['Grøn', 'Blå', 'Lilla', 'Blågrøn', 'Rød / Rosa', 'Orange', 'Egen farve'],
    seed: 'Egen grundfarve', seedDesc: 'Nuancerne for kortet, teksten og etiketten afledes af denne farve.',
    dark: 'Mørk tilstand', darkDesc: 'Mørkt kort med lys tekst.',
    corner: 'Nederst til højre', show: 'Vis',
    sun: 'Næste solopgang / solnedgang', steps: 'Skridt i dag', weather: 'Vejr',
    note: 'Vejret og tiderne for solopgang og solnedgang kommer fra Pebble-appen (din udbyder, placering og enheder). ' +
      '12/24-timers format og sprog følger urets indstillinger.',
    save: 'Gem'
  },
  nb: {
    theme: 'Tema', colour: 'Farge',
    names: ['Grønn', 'Blå', 'Lilla', 'Blågrønn', 'Rød / Rosa', 'Oransje', 'Egen farge'],
    seed: 'Egen grunnfarge', seedDesc: 'Fargetonene for kortet, teksten og etiketten avledes fra denne fargen.',
    dark: 'Mørk modus', darkDesc: 'Mørkt kort med lys tekst.',
    corner: 'Nederst til høyre', show: 'Vis',
    sun: 'Neste soloppgang / solnedgang', steps: 'Skritt i dag', weather: 'Vær',
    note: 'Været og tidene for soloppgang og solnedgang kommer fra Pebble-appen (din leverandør, posisjon og enheter). ' +
      '12/24-timersformat og språk følger klokkens innstillinger.',
    save: 'Lagre'
  },
  fi: {
    theme: 'Teema', colour: 'Väri',
    names: ['Vihreä', 'Sininen', 'Violetti', 'Turkoosi', 'Punainen / Roosa', 'Oranssi', 'Oma väri'],
    seed: 'Oma perusväri', seedDesc: 'Kortin, tekstin ja tietokentän sävyt johdetaan tästä väristä.',
    dark: 'Tumma tila', darkDesc: 'Tumma kortti ja vaalea teksti.',
    corner: 'Oikea alakulma', show: 'Näytä',
    sun: 'Seuraava auringonnousu / -lasku', steps: 'Askeleet tänään', weather: 'Sää',
    note: 'Sää sekä auringonnousun ja -laskun ajat tulevat Pebble-sovelluksesta (palveluntarjoajasi, sijaintisi ja yksikkösi). ' +
      '12/24 tunnin muoto ja kieli seuraavat kellon asetuksia.',
    save: 'Tallenna'
  }
};
// Status section (1.0.2): [heading, grey label, grey description,
// Quiet Time label, Quiet Time description]
var STATUS = {
  en: ['Status', 'Greyscale when disconnected', 'The face turns grey while your phone is out of reach.',
    'Quiet Time icon', 'A small moon in the top left while Quiet Time is on.'],
  nl: ['Status', 'Grijs zonder verbinding', 'De wijzerplaat wordt grijs zolang je telefoon buiten bereik is.',
    'Icoon bij Stille tijd', 'Een klein maantje linksboven zolang Stille tijd aan staat.'],
  de: ['Status', 'Grau ohne Verbindung', 'Das Zifferblatt wird grau, solange dein Handy außer Reichweite ist.',
    'Ruhezeit-Symbol', 'Ein kleiner Mond oben links, solange die Ruhezeit aktiv ist.'],
  fr: ['État', 'Gris si déconnectée', 'Le cadran passe en gris tant que votre téléphone est hors de portée.',
    'Icône du mode silencieux', 'Une petite lune en haut à gauche quand le mode silencieux est actif.'],
  es: ['Estado', 'Gris sin conexión', 'La esfera se vuelve gris mientras el teléfono está fuera de alcance.',
    'Icono del modo silencio', 'Una pequeña luna arriba a la izquierda mientras el modo silencio está activo.'],
  it: ['Stato', 'Grigio senza connessione', 'Il quadrante diventa grigio finché il telefono è fuori portata.',
    'Icona modalità silenziosa', 'Una piccola luna in alto a sinistra quando la modalità silenziosa è attiva.'],
  pt: ['Estado', 'Cinzento sem ligação', 'O mostrador fica cinzento enquanto o telemóvel estiver fora de alcance.',
    'Ícone do modo silencioso', 'Uma pequena lua no canto superior esquerdo enquanto o modo silencioso estiver ativo.'],
  sv: ['Status', 'Grå utan anslutning', 'Urtavlan blir grå när telefonen är utom räckhåll.',
    'Ikon för tyst läge', 'En liten måne uppe till vänster när tyst läge är på.'],
  da: ['Status', 'Grå uden forbindelse', 'Urskiven bliver grå, når telefonen er uden for rækkevidde.',
    'Ikon for stille tid', 'En lille måne øverst til venstre, når stille tid er slået til.'],
  nb: ['Status', 'Grå uten tilkobling', 'Urskiven blir grå når telefonen er utenfor rekkevidde.',
    'Ikon for stilletid', 'En liten måne øverst til venstre når stilletid er på.'],
  fi: ['Tila', 'Harmaa ilman yhteyttä', 'Kellotaulu muuttuu harmaaksi, kun puhelin on kantaman ulkopuolella.',
    'Hiljaisen ajan kuvake', 'Pieni kuu vasemmassa yläkulmassa, kun hiljainen aika on päällä.']
};
STRINGS.nn = STRINGS.no = STRINGS.nb;
STATUS.nn = STATUS.no = STATUS.nb;

// "nl_NL", "nl-BE", "NL" -> "nl"; unknown languages fall back to English.
function pick(locale) {
  var code = String(locale || 'en').slice(0, 2).toLowerCase();
  return STRINGS[code] ? code : 'en';
}

function build(locale) {
  var t = STRINGS[pick(locale)];
  var st = STATUS[pick(locale)];
  var n = t.names;
  return [
    { type: 'heading', defaultValue: 'M3 Expressive' },
    {
      type: 'section',
      items: [
        { type: 'heading', defaultValue: t.theme },
        {
          type: 'radiogroup',
          messageKey: 'THEME',
          label: t.colour,
          defaultValue: '0',
          options: [
            { label: swatch('#AAFFAA', '#005500', n[0]), value: '0' },
            { label: swatch('#AAAAFF', '#000055', n[1]), value: '1' },
            { label: swatch('#FFAAFF', '#550055', n[2]), value: '2' },
            { label: swatch('#AAFFFF', '#005555', n[3]), value: '3' },
            { label: swatch('#FFAAAA', '#550000', n[4]), value: '4' },
            { label: swatch('#FFAA55', '#550000', n[5]), value: '5' },
            { label: swatch('conic-gradient(#FF5555,#FFFF55,#55FF55,#55FFFF,#5555FF,#FF55FF,#FF5555)', '#555555', n[6]), value: '6' }
          ]
        },
        {
          type: 'color',
          messageKey: 'SEED',
          label: t.seed,
          defaultValue: '0x00AA00',
          sunlight: false,
          description: t.seedDesc
        },
        {
          type: 'toggle',
          messageKey: 'DARK',
          label: t.dark,
          description: t.darkDesc,
          defaultValue: false
        }
      ]
    },
    {
      type: 'section',
      items: [
        { type: 'heading', defaultValue: t.corner },
        {
          type: 'select',
          messageKey: 'INFO',
          label: t.show,
          defaultValue: '0',
          options: [
            { label: t.sun, value: '0' },
            { label: t.steps, value: '1' },
            { label: t.weather, value: '2' }
          ]
        },
        { type: 'text', defaultValue: '<small>' + t.note + '</small>' }
      ]
    },
    {
      type: 'section',
      items: [
        { type: 'heading', defaultValue: st[0] },
        { type: 'toggle', messageKey: 'GREY_OFFLINE', label: st[1], description: st[2], defaultValue: true },
        { type: 'toggle', messageKey: 'QUIET_ICON', label: st[3], description: st[4], defaultValue: true }
      ]
    },
    { type: 'submit', defaultValue: t.save }
  ];
}

module.exports = { build: build, pick: pick };
