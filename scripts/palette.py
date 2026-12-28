"""Nineteen44's colours. Each is exact in RGB444, what the screen shows.
Change one here and make_art.py rewrites src/utils/Palettes.h to match."""

GAME = [
    ("Black",     (0x00, 0x00, 0x11)),  # 0  outlines
    ("White",     (0xFF, 0xFF, 0xFF)),  # 1
    ("DeepSea",   (0x11, 0x33, 0x77)),  # 2  shadows on the water
    ("Sea",       (0x22, 0x55, 0xAA)),  # 3
    ("Shallows",  (0x44, 0x88, 0xCC)),  # 4  waves, round the islands
    ("Foam",      (0xBB, 0xDD, 0xEE)),  # 5  surf, the shade of clouds
    ("Forest",    (0x11, 0x44, 0x22)),  # 6
    ("Green",     (0x33, 0x77, 0x44)),  # 7
    ("Leaf",      (0x77, 0xAA, 0x55)),  # 8
    ("Sand",      (0xEE, 0xCC, 0x88)),  # 9
    ("Gunmetal",  (0x44, 0x44, 0x55)),  # 10
    ("Steel",     (0x88, 0x88, 0x99)),  # 11
    ("Silver",    (0xCC, 0xCC, 0xDD)),  # 12
    ("Red",       (0xDD, 0x22, 0x22)),  # 13
    ("Gold",      (0xFF, 0xAA, 0x22)),  # 14
    ("Clear",     (0xFF, 0x00, 0xFF)),  # 15 see-through
]
SPLASH = [
    ("Black", (0, 0, 0)), ("White", (255, 255, 255)), ("Blue", (0, 0, 255)), ("LightBlue", (37, 155, 255)),
    ("Red", (251, 0, 61)), ("Orange", (253, 146, 9)), ("Yellow", (255, 255, 10)), ("DarkGreen", (15, 119, 64)),
] + [("", (0, 0, 0))] * 7 + [("Clear", (255, 0, 255))]

PAL = [c for _, c in GAME]
SPLASH_PAL = [c for _, c in SPLASH]
CLEAR = 15
