# ICOND1.PY - Icon-Rasterdefinitionen Teil 1
# Autor: Otacon86 / KLUTECH

WIN16_PALETTE = [
    (0x00, 0x00, 0x00),  # 0  'K' Black
    (0x80, 0x00, 0x00),  # 1  'r' Dark Red
    (0x00, 0x80, 0x00),  # 2  'g' Dark Green
    (0x80, 0x80, 0x00),  # 3  'y' Olive / Dark Yellow
    (0x00, 0x00, 0x80),  # 4  'b' Navy / Dark Blue
    (0x80, 0x00, 0x80),  # 5  'm' Dark Magenta
    (0x00, 0x80, 0x80),  # 6  'c' Teal / Dark Cyan
    (0x80, 0x80, 0x80),  # 7  'd' Dark Gray
    (0xC0, 0xC0, 0xC0),  # 8  's' Silver / Light Gray
    (0xFF, 0x00, 0x00),  # 9  'R' Bright Red
    (0x00, 0xFF, 0x00),  # 10 'G' Bright Green
    (0xFF, 0xFF, 0x00),  # 11 'Y' Bright Yellow
    (0x00, 0x00, 0xFF),  # 12 'B' Bright Blue
    (0xFF, 0x00, 0xFF),  # 13 'M' Magenta
    (0x00, 0xFF, 0xFF),  # 14 'C' Cyan
    (0xFF, 0xFF, 0xFF),  # 15 'W' White
]

CHAR_TO_IDX = {
    'K': 0, 'r': 1, 'g': 2, 'y': 3,
    'b': 4, 'm': 5, 'c': 6, 'd': 7,
    's': 8, 'R': 9, 'G': 10, 'Y': 11,
    'B': 12, 'M': 13, 'C': 14, 'W': 15,
}

ICONS_PART1 = {
    "NEW": [
        "..KKKKKKKK......",
        "..KWWWWWWKK.....",
        "..KWWWWWWKWK....",
        "..KWWWWWWKWWK...",
        "..KWWWWWWKKKK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWWWWWWWWsK...",
        "..KWssssssssK...",
        "..KKKKKKKKKKK...",
        "................",
    ],
    "OPEN": [
        "................",
        "..KKKK..........",
        ".KYYYYK.........",
        ".KYYYYKKKKKK....",
        ".KYYYYYYYYyK....",
        ".KYYYKKKKKKKKKKK",
        ".KYYKWWWWWWWWWWK",
        ".KYYKYYYYYYYYyK.",
        ".KYKYYYYYYYYYyK.",
        ".KYKYYYYYYYYyK..",
        ".KKYYYYYYYYYyK..",
        ".KYYYYYYYYyyK...",
        ".KYYYYYYYYyyK...",
        ".KKKKKKKKKKKK...",
        "................",
        "................",
    ],
    "SAVE": [
        ".KKKKKKKKKKKK...",
        ".KbKWWssssKbKK..",
        ".KbKWWsbbsKbbbK.",
        ".KbKWWsbbsKbbbK.",
        ".KbKWWssssKbbbK.",
        ".KbKKKKKKKKbbbK.",
        ".KbbbbbbbbbbbbK.",
        ".KbKKKKKKKKKKbK.",
        ".KbKWWWWWWWWKbK.",
        ".KbKWddddddWKbK.",
        ".KbKWWWWWWWWKbK.",
        ".KbKWddddddWKbK.",
        ".KbKWWWWWWWWKbK.",
        ".KbKWWWWWWWWKbK.",
        ".KKKKKKKKKKKKKK.",
        "................",
    ],
    "ADD": [
        ".KKKKKKK........",
        ".KWWWWWKK.......",
        ".KWWWWWKWWK.....",
        ".KWWWWWWKKK.....",
        ".KWWWWWWWWK.....",
        ".KWWddddWWK.....",
        ".KWWWWWWWWK.....",
        ".KWWddddWWK.....",
        ".KWWWWWWWWKKKK..",
        ".KWWddddWWKGGK..",
        ".KWWWWWWKKKGGKKK",
        ".KWWddddKGGGGGGK",
        ".KWWWWWWKGGGGGGK",
        ".KWWddddKKKGGKKK",
        ".KKKKKKKK.KGGK..",
        "..........KKKK..",
    ],
    "EXTRACT": [
        ".KKKKKKK........",
        ".KWWWWWKK.......",
        ".KWWWWWKWWK.....",
        ".KWWWWWWKKK.....",
        ".KWWWWWWWWK.....",
        ".KWWddddWWKK....",
        ".KWWWWWWWWKBK...",
        ".KWWddKKKKKBBK..",
        ".KWWWWKBBBBBBBK.",
        ".KWWddKBBBBBBBBK",
        ".KWWWWKBBBBBBBK.",
        ".KWWddKKKKKBBK..",
        ".KWWWWWWWWKBK...",
        ".KWWWWWWWWKK....",
        ".KKKKKKKKKK.....",
        "................",
    ],
    "DEL": [
        "................",
        "..KK........KK..",
        ".KRRK......KRRK.",
        ".KRRRK....KRRRK.",
        "..KRRRK..KRRRK..",
        "...KRRRKKRRRK...",
        "....KRRRRRRK....",
        ".....KRRRRK.....",
        ".....KRRRRK.....",
        "....KRRRRRRK....",
        "...KRRRKKRRRK...",
        "..KRRRK..KRRRK..",
        ".KRRrK....KrRRK.",
        ".KrrK......KrrK.",
        "..KK........KK..",
        "................",
    ],
}
