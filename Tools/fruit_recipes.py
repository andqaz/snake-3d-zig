"""Рецепты фоли для mix_fruit. Для каждого плода заданы кожура, мякоть,
тон, интенсивность сока, число мелких капель и длительность веера в миллисекундах.
Ключи совпадают с Fruits::Kind в FruitCatalog.h.
"""

RECIPES = {
    "Strawberry": ("soft", "pulp", 1.08, .91, 8, 215),
    "Apple": ("crisp", "tear", 1.02, .58, 5, 162),
    "Blackberry": ("seeds", "pulp", .94, .78, 8, 175),
    "Pear": ("grain", "tear", .88, .83, 6, 206),
    "Cherry": ("pop", "burst", 1.16, .87, 5, 136),
    "Raspberry": ("seeds", "soft", 1.27, .72, 9, 144),
    "Plum": ("pop", "pulp", .87, .93, 7, 209),
    "PricklyPear": ("grain", "seeds", .94, .81, 10, 218),
    "Pomegranate": ("snap", "seeds", 1.15, .97, 13, 249),
    "Pitaya": ("soft", "seeds", .89, .72, 9, 230),
    "Fig": ("pull", "grain", .91, .41, 4, 179),
    "Grapes": ("pop", "burst", 1.04, 1.04, 9, 193),
    "Apricot": ("tear", "soft", 1.10, .62, 6, 152),
    "Barrel": ("crisp", "grain", .78, .65, 6, 236),
    "Cloudberry": ("soft", "seeds", 1.21, .88, 9, 163),
    "Bilberry": ("pop", "soft", 1.29, .78, 6, 122),
    "Lingonberry": ("snap", "burst", 1.36, .68, 4, 148),
    "Buckthorn": ("pop", "pulp", 1.38, 1.02, 10, 154),
    "Cranberry": ("snap", "grain", 1.20, .63, 5, 161),
    "Crowberry": ("seeds", "burst", 1.16, .76, 7, 170),
    "Rowan": ("grain", "seeds", 1.31, .53, 6, 137),
    "Dates": ("pull", "soft", .77, .26, 3, 121),
    "Watermelon": ("crisp", "burst", .76, 1.28, 14, 275),
    "Orange": ("tear", "seeds", 1.04, 1.12, 12, 241),
    "Melon": ("grain", "pulp", .83, 1.04, 10, 269),
    "Jujube": ("snap", "crisp", 1.11, .46, 4, 125),
    "GoldenDates": ("pull", "tear", 1.04, .35, 4, 167),
    "Kiwano": ("snap", "pulp", .92, 1.15, 12, 258),
    "Sievers": ("crisp", "grain", 1.18, .57, 5, 151),
    "Barberry": ("pop", "seeds", 1.49, .59, 5, 107),
    "WildApricot": ("tear", "grain", 1.16, .54, 5, 148),
    "MeyerCurrant": ("pop", "soft", 1.13, .94, 8, 168),
    "Hawthorn": ("grain", "pull", 1.08, .36, 3, 124),
    "Nedzvetsky": ("crisp", "pulp", .95, .69, 7, 193),
    "WildRowan": ("grain", "seeds", 1.43, .44, 8, 115),
}

SAND = {"Dates", "Watermelon", "Orange", "Melon", "Jujube", "GoldenDates", "Kiwano"}
GRASS = {"Sievers", "Barberry", "WildApricot", "MeyerCurrant", "Hawthorn", "Nedzvetsky", "WildRowan"}
