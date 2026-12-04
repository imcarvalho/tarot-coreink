#pragma once

struct Card {
  const char* numeral;
  const char* name;
  const char* upright;
  const char* reversed;
};

// The full deck, in the same order as the images in art/rws (00-77).
// Major Arcana first, then Wands, Cups, Swords and Pentacles (Ace to King).
inline const Card DECK[] = {  // inline: one copy shared by every file
  {"0",     "THE FOOL",           "beginnings, leap of faith, freedom", "reckless, hesitant, naive"},
  {"I",     "THE MAGICIAN",       "will, skill, making it real",         "trickery, untapped talent"},
  {"II",    "THE HIGH PRIESTESS", "intuition, mystery, inner voice",    "secrets, disconnect, noise"},
  {"III",   "THE EMPRESS",        "abundance, care, creativity",        "dependence, creative block"},
  {"IV",    "THE EMPEROR",        "structure, authority, stability",    "rigidity, control, chaos"},
  {"V",     "THE HIEROPHANT",     "tradition, teaching, belonging",     "rebellion, dogma, new paths"},
  {"VI",    "THE LOVERS",         "union, choice, alignment",           "imbalance, doubt, misalignment"},
  {"VII",   "THE CHARIOT",        "willpower, drive, victory",          "scattered force, no direction"},
  {"VIII",  "STRENGTH",           "courage, patience, gentle power",    "self-doubt, raw emotion"},
  {"IX",    "THE HERMIT",         "solitude, reflection, guidance",     "isolation, withdrawal"},
  {"X",     "WHEEL OF FORTUNE",   "cycles, change, fate",               "resistance, stuck in loops"},
  {"XI",    "JUSTICE",            "truth, fairness, consequence",       "dishonesty, imbalance"},
  {"XII",   "THE HANGED MAN",     "pause, surrender, new view",         "stalling, indecision"},
  {"XIII",  "DEATH",              "endings, deep change, rebirth",            "resisting change, lingering"},
  {"XIV",   "TEMPERANCE",         "balance, moderation, patience",      "excess, impatience"},
  {"XV",    "THE DEVIL",          "attachment, temptation, shadow",     "release, breaking free"},
  {"XVI",   "THE TOWER",          "upheaval, sudden revelation",        "averted disaster, fear of change"},
  {"XVII",  "THE STAR",           "hope, renewal, calm",                "despair, lost faith"},
  {"XVIII", "THE MOON",           "dreams, illusion, intuition",        "confusion lifting, clarity"},
  {"XIX",   "THE SUN",            "joy, success, vitality",             "dimmed joy, delay"},
  {"XX",    "JUDGEMENT",          "awakening, reckoning, calling",      "self-doubt, ignoring the call"},
  {"XXI",   "THE WORLD",          "completion, wholeness, travel",      "loose ends, unfinished"},

  // Minor Arcana: Wands (fire - energy, passion, action)
  {"ACE",    "ACE OF WANDS",       "spark, inspiration, new venture",    "delays, lack of drive"},
  {"II",     "TWO OF WANDS",       "planning, vision, first steps",      "fear of the unknown, hesitation"},
  {"III",    "THREE OF WANDS",     "expansion, foresight, progress",     "setbacks, limited view"},
  {"IV",     "FOUR OF WANDS",      "celebration, home, harmony",         "tension at home, transition"},
  {"V",      "FIVE OF WANDS",      "competition, friction, rivalry",     "avoiding conflict, truce"},
  {"VI",     "SIX OF WANDS",       "victory, recognition, pride",        "self-doubt, fall from grace"},
  {"VII",    "SEVEN OF WANDS",     "standing your ground, defense",      "overwhelm, giving up"},
  {"VIII",   "EIGHT OF WANDS",     "speed, movement, news",              "delays, frustration"},
  {"IX",     "NINE OF WANDS",      "resilience, persistence, guard",     "exhaustion, paranoia"},
  {"X",      "TEN OF WANDS",       "burden, duty, hard work",            "letting go, delegating"},
  {"PAGE",   "PAGE OF WANDS",      "curiosity, enthusiasm, news",        "restless, false starts"},
  {"KNIGHT", "KNIGHT OF WANDS",    "adventure, passion, boldness",       "haste, impulsive acts"},
  {"QUEEN",  "QUEEN OF WANDS",     "confidence, warmth, courage",        "jealousy, insecurity"},
  {"KING",   "KING OF WANDS",      "vision, leadership, honor",          "arrogance, impatience"},

  // Cups (water - feelings, relationships, intuition)
  {"ACE",    "ACE OF CUPS",        "new love, compassion, flow",         "blocked feelings, emptiness"},
  {"II",     "TWO OF CUPS",        "partnership, attraction, bond",      "imbalance, broken bond"},
  {"III",    "THREE OF CUPS",      "friendship, joy, community",         "isolation, excess"},
  {"IV",     "FOUR OF CUPS",       "apathy, reflection, pause",       "renewed interest, acceptance"},
  {"V",      "FIVE OF CUPS",       "loss, grief, regret",                "healing, moving on"},
  {"VI",     "SIX OF CUPS",        "nostalgia, innocence, memories",     "stuck in the past"},
  {"VII",    "SEVEN OF CUPS",      "choices, fantasy, illusion",         "clarity, decision"},
  {"VIII",   "EIGHT OF CUPS",      "walking away, seeking more",         "fear of leaving, drifting"},
  {"IX",     "NINE OF CUPS",       "wishes, contentment, pleasure",      "smugness, unmet wishes"},
  {"X",      "TEN OF CUPS",        "harmony, family, fulfillment",       "disconnect, broken home"},
  {"PAGE",   "PAGE OF CUPS",       "dreams, sensitivity, message",       "moodiness, immaturity"},
  {"KNIGHT", "KNIGHT OF CUPS",     "romance, charm, invitation",         "moodiness, unrealistic hopes"},
  {"QUEEN",  "QUEEN OF CUPS",      "empathy, care, intuition",           "clinging, overwhelm"},
  {"KING",   "KING OF CUPS",       "emotional balance, calm",            "control, volatility"},

  // Swords (air - mind, truth, conflict)
  {"ACE",    "ACE OF SWORDS",      "clarity, truth, breakthrough",       "confusion, clouded mind"},
  {"II",     "TWO OF SWORDS",      "stalemate, hard choice",             "indecision, information overload"},
  {"III",    "THREE OF SWORDS",    "heartbreak, sorrow, grief",          "recovery, forgiveness"},
  {"IV",     "FOUR OF SWORDS",     "rest, recovery, retreat",            "burnout, no rest"},
  {"V",      "FIVE OF SWORDS",     "conflict, hollow victory",           "making peace, regret"},
  {"VI",     "SIX OF SWORDS",      "transition, moving on, calm",        "unfinished business, resistance"},
  {"VII",    "SEVEN OF SWORDS",    "strategy, stealth, deception",       "confession, coming clean"},
  {"VIII",   "EIGHT OF SWORDS",    "restriction, feeling trapped",       "release, new perspective"},
  {"IX",     "NINE OF SWORDS",     "anxiety, worry, sleepless nights",   "hope, facing fears"},
  {"X",      "TEN OF SWORDS",      "endings, rock bottom",               "recovery, rising again"},
  {"PAGE",   "PAGE OF SWORDS",     "curiosity, new ideas, vigilance",    "gossip, scattered thoughts"},
  {"KNIGHT", "KNIGHT OF SWORDS",   "ambition, action, speed",            "reckless, rushing in"},
  {"QUEEN",  "QUEEN OF SWORDS",    "honesty, clear boundaries",          "coldness, bitterness"},
  {"KING",   "KING OF SWORDS",     "intellect, authority, truth",        "misused power, cruelty"},

  // Pentacles (earth - work, money, body, home)
  {"ACE",    "ACE OF PENTACLES",   "opportunity, prosperity, seed",      "missed chance, poor planning"},
  {"II",     "TWO OF PENTACLES",   "balance, juggling, adaptability",    "overloaded, disorder"},
  {"III",    "THREE OF PENTACLES", "teamwork, craft, learning",          "poor teamwork, mediocrity"},
  {"IV",     "FOUR OF PENTACLES",  "saving, security, control",          "greed, letting go"},
  {"V",      "FIVE OF PENTACLES",  "hardship, scarcity, worry",          "recovery, help arrives"},
  {"VI",     "SIX OF PENTACLES",   "generosity, giving, sharing",        "strings attached, debt"},
  {"VII",    "SEVEN OF PENTACLES", "patience, long view, harvest",       "impatience, wasted effort"},
  {"VIII",   "EIGHT OF PENTACLES", "diligence, skill, mastery",          "nitpicking, no focus"},
  {"IX",     "NINE OF PENTACLES",  "abundance, luxury, independence",   "overwork, hollow success"},
  {"X",      "TEN OF PENTACLES",   "legacy, wealth, family",             "family trouble, instability"},
  {"PAGE",   "PAGE OF PENTACLES",  "study, ambition, new skill",         "delay, no progress"},
  {"KNIGHT", "KNIGHT OF PENTACLES","routine, reliability, effort",       "boredom, stagnation"},
  {"QUEEN",  "QUEEN OF PENTACLES", "nurturing, practical, grounded",     "smothering, self-neglect"},
  {"KING",   "KING OF PENTACLES",  "security, abundance, discipline",    "greed, stubbornness"},
};

static constexpr int CARD_COUNT = sizeof(DECK) / sizeof(DECK[0]);
