#pragma once

typedef enum { BLESS_ROUTE_ABILITY, BLESS_ROUTE_FLAG, BLESS_ROUTE_MOVE, BLESS_ROUTE_HIT } BlessRoute;
typedef enum {
    BLESS_SAY_RECEIVE, BLESS_SAY_RECEIVE_A, BLESS_SAY_RECEIVE_AN, BLESS_SAY_BE, BLESS_SAY_CAUSE, BLESS_SAY_CAUSE_A, BLESS_SAY_DEAL
} BlessSay;

typedef struct {
    const char *name;
    unsigned char route, say;
    short gameId;
    short ability2;
    signed char bit;
    short fixed;
    short capMax;
    unsigned char gameMessage;
    const char *label;
    const char *line;
} BlessEffect;

static const unsigned int BLESS_GAME_MESSAGES[] = {
    RVA_STR_BLESS_MSG_MORALE, RVA_STR_BLESS_MSG_MR, RVA_STR_BLESS_MSG_STRENGTH, RVA_STR_BLESS_MSG_HIT_POINTS, RVA_STR_BLESS_MSG_ARMOR,
    RVA_STR_BLESS_MSG_ARMOR_BONUS, RVA_STR_BLESS_MSG_AWE, RVA_STR_BLESS_MSG_FIRE_SHIELD, RVA_STR_BLESS_MSG_HOLY_VENGEANCE,
    RVA_STR_BLESS_MSG_PIERCE, RVA_STR_BLESS_MSG_SLASH, RVA_STR_BLESS_MSG_DIVINE_PROT, RVA_STR_BLESS_MSG_ACUTE_SENSES,
    RVA_STR_BLESS_MSG_FIRE_RES, RVA_STR_BLESS_MSG_COLD_RES, RVA_STR_BLESS_MSG_SHOCK_RES, RVA_STR_BLESS_MSG_POISON_RES,
    RVA_STR_BLESS_MSG_REGENERATION, RVA_STR_BLESS_MSG_FEAR, RVA_STR_BLESS_MSG_FAST,
};
enum {
    BM_MORALE = 1, BM_MR, BM_STRENGTH, BM_HIT_POINTS, BM_ARMOR, BM_ARMOR_BONUS, BM_AWE, BM_FIRE_SHIELD, BM_HOLY_VENGEANCE, BM_PIERCE,
    BM_SLASH, BM_DIVINE_PROT, BM_ACUTE_SENSES, BM_FIRE_RES, BM_COLD_RES, BM_SHOCK_RES, BM_POISON_RES, BM_REGENERATION, BM_FEAR, BM_FAST,
};

static const short BLESS_WINDOW_IDS[] = {0x28, 0x2a, 0x12, 0x14, 0x70, 0x72, 0x4cc, 0x1c3, 0x31, 0x4e5, 0x13, 0x1b,
                                         0x15, 0x6a, 0x82, 0x7e, 0x7f, 0x80, 0x81, 0x1d8, 0x1a5, 0x4cd, 0x4ce};

#define ABILITY(name, id, say, msg, label, line) {name, BLESS_ROUTE_ABILITY, say, id, 0, -1, 0, 0, msg, label, line}
#define HAS(name, id, value, say, label)        {name, BLESS_ROUTE_ABILITY, say, id, 0, -1, value, 0, 0, label, NULL}
#define FLAG(name, bit, id, say, msg, label)    {name, BLESS_ROUTE_FLAG, say, id, 0, bit, 1, 0, msg, label, NULL}
#define FLAG_LINE(name, bit, msg, label, line)  {name, BLESS_ROUTE_FLAG, BLESS_SAY_RECEIVE, 0, 0, bit, 1, 0, msg, label, line}
#define MOVE(name, bit, id, say, msg, label)    {name, BLESS_ROUTE_MOVE, say, id, 0, bit, 1, 0, msg, label, NULL}
#define HIT(name, slay)                         {name, BLESS_ROUTE_HIT, BLESS_SAY_DEAL, 0, 0, slay, 1, 0, 0, name, NULL}
#define R BLESS_SAY_RECEIVE
#define RA BLESS_SAY_RECEIVE_A
#define RN BLESS_SAY_RECEIVE_AN
#define BE BLESS_SAY_BE
#define CA BLESS_SAY_CAUSE
#define CAA BLESS_SAY_CAUSE_A

static const BlessEffect BLESS_EFFECTS[] = {
    // ---- The game's own blessings ----
    ABILITY("morale", 0x28, R, BM_MORALE, "Morale", "Morale +%d"),
    ABILITY("str", 0x2a, R, BM_STRENGTH, "Strength", "Strength +%d"),
    ABILITY("mr", 0x12, R, BM_MR, "Magic Resistance", "Magic Resistance +%d"),
    ABILITY("hp", 0x70, R, BM_HIT_POINTS, "Hit Points", "Hit Points +%d"),
    ABILITY("protection", 0x1b, R, BM_ARMOR_BONUS, "Protection", "Protection +%d"),
    ABILITY("armor", 0x13, R, BM_ARMOR, "Armor", "Armor %d"),
    ABILITY("awe", 0x15, CA, BM_AWE, "Awe", "Awe +%d"),
    ABILITY("fireaura", 0x31, RA, BM_FIRE_SHIELD, "Fire Shield", "Fire Shield %d"),
    ABILITY("holyvengeance", 0x4e5, R, BM_HOLY_VENGEANCE, "Holy Vengeance", "Holy Vengeance %d"),
    ABILITY("Divine Protection", 0x1d8, R, BM_DIVINE_PROT, "Divine Protection", "Divine Protection 0-%d"),
    ABILITY("fear", 0x6a, CA, BM_FEAR, "Fear", "Fear +%d"),
    ABILITY("fireres", 0x7e, R, BM_FIRE_RES, "Fire Resistance", "Fire Resistance +%d"),
    ABILITY("coldres", 0x7f, R, BM_COLD_RES, "Cold Resistance", "Cold Resistance +%d"),
    ABILITY("shockres", 0x80, R, BM_SHOCK_RES, "Shock Resistance", "Shock Resistance +%d"),
    ABILITY("poisonres", 0x81, R, BM_POISON_RES, "Poison Resistance", "Poison Resistance +%d"),
    ABILITY("acidres", 0x82, R, 0, "Acid Resistance", "Acid Resistance +%d"),
    ABILITY("varregen", 0x1a5, R, BM_REGENERATION, "Regeneration", "Regeneration %d%%"),
    FLAG("pierceres", 25, 0x72, R, BM_PIERCE, "Pierce Resistance"),
    FLAG("slashres", 24, 0x4cc, R, BM_SLASH, "Slash Resistance"),
    FLAG("acutesenses", 16, 0x1c3, R, BM_ACUTE_SENSES, "Acute Senses"),
    MOVE("fast", 4, 0x4ce, BE, BM_FAST, "Fast"),
    // ---- Abilities with an amount ----
    ABILITY("leadership", 0x8, R, 0, "Leadership", "Leadership %d"),
    ABILITY("magicboost", 0x10, RA, 0, "Magic Boost", "Magic Boost +%d"),
    ABILITY("coldaura", 0x32, RA, 0, "Frost Shield", "Frost Shield %d"),
    ABILITY("shockaura", 0x30, RA, 0, "Shock Shield", "Shock Shield %d"),
    ABILITY("poisonaura", 0x33, CA, 0, "Poison", "Poison %d"),
    ABILITY("poisoncloud", 0x73, RA, 0, "Poison Aura", "Poison Aura %d"),
    ABILITY("airshield", 0x41, RN, 0, "Air Shield", "Air Shield %d"),
    ABILITY("iceprot", 0x60, R, 0, "Ice Armor", "Ice Armor %d"),
    ABILITY("acidblood", 0x2f, R, 0, "Acid Blood", "Acid Blood %d"),
    ABILITY("Wall Cover", 0x198, R, 0, "Wall Cover", "Wall Cover %d"),
    ABILITY("Wall Range Bonus", 0x1a6, RA, 0, "Wall Range Bonus", "Wall Range Bonus %d"),
    ABILITY("rangebonus", 0xc7, RA, 0, "Range Bonus", "Range Bonus %d"),
    ABILITY("spellrange", 0xc6, RA, 0, "Spell Range Bonus", "Spell Range Bonus %d"),
    ABILITY("siegetunnel", 0x1b1, R, 0, "Siege Tunneling", "Siege Tunneling %d"),
    ABILITY("tunnelmove", 0x1ab, R, 0, "Combat Burrowing", "Combat Burrowing %d"),
    ABILITY("saner", 0x4f, R, 0, "Regain Sanity", "Regain Sanity %d"),
    ABILITY("voidsanity", 0x63, R, 0, "Void Sanity", "Void Sanity %d"),
    ABILITY("coldheal", 0x87, R, 0, "Cold Heal", "Cold Heal %d HP / month"),
    ABILITY("awakentrees", 0x1bb, R, 0, "Awaken Trees", "Awaken Trees range %d"),
    ABILITY("awakenfungus", 0x1bc, R, 0, "Awaken Mushrooms", "Awaken Mushrooms range %d"),
    ABILITY("putridexpl", 0x8f, CAA, 0, "Putrid Explosion on Death", "Putrid Explosion on Death %d"),
    ABILITY("shardexpl", 0x2b, CAA, 0, "Shard Explosion on Death", "Shard Explosion on Death %d"),
    ABILITY("fireexpl", 0x1f1, CAA, 0, "Fire Explosion on Death", "Fire Explosion on Death %d"),
    ABILITY("poisonexpl", 0x1f0, CAA, 0, "Poison Explosion on Death", "Poison Explosion on Death %d"),
    ABILITY("goldbonus", 0xc8, RA, 0, "Gold Bonus", "Gold Bonus %d%%"),
    ABILITY("limitgold", 0xbd, RA, 0, "Limited Gold Bonus", "Limited Gold Bonus %d / month"),
    ABILITY("limitiron", 0xbe, RA, 0, "Limited Iron Bonus", "Limited Iron Bonus %d / month"),
    {"trample", BLESS_ROUTE_ABILITY, R, 0x2c, 0x2d, -1, 0, 0, 0, "Trample", "Trample %d"},
    ABILITY("extraeyes", 0x42, R, 0, "Extra Eyes", "Extra Eyes %d"),
    ABILITY("mirrorimages", 0x1a8, R, 0, "Constant Mirror Images", "Constant Mirror Images %d"),
    ABILITY("armytrainer", 0x1d, R, 0, "Army Trainer", "Army Trainer +%d xp per month"),
    ABILITY("scry", 0x37, R, 0, "Scry", "Scry %d"),
    ABILITY("seduceaura", 0x1e4, R, 0, "Seduction", "Seduction %d"),
    ABILITY("petriaura", 0x1a0, CA, 0, "Petrification", "Petrification %d"),
    {"absorbdead", BLESS_ROUTE_ABILITY, R, 0x3f, 0x3d, -1, 0, 0, 0, "Absorb Dead", "Absorb Dead %d"},
    {"affres", BLESS_ROUTE_ABILITY, R, 0x76, 0, -1, 0, 99, 0, "Affliction Resistance", "Affliction Resistance +%d"},
    // ---- Abilities a unit has or has not ----
    HAS("farsight", 0x92, 1, R, "Farsight"),
    HAS("farsightsea", 0x50b, 3, R, "Sea Farsight"),
    HAS("tangleres", 0x4ea, 1, R, "Tangle Vine Immunity"),
    HAS("hadesres", 0xc2, 1, R, "Hades Immunity"),
    HAS("diseaseshield", 0x19a, 1, CA, "Disease"),
    HAS("slimeshield", 0x1ce, 1, BE, "Slimy"),
    HAS("mindexpl", 0xbc, 1, CA, "Mental Agony on Death"),
    HAS("evasion", 0x1b5, 1, R, "Evasion"),
    HAS("displaced", 0x1ec, 1, BE, "Displaced"),
    HAS("twistfate", 0x1e0, 1, R, "Twist Fate"),
    // ---- Flags ----
    FLAG("bluntres", 23, 0, R, 0, "Blunt Resistance"),
    FLAG("sleepres", 6, 0, R, 0, "Sleep Immunity"),
    FLAG("charmres", 7, 0, R, 0, "Charm Immunity"),
    FLAG("diseaseres", 18, 0, R, 0, "Disease Resistance"),
    FLAG("fastheal", 9, 0, R, 0, "Fast Heal"),
    FLAG("regeneration", 10, 0, R, 0, "Regeneration"),
    FLAG("spiritsight", 5, 0, R, 0, "Spirit Sight"),
    FLAG("stealth", 17, 0, R, 0, "Stealth"),
    FLAG("foreststealth", 44, 0, R, 0, "Forest Stealth"),
    FLAG("desertstealth", 41, 0, R, 0, "Desert Stealth"),
    FLAG("snowstealth", 56, 0, R, 0, "Snow Stealth"),
    FLAG("invisible", 22, 0, BE, 0, "Invisible"),
    FLAG("unaging", 54, 0, BE, 0, "Unaging"),
    FLAG("lucky", 48, 0, BE, 0, "Lucky"),
    FLAG("immortal", 20, 0, BE, 0, "Immortal"),
    FLAG("berserker", 40, 0, R, 0, "Berserker"),
    FLAG("invul", 32, 0, R, 0, "Invulnerability"),
    FLAG("nonmaginvul", 49, 0, R, 0, "Non-Magical Invulnerability"),
    FLAG("combatcaster", 19, 0, R, 0, "Combat Caster"),
    FLAG_LINE("Fire Resistance (100)", 0, BM_FIRE_RES, "Fire Resistance", "Fire Resistance 100"),
    FLAG_LINE("Cold Resistance (100)", 1, BM_COLD_RES, "Cold Resistance", "Cold Resistance 100"),
    FLAG_LINE("Poison Resistance (100)", 2, BM_POISON_RES, "Poison Resistance", "Poison Resistance 100"),
    FLAG_LINE("Shock Resistance (100)", 15, BM_SHOCK_RES, "Shock Resistance", "Shock Resistance 100"),
    // ---- Moves ----
    MOVE("flying", 0, 0, R, 0, "Flying"),
    MOVE("float", 7, 0, R, 0, "Floating"),
    MOVE("water", 6, 0, BE, 0, "Amphibian"),
    MOVE("swamp", 5, 0, R, 0, "Swamp Move"),
    MOVE("mountain", 8, 0, R, 0, "Mountain Move"),
    MOVE("desert", 10, 0, R, 0, "Desert Move"),
    MOVE("snow", 37, 0, R, 0, "Snow Move"),
    MOVE("wall", 34, 0, R, 0, "Wall Climbing"),
    MOVE("passwall", 32, 0, R, 0, "Passwall"),
    MOVE("tunnel", 42, 0, R, 0, "Tunneling"),
    // ---- Double damage ----
    HIT("Double damage", -1),
    HIT("Double damage vs undead", 4),
    HIT("Double damage vs demons", 33),
    HIT("Double damage vs animals", 11),
    HIT("Double damage vs humans", 3),
};
#undef ABILITY
#undef HAS
#undef FLAG
#undef FLAG_LINE
#undef MOVE
#undef HIT
#undef R
#undef RA
#undef RN
#undef BE
#undef CA
#undef CAA
#define BLESS_EFFECT_COUNT ((int)(sizeof BLESS_EFFECTS / sizeof BLESS_EFFECTS[0]))

static const struct { const char *name, *why; } BLESS_LEFT_OUT[] = {
    {"shield", "deployment_reads_monster"}, {"largeshield", "deployment_reads_monster"}, {"magicshield", "deployment_reads_monster"},
    {"ethereal", "soulless_form_reads_monster"}, {"teleport", "battle_blink_reads_monster"}, {"holy", "is_what_takes_blessings"},
};

static int blessEffectQuoted(int e) { return strpbrk(BLESS_EFFECTS[e].name, " ABCDEFGHIJKLMNOPQRSTUVWXYZ") != NULL; }

static const struct { const char *label, *name; } BLESS_OLD_LABELS[] = {
    {"Hit Points", "hp"}, {"Protection", "protection"}, {"Armor", "armor"}, {"Range Bonus", "rangebonus"}, {"Combat Caster", "combatcaster"},
};

static int blessEffectNamed(const char *name, int quoted) {
    for (size_t i = 0; quoted && i < sizeof BLESS_OLD_LABELS / sizeof BLESS_OLD_LABELS[0]; i++)
        if (!strcasecmp(BLESS_OLD_LABELS[i].label, name)) name = BLESS_OLD_LABELS[i].name, quoted = 0;
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++)
        if (blessEffectQuoted(e) == quoted && (quoted ? !strcasecmp(BLESS_EFFECTS[e].name, name) : !strcmp(BLESS_EFFECTS[e].name, name))) return e;
    return -1;
}

static int blessWindowKnows(int id) {
    for (size_t i = 0; i < sizeof BLESS_WINDOW_IDS / sizeof BLESS_WINDOW_IDS[0]; i++)
        if (BLESS_WINDOW_IDS[i] == id) return 1;
    return 0;
}
