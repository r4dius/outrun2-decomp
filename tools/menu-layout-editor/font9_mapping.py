"""Unicode equivalents for the visually verified native menu-font slots.

The game uses a custom byte layout, including repeated glyphs. These are
texture slot identities, not a Latin-1 or Windows-1252 character mapping.
"""

ALIASES = {
    0x5B: 0x78,  # Lowercase x in the bracket slot.
    0x7C: 0x5C,  # Second backslash.
    0x85: 0x5E,  # Second circumflex.
    0x86: 0x3F,  # Second question mark.
    0x89: 0x30,  # Second zero.
    0xB9: 0x9F,  # Lowercase y with diaeresis in the uppercase section.
    0xBB: 0xA1,  # Second sharp s.
    0xC5: 0x5D,  # Second heart.
    0xC7: 0x58,  # Second uppercase X.
}


def encode_text(text):
    """Encode editable Unicode text into the game's custom font slot bytes."""
    reverse = {value: code for code, value in reversed(list(characters().items()))}
    reverse.update({'"': 0x22, "'": 0x27, '\n': 10})
    try:
        return bytes(reverse[c] for c in text)
    except KeyError as error:
        raise ValueError('Character unavailable in this font: ' + str(error)) from error

TEXT_BADGES = {0x7B: 'SP', 0x7D: 'DEL', 0x7E: 'END'}

# These are commands and bespoke face pictures, rather than ordinary letters.
NATIVE_ONLY = {
    0x7B: 'Space command (SP)',
    0x7D: 'Delete command (DEL)',
    0x7E: 'End command (END)',
    **{code: f'Face bitmap {code-0xBE+1}' for code in range(0xBE, 0xC4)},
}


def characters():
    result = {code: chr(code) for code in range(0x20, 0x7F)}
    for code in (0x7B, 0x7D, 0x7E):
        result.pop(code)
    result.update({
        0x22: '\u201D', 0x27: '\u2019', 0x60: '\u2018',
        0x5D: '\u2665',  # Heart instead of closing bracket.
        0x7F: '[', 0x80: ']',
        0x81: '\u00A3', 0x82: '\u20AC', 0x83: '\u00A5',
        0x84: '~', 0x87: '{', 0x88: '}',
        0x9E: '\u00FD', 0x9F: '\u00FF',
        0xA0: '\u00E7', 0xA1: '\u00DF', 0xA2: '\u00E5', 0xA3: '\u00E6',
        0xB8: '\u00DD', 0xBA: '\u00C7', 0xBC: '\u00C5', 0xBD: '\u00C6',
        0xC4: '\u2605', 0xC6: '\u2713',
        0xC8: '\u00AE', 0xC9: '\u2122', 0xCA: '\u00A9',
        0xCB: '\u0160', 0xCC: '\u00F1', 0xCD: '\u00B0',
        0xCE: '\u00D1', 0xCF: '\u00BF', 0xD0: '\u00A1', 0xD1: '\u25A1',
    })
    result.update({0x8A+i: c for i, c in enumerate('\u00E0\u00E1\u00E2\u00E4\u00E8\u00E9\u00EA\u00EB\u00EC\u00ED\u00EE\u00EF\u00F2\u00F3\u00F4\u00F6\u00F9\u00FA\u00FB\u00FC')})
    result.update({0xA4+i: c for i, c in enumerate('\u00C0\u00C1\u00C2\u00C4\u00C8\u00C9\u00CA\u00CB\u00CC\u00CD\u00CE\u00CF\u00D2\u00D3\u00D4\u00D6\u00D9\u00DA\u00DB\u00DC')})
    for code, source in ALIASES.items():
        result[code] = result[source]
    return result
