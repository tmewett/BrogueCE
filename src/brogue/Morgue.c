
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include <time.h>
#include <stdint.h>


#define U_MIDDLE_DOT  0x00b7
#define U_FOUR_DOTS  0x2237
#define U_DIAMOND  0x25c7
#define U_FLIPPED_V  0x22CF
#define U_ARIES  0x2648
#define U_ESZETT  0x00df
#define U_ANKH  0x2640
#define U_MUSIC_NOTE  0x266A
#define U_CIRCLE  0x26AA
#define U_LIGHTNING_BOLT  0x03DF
#define U_FILLED_CIRCLE  0x25cf
#define U_NEUTER  0x26b2
#define U_U_ACUTE  0x00da
#define U_CURRENCY 0x00A4
#define U_UP_ARROW  0x2191
#define U_DOWN_ARROW  0x2193
#define U_LEFT_ARROW  0x2190
#define U_RIGHT_ARROW  0x2192
#define U_OMEGA  0x03A9
#define U_CIRCLE_BARS  0x29F2
#define U_FILLED_CIRCLE_BARS  0x29F3
#define U_LEFT_TRIANGLE 0x1F780

// Ignore time steps larger than this (seconds)
#define MAX_TIME_STEP (60*60)

#define MAX_ITEM_RECORDS (26 + NUMBER_WEAPON_KINDS + NUMBER_ARMOR_KINDS + NUMBER_STAFF_KINDS + NUMBER_WAND_KINDS + NUMBER_RING_KINDS + NUMBER_POTION_KINDS + NUMBER_SCROLL_KINDS + NUMBER_CHARM_KINDS)

typedef struct itemUseRecord {
    struct item *theItem; // Maybe NULL if the item was destroyed?  Probaby ignore it, the pointer is unlikely to get re-used.
    short category;
    short kind;

    long timesUsed; // read, drank, activated (MAYBE: keep stats per depth?) -- roll up stats for potions/scrolls
    long timesEquipped; // armor, weapon, ring (MAYBE: keep stats per depth?)
} itemUseRecord;

typedef struct morgueFile {
    // Permanent (TODO: Needs to be added to the recording headers)
    long dateStarted;
    long timePlayedSec;

    // --- the rest of these are ephemeral ---

    // TODO:
    // - Runics discovered, triggered
    // - List of reward rooms
    // - Set of items chosen
    // - starveDamage
    // - turnsHallucinated
    // - turnsConfused
    // - foodSpawned
    // - natural healing
    // - fire damage
    // - chasm fall damage (times fallen)
    // - poison gas damage
    // - Items stolen?
    // - Items thrown?
    // - Thrown-weapon damage?
    // - Allies

    // Voluntary challenges
    //     You used a wielded weapon 16528 times.
    //     You read items or engraved 927 times.
    //     You put on armor 1476 times.
    //     You polymorphed 30385 items.
    //     You changed form 3 times.
    //     ... reward rooms?
    //     ... vaults?
    //     ... returned items to vaults
    // Dungeon Overview
    //   - Depth
    //   - Image? (view from memory?)
    //   - Machines
    //   - Items in vaults?
    //   - Monsters encountered?
    //   - "<-- You were here" marker where the game ended
    // - Score calculation?
    // - Histogram of monsters met/killed per depth (like the brogue wiki monster chart?)
    // - Heatmap of each depth; movement location (hotter where player spent more time), locations where monsters received damage, locations where player received damage, item locations?, item-use locations?
    // - Analysis of build: item synergies, chance to kill X/Y creature?, health gain, monster attack miss chance?, maneuverability, teleport, stealth/invis, obs/tun, ally, etc.
    // - Enchanting wisdom ring vs enchanting staffs


    time_t lastTimestamp;
    
    // Combat and Damage Stats
    long nonCombatDamage;
    long playerAttacksAttempted;
    long playerAttacksHit;
    long monsterAttacksAttempted;
    long monsterAttacksHit;
    short monsterNumKilled[NUMBER_MONSTER_KINDS];
    int monsterDamageToPlayer[NUMBER_MONSTER_KINDS];
    int playerDamageToMonster[NUMBER_MONSTER_KINDS];

    short maxStrength;

    // ring bonuses:
    short clairvoyance;
    short stealthBonus;
    short regenerationBonus;
    short lightMultiplier;
    short awarenessBonus;
    short transference;
    short wisdomBonus;
    short reaping;

    struct itemUseRecord itemRecords[MAX_ITEM_RECORDS];
} morgueFile;

morgueFile morgue;

static unsigned int glyphToUnicode(enum displayGlyph glyph) {
    if (glyph < 128) return glyph;

    switch (glyph) {
        case G_UP_ARROW: return U_UP_ARROW;
        case G_DOWN_ARROW: return U_DOWN_ARROW;
        case G_POTION: return '!';
        case G_GRASS: return '"';
        case G_WALL: return '#';
        case G_DEMON: return '&';
        case G_OPEN_DOOR: return '\'';
        case G_GOLD: return '*';
        case G_CLOSED_DOOR: return '+';
        case G_RUBBLE: return ',';
        case G_KEY: return '-';
        case G_BOG: return '~';
        case G_CHAIN_TOP_LEFT:
        case G_CHAIN_BOTTOM_RIGHT:
            return '\\';
        case G_CHAIN_TOP_RIGHT:
        case G_CHAIN_BOTTOM_LEFT:
            return '/';
        case G_CHAIN_TOP:
        case G_CHAIN_BOTTOM:
            return '|';
        case G_CHAIN_LEFT:
        case G_CHAIN_RIGHT:
            return '-';
        case G_FOOD: return ';';
        case G_UP_STAIRS: return '<';
        case G_VENT: return '=';
        case G_DOWN_STAIRS: return '>';
        case G_PLAYER: return '@';
        case G_BOG_MONSTER: return 'B';
        case G_CENTAUR: return 'C';
        case G_DRAGON: return 'D';
        case G_FLAMEDANCER: return 'F';
        case G_GOLEM: return 'G';
        case G_TENTACLE_HORROR: return 'H';
        case G_IFRIT: return 'I';
        case G_JELLY: return 'J';
        case G_KRAKEN: return 'K';
        case G_LICH: return 'L';
        case G_NAGA: return 'N';
        case G_OGRE: return 'O';
        case G_PHANTOM: return 'P';
        case G_REVENANT: return 'R';
        case G_SALAMANDER: return 'S';
        case G_TROLL: return 'T';
        case G_UNDERWORM: return 'U';
        case G_VAMPIRE: return 'V';
        case G_WRAITH: return 'W';
        case G_ZOMBIE: return 'Z';
        case G_ARMOR: return '[';
        case G_STAFF: return '/';
        case G_WEB: return ':';
        case G_MOUND: return 'a';
        case G_BLOAT: return 'b';
        case G_CENTIPEDE: return 'c';
        case G_DAR_BLADEMASTER: return 'd';
        case G_EEL: return 'e';
        case G_FURY: return 'f';
        case G_GOBLIN: return 'g';
        case G_IMP: return 'i';
        case G_JACKAL: return 'j';
        case G_KOBOLD: return 'k';
        case G_MONKEY: return 'm';
        case G_PIXIE: return 'p';
        case G_RAT: return 'r';
        case G_SPIDER: return 's';
        case G_TOAD: return 't';
        case G_BAT: return 'v';
        case G_WISP: return 'w';
        case G_PHOENIX: return 'P';
        case G_ALTAR: return '|';
        case G_LIQUID: return '~';
        case G_FLOOR: return U_MIDDLE_DOT;
        case G_CHASM: return U_FOUR_DOTS;
        case G_TRAP: return U_DIAMOND;
        case G_FIRE: return U_FLIPPED_V;
        case G_FOLIAGE: return U_ARIES;
        case G_AMULET: return U_ANKH;
        case G_SCROLL: return U_MUSIC_NOTE;
        case G_RING: return U_CIRCLE;
        case G_WEAPON: return U_UP_ARROW;
        case G_GEM: return U_FILLED_CIRCLE;
        case G_TOTEM: return U_NEUTER;
        case G_GOOD_MAGIC: return U_FILLED_CIRCLE_BARS;
        case G_BAD_MAGIC: return U_CIRCLE_BARS;
        case G_DOORWAY: return U_OMEGA;
        case G_CHARM: return U_LIGHTNING_BOLT;
        case G_WALL_TOP: return '#';
        case G_DAR_PRIESTESS: return 'd';
        case G_DAR_BATTLEMAGE: return 'd';
        case G_GOBLIN_MAGIC: return 'g';
        case G_GOBLIN_CHIEFTAN: return 'g';
        case G_OGRE_MAGIC: return 'O';
        case G_GUARDIAN: return U_ESZETT;
        case G_WINGED_GUARDIAN: return U_ESZETT;
        case G_EGG: return U_FILLED_CIRCLE;
        case G_WARDEN: return 'Y';
        case G_DEWAR: return '&';
        case G_ANCIENT_SPIRIT: return 'M';
        case G_LEVER: return '/';
        case G_LEVER_PULLED: return '\\';
        case G_BLOODWORT_STALK: return U_ARIES;
        case G_FLOOR_ALT: return U_MIDDLE_DOT;
        case G_UNICORN: return U_U_ACUTE;
        case G_TURRET: return U_FILLED_CIRCLE;
        case G_WAND: return '~';
        case G_GRANITE: return '#';
        case G_CARPET: return U_MIDDLE_DOT;
        case G_CLOSED_IRON_DOOR: return '+';
        case G_OPEN_IRON_DOOR: return '\'';
        case G_TORCH: return '#';
        case G_CRYSTAL: return '#';
        case G_PORTCULLIS: return '#';
        case G_BARRICADE: return '#';
        case G_STATUE: return U_ESZETT;
        case G_CRACKED_STATUE: return U_ESZETT;
        case G_CLOSED_CAGE: return '#';
        case G_OPEN_CAGE: return '|';
        case G_PEDESTAL: return '|';
        case G_CLOSED_COFFIN: return '-';
        case G_OPEN_COFFIN: return '-';
        case G_MAGIC_GLYPH: return U_FOUR_DOTS;
        case G_BRIDGE: return '=';
        case G_BONES: return ',';
        case G_ELECTRIC_CRYSTAL: return U_CURRENCY;
        case G_ASHES: return '\'';
        case G_BEDROLL: return '=';
        case G_BLOODWORT_POD: return '*';
        case G_VINE: return ':';
        case G_NET: return ':';
        case G_LICHEN: return '"';
        case G_PIPES: return '+';
        case G_SAC_ALTAR: return '|';
        case G_ORB_ALTAR: return '|';
        case G_LEFT_TRIANGLE: return U_LEFT_TRIANGLE;

        default:
            brogueAssert(false);
            return '?';
    }
}

static char glyphToAscii(enum displayGlyph glyph) {
    unsigned int ch;

    switch (glyph) {
        case G_UP_ARROW: return '^';
        case G_DOWN_ARROW: return 'v';
        case G_FLOOR: return '.';
        case G_CHASM: return ':';
        case G_TRAP: return '%';
        case G_FIRE: return '^';
        case G_FOLIAGE: return '&';
        case G_AMULET: return ',';
        case G_SCROLL: return '?';
        case G_RING: return '=';
        case G_WEAPON: return '(';
        case G_GEM: return '+';
        case G_TOTEM: return '0'; // zero
        case G_GOOD_MAGIC: return '$';
        case G_BAD_MAGIC: return '+';
        case G_DOORWAY: return '<';
        case G_CHARM: return '7';
        case G_GUARDIAN: return '5';
        case G_WINGED_GUARDIAN: return '5';
        case G_EGG: return 'o';
        case G_BLOODWORT_STALK: return '&';
        case G_FLOOR_ALT: return '.';
        case G_UNICORN: return 'U';
        case G_TURRET: return '*';
        case G_CARPET: return '.';
        case G_STATUE: return '5';
        case G_CRACKED_STATUE: return '5';
        case G_MAGIC_GLYPH: return ':';
        case G_ELECTRIC_CRYSTAL: return '$';

        default:
            ch = glyphToUnicode(glyph);
            brogueAssert(ch < 0x80); // assert ascii
            return ch;
    }
}

void write_utf8(FILE *file, uint32_t cp) {
    unsigned char buf[4];
    size_t len = 0;

    if (cp <= 0x7F) {
        buf[0] = cp;
        len = 1;
    } else if (cp <= 0x7FF) {
        buf[0] = 0xC0 | (cp >> 6);
        buf[1] = 0x80 | (cp & 0x3F);
        len = 2;
    } else if (cp <= 0xFFFF) {
        buf[0] = 0xE0 | (cp >> 12);
        buf[1] = 0x80 | ((cp >> 6) & 0x3F);
        buf[2] = 0x80 | (cp & 0x3F);
        len = 3;
    } else if (cp <= 0x10FFFF) {
        buf[0] = 0xF0 | (cp >> 18);
        buf[1] = 0x80 | ((cp >> 12) & 0x3F);
        buf[2] = 0x80 | ((cp >> 6) & 0x3F);
        buf[3] = 0x80 | (cp & 0x3F);
        len = 4;
    }

    if (len > 0) {
        fwrite(buf, 1, len, file);
    }
}

// --------------------------------------------
// Item Use Records

static struct itemUseRecord *getItemUseRec(struct item *theItem) {
    struct itemUseRecord *unused = NULL;
    for (int i = 0; i < MAX_ITEM_RECORDS; i++) {
        struct itemUseRecord *itemRec = &morgue.itemRecords[i];
        boolean exactMatch = itemRec->theItem == theItem;
        boolean canRollUp = itemRec->category == SCROLL || itemRec->category == POTION;
        boolean slotMatch = itemRec->category == theItem->category && itemRec->kind == theItem->kind;
        if (exactMatch || (canRollUp && slotMatch)) {
            return itemRec;
        } else if (itemRec->theItem == NULL
            && itemRec->category == 0
            && itemRec->kind == 0
            && itemRec->timesEquipped == 0
            && itemRec->timesUsed == 0
            && unused == NULL) {
            unused = itemRec;
        }
    }
    // Insert it if not found
    if (unused != NULL) {
        unused->theItem = theItem;
        unused->category = theItem->category;
        unused->kind = theItem->kind;
    }
    return unused;
}

static struct itemUseRecord *getItemUseRecByCatKind(short category, short kind) {
    boolean canRollUp = category == SCROLL || category == POTION;
    if (!canRollUp) return NULL;

    struct itemUseRecord *unused = NULL;
    for (int i = 0; i < MAX_ITEM_RECORDS; i++) {
        struct itemUseRecord *itemRec = &morgue.itemRecords[i];
        if (itemRec->category == category && itemRec->kind == kind) {
            return itemRec;
        } else if (itemRec->theItem == NULL
            && itemRec->category == 0
            && itemRec->kind == 0
            && itemRec->timesEquipped == 0
            && itemRec->timesUsed == 0
            && unused == NULL) {
            unused = itemRec;
        }
    }
    // Insert it if not found
    if (unused != NULL) {
        unused->category = category;
        unused->kind = kind;
    }
    return unused;
}

void recordItemUse(struct item *theItem) {
    struct itemUseRecord *itemRec = getItemUseRec(theItem);
    if (itemRec != NULL) itemRec->timesUsed++;
}

void recordItemEquip(struct item *theItem) {
    struct itemUseRecord *itemRec = getItemUseRec(theItem);
    if (itemRec != NULL) itemRec->timesEquipped++;
}

static void ignoreItemUseRec(struct itemUseRecord *itemRec) {
    // Mark this record so it won't be found again
    if (itemRec != NULL) {
        itemRec->theItem = NULL;
        itemRec->category = 0;
        itemRec->kind = 0;
        itemRec->timesEquipped = 0;
        itemRec->timesUsed = 0;
    }
}

// --------------------------------------------
// Cheap JSON ouput

const char *categoryName(enum itemCategory category) {
    // return itemCategoryNames[category];
    switch (category) {
        case FOOD:    return "food";
        case WEAPON:  return "weapon";
        case ARMOR:   return "armor";
        case POTION:  return "potion";
        case SCROLL:  return "scroll";
        case STAFF:   return "staff";
        case WAND:    return "wand";
        case RING:    return "ring";
        case CHARM:   return "charm";
        case GOLD:    return "gold";
        case AMULET:  return "amulet";
        case GEM:     return "gem";
        case KEY:     return "key";
    }
    return "unknown";
}

static void stringField(FILE *file, const char *name, const char *value, boolean end) {
    if (end) fprintf(file, "\"%s\":\"%s\"\n", name, value);
    else     fprintf(file, "\"%s\":\"%s\",\n", name, value);
}

static void integerField(FILE *file, const char *name, long value, boolean end) {
    if (end) fprintf(file, "\"%s\":%d\n", name, value);
    else     fprintf(file, "\"%s\":%d,\n", name, value);
}

static int clr(int i) { return (clamp(i,0,100) * 0xFF)/100; }

static void replaceQuotes(char *str) {
    if (str == NULL) return;
    while (*str != 0) {
        if (*str == '"') *str = '\'';   // Replace double quotes with single quotes
        str++;
    }
}

static void outputAsciiMap(FILE *file) {
    fprintf(file, "\"mapAscii\":[,\n");
    for (short j = 0; j < DROWS; j++) {
        fprintf(file, "\"");
        for (short i=0; i<DCOLS; i++ ) {
            enum displayGlyph cellChar;
            color foreColor, backColor;
            brogueAssert(isPosInMap((pos){ i, j }));

            getCellAppearance((pos){ i, j }, &cellChar, &foreColor, &backColor);

            char ch = glyphToAscii(cellChar);
            if (ch == '\\' || ch == '\"') fprintf(file, "\\");
            fprintf(file, "%c", ch);
        }
        if (j < DROWS-1) fprintf(file, "\",\n");
        else fprintf(file, "\"\n");
    }
    fprintf(file, "],\n");
}

static void outputHtmlMap(FILE *file) {
    fprintf(file, "const htmlMap=`<span class=\"cbb\">\n");
    for (short j = 0; j < DROWS; j++) {
        fprintf(file, "<span class=\"cbb\">");
        for (short i=0; i<DCOLS; i++ ) {
            enum displayGlyph cellChar;
            color foreColor, backColor;
            brogueAssert(isPosInMap((pos){ i, j }));

            getCellAppearance((pos){ i, j }, &cellChar, &foreColor, &backColor);
            char ch = glyphToAscii(cellChar);
            unsigned int uCh = glyphToUnicode(cellChar);

            boolean fgBlack = foreColor.red == 0 && foreColor.green == 0 && foreColor.blue == 0;
            boolean bgBlack = backColor.red == 0 && backColor.green == 0 && backColor.blue == 0;
            boolean isSpace = ch == ' ';

            if (isSpace && fgBlack && bgBlack) {
                fprintf(file, "<span class=\"cbb\">&nbsp;</span>");
            } else {
                fprintf(file, "<span style=\"color: ");
                if (fgBlack) fprintf(file, "black; ");
                else         fprintf(file, "rgb(%d, %d, %d); ", clr(foreColor.red), clr(foreColor.green), clr(foreColor.blue));

                fprintf(file, "background-color: ");
                if (bgBlack) fprintf(file, "black;\">");
                else         fprintf(file, "rgb(%d, %d, %d);\">", clr(backColor.red), clr(backColor.green), clr(backColor.blue));
                
                // Escape some characters
                switch (uCh) {
                    case ' ':  fprintf(file, "&nbsp;");  break;
                    case '>':  fprintf(file, "&gt;");    break;
                    case '<':  fprintf(file, "&lt;");    break;
                    case '/':  fprintf(file, "&sol;");   break;
                    case '\\': fprintf(file, "&bsol;");  break;
                    case '&':  fprintf(file, "&amp;");   break;
                    default:   write_utf8(file, uCh); break;
                    // default:   fprintf(file, "%c", ch);  break;
                }
                fprintf(file, "</span>");
            }
        }
        fprintf(file, "</span><br/>\n");
    }
    fprintf(file, "</span>`;\n");
}

// static void outputJsonMap(FILE *file) {
//     fprintf(file, "\"mapChars\":[\n");
//     for (short j = 0; j < DROWS; j++) {
//         for (short i=0; i<DCOLS; i++ ) {
//             enum displayGlyph cellChar;
//             color foreColor, backColor;
//             brogueAssert(isPosInMap((pos){ i, j }));

//             getCellAppearance((pos){ i, j }, &cellChar, &foreColor, &backColor);

//             fprintf(file, "{");
//             integerField(file, "ch", glyphToUnicode(cellChar), false);
//             fprintf(file, "\"fg\":{");
//             integerField(file, "r", foreColor.red,   false);
//             integerField(file, "g", foreColor.green, false);
//             integerField(file, "b", foreColor.blue,  true);
//             fprintf(file, "},\"bg\":{");
//             integerField(file, "r", backColor.red,   false);
//             integerField(file, "g", backColor.green, false);
//             integerField(file, "b", backColor.blue,  true);
//             fprintf(file, "}},\n");

//         }
//     }
//     fprintf(file, "],\n");
// }

// --------------------------------------------
// Morgue API


void recordDamage(const creature *attacker, const creature *defender, int damage) {
    // Record damage in morgue file
    if (attacker == &player) {
        morgue.playerDamageToMonster[defender->info.monsterID] += damage;
    } else if (defender == &player) {
        if (attacker != NULL) {
            morgue.monsterDamageToPlayer[attacker->info.monsterID] += damage;
        } else {
            morgue.nonCombatDamage += damage;    // Record damage from non-combat sources
        }
    }
}

void recordKill(const creature *defender) {
    if (defender == &player) return; // Don't get credit for killing yourself when you die
    morgue.monsterNumKilled[defender->info.monsterID]++;
}

void clearMorgue(void) {
    memset(&morgue, '\0', sizeof(morgue));
}

void updateMorgueFile(void) {
    morgueFile *m = &morgue;

    // Add time to the play counter
    time_t now = time(NULL);
    if (now != ((time_t)-1) && now > m->lastTimestamp) {
        int delta = now - m->lastTimestamp;
        m->lastTimestamp = now;

        if (m->dateStarted == 0) m->dateStarted = now;

        // Limit step size to avoid counting time a game was saved before being reloaded
        if (delta > 0 && delta < MAX_TIME_STEP) {
            m->timePlayedSec += delta;
        }
    }

    // Keep max values
    m->maxStrength = max(m->maxStrength, rogue.strength);

    // Record max ring bonuses
    m->clairvoyance = max(m->clairvoyance, rogue.clairvoyance);
    m->stealthBonus = max(m->stealthBonus, rogue.stealthBonus);
    m->regenerationBonus = max(m->regenerationBonus, rogue.regenerationBonus);
    m->lightMultiplier = max(m->lightMultiplier, rogue.lightMultiplier);
    m->awarenessBonus = max(m->awarenessBonus, rogue.awarenessBonus);
    m->transference = max(m->transference, rogue.transference);
    m->wisdomBonus = max(m->wisdomBonus, rogue.wisdomBonus);
    m->reaping = max(m->reaping, rogue.reaping);
}


// Get a pointer to the archivedMessage the given number of entries back in history.
// Pass zero to get the entry under messageArchivePosition.
static archivedMessage *getArchivedMessage(short back) {
    return &messageArchive[(messageArchivePosition + MESSAGE_ARCHIVE_ENTRIES - back) % MESSAGE_ARCHIVE_ENTRIES];
}

#define EXTRA_CHARS 3
void saveMorgueFile(enum gameEndMode endMode, rogueHighScoresEntry *theEntry, int numGems) {
    const size_t maxSize = (DROWS+EXTRA_CHARS)*(DCOLS+EXTRA_CHARS);
    char buf[maxSize];
    FILE *file = fopen("morgueFile.html", "w");

    // ----------------
    // Prepend the morgue template

    FILE *tmpl = fopen("morgueFile.tmpl", "r");
    size_t sz;
    do {
        sz = fread(buf, 1, maxSize, tmpl);
        fwrite(buf, 1, sz, file);
    } while (sz > 0);
    fclose(tmpl);

    // ----------------
    // Generate morgue file data

    morgueFile *m = &morgue;
    fprintf(file,"const morgue = {\n");

    // ----------------
    // Version, game mode, end mode, score, description

    stringField(file,"version", rogue.versionString, false);
    integerField(file, "score", theEntry->score, false);
    stringField(file, "description", theEntry->description, false);

    switch (rogue.mode) {
        case GAME_MODE_EASY:   stringField(file, "mode", "easy",   false); break;
        case GAME_MODE_NORMAL: stringField(file, "mode", "normal", false); break;
        case GAME_MODE_WIZARD: stringField(file, "mode", "wizard", false); break;
    }

    switch (endMode) {
        case GAME_END_QUIT:    stringField(file, "endMode", "quit",     false); break;
        case GAME_END_DIED:    stringField(file, "endMode", "died",     false); break;
        case GAME_END_ASCEND:  stringField(file, "endMode", "escaped",  false); break;
        case GAME_END_MASTERY: stringField(file, "endMode", "mastered", false); break;
    }

    // ----------------
    // Basic run stats (seed, date, time played, etc)

    integerField(file, "seed", rogue.seed, false);
    integerField(file, "gold", rogue.gold, false);
    integerField(file, "goldGenerated", rogue.goldGenerated, false);
    integerField(file, "playedTurns", rogue.playerTurnNumber, false);
    integerField(file, "totalTurns", max(rogue.playerTurnNumber, rogue.absoluteTurnNumber), false);
    integerField(file, "deepestLevel", rogue.deepestLevel, false);
    integerField(file, "rewardRoomsGenerated", rogue.rewardRoomsGenerated, false);
    if (numGems > 0) integerField(file, "lumenstones", numGems, false);

    // ----------------
    // Game time/date information

    // convert date to DATE_FORMAT
    time_t now = time(NULL);

    struct tm *timeinfo = localtime(&m->dateStarted);
    strftime(buf, DCOLS, "%Y-%m-%d %H:%M:%S", timeinfo);
    stringField(file, "dateStarted", buf, false);
    integerField(file, "unixDateStarted", m->dateStarted, false);

    timeinfo = localtime(&now);
    strftime(buf, DCOLS, "%Y-%m-%d %H:%M:%S", timeinfo);
    stringField(file, "dateEnded", buf, false);
    integerField(file, "unixDateEnded", now, false);

    long secs = m->timePlayedSec;
    long hrs = (secs/(60*60));
    secs -= hrs*60*60;
    long min = (secs/60);
    secs -= min*60;

    sprintf(buf, "%d:%02d:%02d", hrs, min, secs);
    stringField(file, "playTime", buf, false);
    integerField(file, "playTimeSec", m->timePlayedSec, false);

    // ----------------
    // Map of level
    outputAsciiMap(file);

    // ----------------
    // Character stats (strength, hp, AC)
    integerField(file, "maxStrength", m->maxStrength, false);
    integerField(file, "maxHP", player.info.maxHP, false);
    integerField(file, "foodSpawned", rogue.foodSpawned, false); // (found vs. generated vs. destroyed) ?

    if (m->lightMultiplier != 1)   integerField(file, "maxLight", m->lightMultiplier, false);
    if (m->wisdomBonus != 0)       integerField(file, "maxWisdom", m->wisdomBonus, false);
    if (m->reaping != 0)           integerField(file, "maxReaping", m->reaping, false);
    if (m->stealthBonus != 0)      integerField(file, "maxStealth", m->stealthBonus, false);
    if (m->awarenessBonus != 0)    integerField(file, "maxAwareness", m->awarenessBonus, false);
    if (m->clairvoyance != 0)      integerField(file, "maxClairvoyance", m->clairvoyance, false);
    if (m->regenerationBonus != 0) integerField(file, "maxRegeneration", m->regenerationBonus, false);
    if (m->transference != 0)      integerField(file, "maxTransference", m->transference, false);

    // ----------------
    // Inventory
    // - a (unidentified)
    // - b (runic activations: 1234)

    fprintf(file, "\"inventory\":[\n");
    for(struct item *theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        fprintf(file, "{");
        struct itemUseRecord *itemRec = getItemUseRec(theItem);

        // The as-seen name of the item
        itemName(theItem, buf, true, true, NULL);
        replaceQuotes(buf); // Make it JSON friendly
        stringField(file, "description", buf, false);

        // The identified name of the item
        identify(theItem);
        itemName(theItem, buf, true, true, NULL);
        replaceQuotes(buf); // Make it JSON friendly
        stringField(file, "identified", buf, false);

        // Item stats
        integerField(file, "enchanted", theItem->timesEnchanted, false);
        integerField(file, "used", itemRec->timesUsed, false);
        integerField(file, "equipped", itemRec->timesEquipped, true);
        ignoreItemUseRec(itemRec);
        if (theItem->nextItem == NULL) fprintf(file, "}\n");
        else fprintf(file, "},\n");
    }
    fprintf(file, "],\n");

    int itemRecs = 0;
    fprintf(file, "\"lostItems\":[\n");
    for (int i = 0; i < MAX_ITEM_RECORDS; i++) {
        struct itemUseRecord *itemRec = &morgue.itemRecords[i];
        if (itemRec->theItem == NULL
            && itemRec->category == 0
            && itemRec->kind == 0)
            continue;

        itemRecs++;
        fprintf(file, "{");
        if (itemRec->category & (ARMOR | CHARM | FOOD | POTION | RING | SCROLL | STAFF | WAND | WEAPON)) {
            stringField(file, "category", categoryName(itemRec->category), false);
            stringField(file, "kind", tableForItemCategory(itemRec->category)[itemRec->kind].name, false);
            integerField(file, "used", itemRec->timesUsed, true);
        } else {
            // Keys, gold, amulet, gems
            switch (itemRec->category) {
                case KEY:
                    stringField(file, "category", "key", false);
                    stringField(file, "kind", keyTable[itemRec->kind].name, false);
                    integerField(file, "used", itemRec->timesUsed, true);
                    break;
                default:
                    stringField(file, "category", "unknown", false);
                    stringField(file, "kind", "unknown", true);
                    break;
            }
        }
        if (i == MAX_ITEM_RECORDS-1) fprintf(file, "}\n");
        else fprintf(file, "},\n");
    }
    fprintf(file, "],\n");


    // ----------------
    // Item statistics
    // TODO: Maybe record number created vs number found vs number used vs number destroyed (eg. lava, burn scroll, smash potion)?
    fprintf(file, "\"meteredItems\":[\n");
    for (int i = 0; i < gameConst->numberMeteredItems; i++) {
        meteredItemGenerationTable *t = &meteredItemsGenerationTable[i];

        // TODO: Maybe just count all types of items?
        // TODO: Maybe mark count per level?
        int num = rogue.meteredItems[i].numberSpawned;
        if (num <= 0) continue;

        fprintf(file, "{");
        stringField(file, "category", categoryName(t->category), false);
        stringField(file, "kind", tableForItemCategory(t->category)[t->kind].name, false);
        integerField(file, "spawned", num, true);
        if (i == gameConst->numberMeteredItems-1) fprintf(file, "}\n");
        else fprintf(file, "},\n");
    }
    fprintf(file, "],\n");

    // Monsters killed
    // - 12 a (weapon damage, magic damage, insta-kill/lava/quietus)
    // - 34 b (negated, polymorphed, mutated)
    int totalKilled = 0;
    long damageFromMonsters = 0;
    long damageToMonsters = 0;
    fprintf(file, "\"monsters\":[\n");
    for (int i = 1; i < NUMBER_MONSTER_KINDS; i++) {
        int kills = m->monsterNumKilled[i];
        if (kills > 0 || m->playerDamageToMonster[i] > 0 || m->monsterDamageToPlayer[i] > 0) {
            fprintf(file, "{");
            stringField(file, "name", monsterCatalog[i].monsterName, false);
            integerField(file, "killed", kills, false);
            integerField(file, "damageTo", m->playerDamageToMonster[i], false);
            integerField(file, "damageFrom", m->monsterDamageToPlayer[i], true);
            fprintf(file, "},\n");
            totalKilled += kills;
            damageFromMonsters += m->monsterDamageToPlayer[i];
            damageToMonsters += m->playerDamageToMonster[i];
        }
    }
    fprintf(file, "],\n");

    integerField(file, "monstersKilled", totalKilled, false);
    integerField(file, "damageFromMonsters", damageFromMonsters, false);
    integerField(file, "damageToMonsters", damageToMonsters, false);
    integerField(file, "nonCombatDamage", m->nonCombatDamage, false);

    // ----------------
    // Feats
    int feats = 0;
    fprintf(file, "\"feats\":[\n");
    for (int i = 0; i < gameConst->numberFeats; i++) {
        if (rogue.featRecord[i] && !featTable[i].initialValue) {
            fprintf(file, "{");
            fprintf(file, "name", featTable[i].name);
            fprintf(file, "description", featTable[i].description);
            fprintf(file, "},\n");
            feats++;
        }
    }
    fprintf(file, "],\n");

    // ----------------
    // Recent message archive
    fprintf(file, "\"messages\":[\n");
    for (int i = 20; i >= 1; i--) {
        archivedMessage *archiveEntry = getArchivedMessage(i);
        if (archiveEntry->turn == 0) continue;
        fprintf(file, "{");
        if (archiveEntry->count > 1) {
            integerField(file, "count", archiveEntry->count, false);
        }
        integerField(file, "turn", archiveEntry->turn, false);
        stringField(file, "message", archiveEntry->message, true);
        if (i > 1) fprintf(file, "},\n");
        else       fprintf(file, "}\n");
    }
    fprintf(file, "],\n");


    // ----------------
    // Done!
    fprintf(file, "}\n");
    outputHtmlMap(file);
    fprintf(file, "</script>\n</div>\n</body>\n</html>\n");
    fclose(file);
}

