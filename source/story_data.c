#include "game.h"
#include "story_data.h"
#include <stddef.h>

/* =====================================================================
 * BOOK 1: THE MIDNIGHT MAP AND THE MOSS GUARDIAN
 * ===================================================================== */

static const StoryBeat s_ch1_beats[] = {
    { "NARRATOR",
      "Past bedtime, a silver firefly flickered outside the porch window. Down by the mossy patio stones lay a tightly rolled parchment tied with green vine.", 0 },
    { "WALKER",
      "Psst, Robert! Buttercup found something glowing under the stone! It's humming like a tiny music box.", 0 },
    { "ROBERT",
      "Look at the corners -- they're drawn in starlight! Rem just hopped onto my backpack, so he knows this is going to be a real adventure.", 0 },
    { "BUTTERCUP",
      "Woof! *sniff-sniff* (Her tail thumps a drumbeat against the patio as glowing midnight fog drifts across the blank ink.)", 0 },
    { "NARRATOR",
      "Beneath the swirl of silver mist, tiny landmarks are starting to wake up: pools, singing rivers, crystal trees, and a wide starlit sea.", 0 }
};

static const StoryTask s_ch1_task = {
    "Wipe away the Midnight Fog to reveal the glowing map!",
    "WIPE THE FOG",
    3,
    "WALKER",
    "Whoa! Every trail lit up in emerald ink! The Midnight Map is pointing straight toward Whispering Moss Pool!",
    3
};

static const StoryBeat s_ch2_beats[] = {
    { "NARRATOR",
      "At the heart of Whispering Moss Pool, a round boulder piled high with emerald moss gave a rumbling sigh and slowly blinked open two warm amber eyes.", 0 },
    { "BRAMBLE",
      "Hrrrm... well now. Pajama explorers on a midnight breeze. I am Bramble, Moss Guardian of the Pool, and the realm's lanterns are growing dim.", 0 },
    { "ROBERT",
      "Do you live right inside the waterfall? Your mossy beard has tiny glowing fireflies tucked inside it!", 0 },
    { "BRAMBLE",
      "Hrrrm... a sleepy guardian needs a snack before he can guide brave travelers. Toss a handful of glow-berries into my stone lantern bowl.", 0 },
    { "REM",
      "Purrr-mrrrow! (Rem taps Bramble's big mossy nose gently with one soft paw, then settles back across Robert's shoulder.)", 0 }
};

static const StoryTask s_ch2_task = {
    "Toss glowing moss-berries into Bramble's lantern bowl!",
    "FEED BRAMBLE",
    3,
    "BRAMBLE",
    "Hrrrm... delicious! Strength returns to the roots! Your whole crew is healed -- now follow the east fork to the Gem-Beetle!",
    0
};

static const StoryBeat s_ch3_beats[] = {
    { "NARRATOR",
      "Near the eastern crossing, the ground hummed like a cello. A Giant Gem-Beetle with emerald-and-sapphire wings unfolded politely across the fork.", 0 },
    { "GEM-BEETLE",
      "Click-chime, little travelers! Two roads lead onward from Moss Hollow to the Chiming Streams beneath Whispering Ridge.", 0 },
    { "WALKER",
      "One winds high along the stars, and the other dives down under the giant glowing roots. Which way should we take?", 0 },
    { "BRAMBLE",
      "Hrrrm... both paths reach the silver river, boys, yet every road leaves a different song upon your Midnight Map. Choose with care.", 0 }
};

static const StoryChoice s_ch3_choice = {
    "WHICH TRAIL DO YOU TRUST TO CHIMING STREAMS?",
    "STARLIGHT HIGH PATH  (Open ridge & sky chimes)",
    "GLOWING ROOT TUNNEL  (Secret mossy underground)",
    "GEM-BEETLE",
    "Click-chime! A bold choice! The Starlight High Path gifts you bright ridge shards and opens the way East to Chiming Streams!",
    "GEM-BEETLE",
    "Click-chime! A clever choice! The Glowing Root Tunnel whispers old river secrets, shares bonus shards, and opens the way East!",
    1,
    20,
    25
};

static const StoryBeat s_ch4_beats[] = {
    { "NARRATOR",
      "Down beneath the roots of Whispering Ridge, the Midnight Map glowed softly in Walker's hands, revealing a winding silver river.", 0 },
    { "NARRATOR",
      "Your climb along the Starlight High Path rewarded you with a crystal breeze -- and from above you spotted the river lanterns twinkling below!", 1 },
    { "NARRATOR",
      "Sneaking through the Glowing Root Tunnel let you hear the river's bell melody long before the silver water came into view!", 2 },
    { "WALKER",
      "Look, Robert! The stepping stones are lighting up like little lanterns right across the water!", 0 },
    { "ROBERT",
      "And listen -- every time water splashes them, they ring like bells! Even Rem's whiskers are bouncing to the beat!", 0 },
    { "BRAMBLE",
      "Hrrrm... these are the Singing Stones of the Deep Tunnel. Step in rhythm, little explorers, and the water will carry us safely across.", 0 },
    { "NARRATOR",
      "Buttercup trotted right onto the first mossy stone with a happy bark, while Rem perched high on Robert's backpack with a steady rumble-box purr.", 0 }
};

static const StoryTask s_ch4_task = {
    "Hop across all 4 Singing Stones in rhythm -- then echo the river chime!",
    "HOP STONES",
    4,
    "NARRATOR",
    "Ding-dong-chime! All four stones glow gold and bridge the stream! The underground river hums a soft lullaby toward the Crystal Flower Forest.",
    1
};

static const StoryBeat s_ch5_beats[] = {
    { "NARRATOR",
      "Beyond the tunnel, the trail opened into a forest of tall crystal flowers that shimmered like stained glass under the midnight stars.", 0 },
    { "NARRATOR",
      "Suddenly, a low howl echoed from the cliffside shadows. A prickly Briar-Wolf stepped onto the path, guarding a glowing silver feather.", 0 },
    { "ROBERT",
      "Don't be scared, Buttercup! Look at his paw -- he's got a tangled iron-weed thorn stuck right between his pads!", 0 },
    { "WALKER",
      "Bramble, can your moss-chime calm him down while we help him get it out?", 0 },
    { "BRAMBLE",
      "Hrrrm... steady now, old Briar-Wolf. Friends of the forest bring no harm.", 0 }
};

static const StoryChoice s_ch5_choice = {
    "HOW DO YOU CALM THE BRIAR-WOLF?",
    "BRAMBLE'S MOSS-CHIME  (Gentle bell song)",
    "BUTTERCUP'S SNACK SHARE  (Brave puppy woof)",
    "BRIAR-WOLF",
    "*soft rrrr-whine* The moss-chime soothes the wolf's ears while Buttercup licks his nose. Now gently untangle the iron-weed thorn!",
    "BRIAR-WOLF",
    "*happy snuffle* Buttercup nudges a bedtime biscuit forward and bows low! The wolf's leafy tail thumps once -- time to pull the thorn!",
    2,
    20,
    25
};

static const StoryTask s_ch5_task = {
    "Untangle the iron-weed thorn from the Briar-Wolf's paw!",
    "HELP BRIAR-WOLF",
    3,
    "NARRATOR",
    "The Briar-Wolf purrs like a giant puppy, wags his leafy tail, and nudges the protective Silver Feather right into Walker's hand!",
    0
};

static const StoryBeat s_ch6_beats[] = {
    { "NARRATOR",
      "At the edge of the Starlit Sea, the water sparkled like spilled stardust. Gentle turquoise waves curled past mossy driftwood and tiny glowing shells.", 0 },
    { "NARRATOR",
      "Then the tide parted smoothly -- a giant mossy sea turtle rose to the shore with lantern-barns glowing gently along its wide curved shell!", 0 },
    { "WALKER",
      "Whoa! Look how wide his shell is! There's room for all of us -- even Bramble!", 0 },
    { "ROBERT",
      "Climb aboard, Buttercup! Hang on tight, Rem! The Silver Feather is sparkling right toward the harbor!", 0 },
    { "BRAMBLE",
      "Hrrrm... the Great Shell-Voyager knows the currents well. Guide him smoothly across the Starlit Sea to the Outpost of the Whispering Stones.", 0 }
};

static const StoryTask s_ch6_task = {
    "Raise your lanterns in rhythm to steer the Great Shell-Voyager!",
    "RIDE THE TIDE",
    3,
    "SHELL-VOYAGER",
    "Hooooom... smooth sailing, little captains. Ahead glows the harbor arch of the Outpost of the Whispering Stones!",
    3
};

static const StoryBeat s_ch7_beats[] = {
    { "NARRATOR",
      "On the far rim of Sea Turtle Coast rose a circle of tall ancient pillars: the Outpost of the Whispering Stones, silent and waiting in silver mist.", 0 },
    { "BRAMBLE",
      "Hrrrm... hold the Golden Stone high, Walker. When the feather and stone sing together, the harbor wakes again.", 0 },
    { "WALKER",
      "Ready, Robert? Three, two, one -- let's wake the whole Starlit Sea!", 0 },
    { "ROBERT",
      "My Minecraft PJs are officially glowing! Buttercup, give us your biggest adventure bark!", 0 }
};

static const StoryTask s_ch7_task = {
    "Place the Golden Stone into the Outpost pillar!",
    "WAKE OUTPOST",
    3,
    "NARRATOR",
    "Golden light ripples across the Starlit Sea -- the Outpost awakens! Yet beyond the west gate, a cold clang echoes: BOOK 2, HOWLING PASS, calls!",
    3
};

/* =====================================================================
 * BOOK 2: HOWLING PASS (FRONTIER FARMSTEAD)
 * ===================================================================== */

static const StoryBeat s_ch8_beats[] = {
    { "NARRATOR",
      "Past the western portal, Frontier Farmstead stretched beneath crisp mountain stars. Lanterns swung hard in a sudden gust off Howling Pass.", 0 },
    { "WALKER",
      "Whoa -- feel that wind? Something up on the mountain is blowing way harder than normal.", 0 },
    { "ROBERT",
      "Look at the old mechanical farm harvester parked by the ravine! A loose plank bridge is keeping it from clearing the snow trail!", 0 },
    { "BRAMBLE",
      "Hrrrm... mend the bridge first, young builders. Strong timber steadies even the boldest road ahead.", 0 }
};

static const StoryTask s_ch8_task = {
    "Hammer the loose bridge planks beside the mechanical harvester!",
    "FIX BRIDGE",
    4,
    "NARRATOR",
    "Clank-thunk-chime! The bridge holds rock-solid! With a friendly chug, the harvester rolls forward and lights the path to the ridge chimes!",
    2
};

static const StoryBeat s_ch9_beats[] = {
    { "NARRATOR",
      "Silver ice-bells dangled across the barn eaves and mountain gate, swinging wildly out of tune whenever the frost wind rushed down the ridge.", 0 },
    { "WALKER",
      "Hey, those sound just like the Singing Stones from Chiming Streams -- only chilly and frosty!", 0 },
    { "ROBERT",
      "If we ring them in a calm steady chord, maybe the blizzard won't sound so grumpy anymore!", 0 },
    { "REM",
      "Mrrp! (Rem bats at a frost-crystal swinging near his nose and watches blue sparks drift across the wooden fence.)", 0 }
};

static const StoryTask s_ch9_task = {
    "Ring the 3 Hail Chimes in harmony to calm the ridge wind!",
    "RING CHIMES",
    3,
    "NARRATOR",
    "Brrr-ding-looom! A warm crystal note echoes up the valley, opening the iron door of Flint's Frozen Forge!",
    0
};

static const StoryBeat s_ch10_beats[] = {
    { "NARRATOR",
      "Inside the glowing archway stood the Frozen Forge, where warm-hearted blacksmith Flint rubbed frost from his soot-streaked gloves.", 0 },
    { "FLINT",
      "Har! Pajama explorers! Good timing -- Grumble-Tooth the Frost-Troll is howling up a blizzard, and my forge coals are nearly cold!", 0 },
    { "FLINT",
      "Pump these bellows good and steady. Stoke the Frozen Forge back to amber, and I've got something grand for your crew!", 0 },
    { "BUTTERCUP",
      "Woof-woof! (Buttercup wags eagerly near the warm stones while keeping her nose carefully back from the dancing sparks.)", 0 }
};

static const StoryTask s_ch10_task = {
    "Pump the bellows to stoke the Frozen Forge back to life!",
    "STOKE FORGE",
    3,
    "FLINT",
    "WHOOSH! Now THAT is a cozy forge! Take these two gleaming brass lantern-helmets -- Deep Ice Divers ready for the Bridge of Ice and Iron!",
    2
};

static const StoryBeat s_ch11_beats[] = {
    { "NARRATOR",
      "With the Frozen Forge roaring warmly behind them, Walker and Robert stepped onto the Bridge of Ice and Iron in their brass lantern-helmets.", 0 },
    { "FLINT",
      "Grumble-Tooth lost his favorite giant skipping stone beneath the frozen lake here. Find that stone, and he'll quiet his blizzard for good!", 0 },
    { "WALKER",
      "Deep Ice Divers ready! Let's check the clear ice pool right beside the bridge railing!", 0 },
    { "ROBERT",
      "I see it! Right down by the glowing blue pebbles -- it's as big as a wagon wheel and sparkles like moonstone!", 0 }
};

static const StoryChoice s_ch11_choice = {
    "HOW DO YOU REACH THE SKIPPING STONE?",
    "HEAVE THE ROPE WITH BRAMBLE  (Steady pull)",
    "LET BUTTERCUP & REM SPOT IT  (Clever loop)",
    "WALKER",
    "Everyone on the line! Bramble plants his mossy heels -- one, two, three, HEAVE!",
    "ROBERT",
    "Rem watches the ripples and Buttercup nudges the loop right under the stone! Now pull it clear!",
    3,
    25,
    30
};

static const StoryTask s_ch11_task = {
    "Hoist Grumble-Tooth's giant skipping stone from the ice pool!",
    "HOIST STONE",
    4,
    "GRUMBLE-TOOTH",
    "GRUMBLE-SNORT... my skipping stone! You tiny explorers found it! *splash-skip-skip* Now the wind calms, and Rem curls asleep on Robert's warm hood!",
    1
};

/* =====================================================================
 * EPILOGUE: HOME LANTERNS & BEDTIME STARS
 * ===================================================================== */

static const StoryBeat s_ch12_beats[] = {
    { "NARRATOR",
      "Back at Whispering Moss Pool, every lantern glows together: emerald from Moss Hollow, silver from the Feather, gold from the Sea, and amber from the Forge.", 0 },
    { "NARRATOR",
      "The Starlight High Path shimmers overhead, tracing a gleaming crown across the whole pool for the choice you made at the Gem-Beetle's fork.", 1 },
    { "NARRATOR",
      "Beneath the mossy rim, the Glowing Root Tunnel hums a soft bass chord -- remembering the clever underground shortcut you chose!", 2 },
    { "BRAMBLE",
      "Hrrrm... the realm sleeps safe tonight because two brave brothers, one loyal pup, and a clever cat stood together.", 0 },
    { "WALKER",
      "Wait -- if we ever open the Midnight Map again tomorrow, there'll be brand-new places waiting off the edge, right?", 0 },
    { "ROBERT",
      "Definitely! With Bramble, Buttercup, and Rem on our team, we'll find every lantern there is!", 0 },
    { "NARRATOR",
      "Buttercup tucked her chin across both boys' boots, Rem purred his softest lullaby, and the Midnight Map folded itself neatly for the night.", 0 }
};

static const StoryTask s_ch12_task = {
    "Light the Home Lantern together to complete both books!",
    "LIGHT LANTERN",
    3,
    "NARRATOR",
    "ALL 12 CHAPTERS COMPLETE! Explore freely, chat with companions around the realm, or press SELECT anytime to re-read your Story Journal!",
    3
};

/* Master chapter table */
const StoryChapter g_story_chapters[STORY_CHAPTER_COUNT] = {
    { 1, 1, "BOOK 1: THE MIDNIGHT MAP", "The Map Under the Porch",
      "Moss Pool: Check the Porch Lantern",
      REGION_MOSS_POOL, 0.0f, 7.5f, 0.35f, 0.96f, 0.72f,
      s_ch1_beats, (int)(sizeof(s_ch1_beats)/sizeof(s_ch1_beats[0])),
      NULL, &s_ch1_task, 10, STORY_RELIC_MAP, 0, 0 },

    { 2, 1, "BOOK 1: THE MIDNIGHT MAP", "Bramble of Moss Pool",
      "Moss Pool: Meet Bramble",
      REGION_MOSS_POOL, -10.5f, -5.5f, 0.32f, 0.92f, 0.44f,
      s_ch2_beats, (int)(sizeof(s_ch2_beats)/sizeof(s_ch2_beats[0])),
      NULL, &s_ch2_task, 15, 0, 1, 0 },

    { 3, 1, "BOOK 1: THE MIDNIGHT MAP", "The Gem-Beetle's Fork",
      "Moss Pool: East Fork Choice",
      REGION_MOSS_POOL, 14.0f, 2.0f, 0.30f, 0.88f, 1.00f,
      s_ch3_beats, (int)(sizeof(s_ch3_beats)/sizeof(s_ch3_beats[0])),
      &s_ch3_choice, NULL, 15, 0, 0, 1 },

    { 4, 1, "BOOK 1: THE MIDNIGHT MAP", "The Chiming Stream",
      "Chiming Streams: Singing Stones",
      REGION_CHIMING_STREAMS, -8.0f, 4.5f, 0.34f, 0.94f, 0.98f,
      s_ch4_beats, (int)(sizeof(s_ch4_beats)/sizeof(s_ch4_beats[0])),
      NULL, &s_ch4_task, 25, 0, 0, 6 },

    { 5, 1, "BOOK 1: THE MIDNIGHT MAP", "The Briar-Wolf",
      "Crystal Forest: Help the Wolf",
      REGION_CRYSTAL_FOREST, 10.5f, -8.0f, 0.86f, 0.56f, 1.00f,
      s_ch5_beats, (int)(sizeof(s_ch5_beats)/sizeof(s_ch5_beats[0])),
      &s_ch5_choice, &s_ch5_task, 30, STORY_RELIC_FEATHER, 0, 2 },

    { 6, 1, "BOOK 1: THE MIDNIGHT MAP", "Great Shell-Voyager",
      "Turtle Coast: Ride the Turtle",
      REGION_TURTLE_COAST, -9.5f, 9.0f, 0.28f, 0.95f, 0.86f,
      s_ch6_beats, (int)(sizeof(s_ch6_beats)/sizeof(s_ch6_beats[0])),
      NULL, &s_ch6_task, 30, 0, 0, 3 },

    { 7, 1, "BOOK 1: THE MIDNIGHT MAP", "Whispering Stones Outpost",
      "Turtle Coast: Wake the Outpost",
      REGION_TURTLE_COAST, 11.5f, -6.0f, 1.00f, 0.86f, 0.28f,
      s_ch7_beats, (int)(sizeof(s_ch7_beats)/sizeof(s_ch7_beats[0])),
      NULL, &s_ch7_task, 50, STORY_RELIC_GOLD_STONE, 1, 6 },

    { 8, 2, "BOOK 2: HOWLING PASS", "The Clockwork Harvester",
      "Farmstead: Repair the Bridge",
      REGION_FARMSTEAD, -11.0f, 6.5f, 0.96f, 0.72f, 0.28f,
      s_ch8_beats, (int)(sizeof(s_ch8_beats)/sizeof(s_ch8_beats[0])),
      NULL, &s_ch8_task, 30, 0, 0, 4 },

    { 9, 2, "BOOK 2: HOWLING PASS", "Hail Chimes at the Ridge",
      "Farmstead: Tune the Hail Chimes",
      REGION_FARMSTEAD, 0.0f, -11.5f, 0.54f, 0.88f, 1.00f,
      s_ch9_beats, (int)(sizeof(s_ch9_beats)/sizeof(s_ch9_beats[0])),
      NULL, &s_ch9_task, 30, 0, 0, 6 },

    { 10, 2, "BOOK 2: HOWLING PASS", "The Frozen Forge",
      "Farmstead: Meet Blacksmith Flint",
      REGION_FARMSTEAD, 12.5f, 2.0f, 1.00f, 0.52f, 0.22f,
      s_ch10_beats, (int)(sizeof(s_ch10_beats)/sizeof(s_ch10_beats[0])),
      NULL, &s_ch10_task, 35, STORY_RELIC_HELMET, 1, 4 },

    { 11, 2, "BOOK 2: HOWLING PASS", "Bridge of Ice and Iron",
      "Farmstead: Find Skipping Stone",
      REGION_FARMSTEAD, -9.0f, -11.0f, 0.42f, 0.86f, 1.00f,
      s_ch11_beats, (int)(sizeof(s_ch11_beats)/sizeof(s_ch11_beats[0])),
      &s_ch11_choice, &s_ch11_task, 50, 0, 1, 5 },

    { 12, 2, "EPILOGUE: BEDTIME STARS", "Home Lanterns",
      "Moss Pool: Light Home Lantern",
      REGION_MOSS_POOL, 0.0f, -9.0f, 1.00f, 0.90f, 0.36f,
      s_ch12_beats, (int)(sizeof(s_ch12_beats)/sizeof(s_ch12_beats[0])),
      NULL, &s_ch12_task, 75, 0, 1, 0 }
};

/* Optional side lore & companion whispers (press TRIANGLE near them anytime!) */
const StoryWhisper g_story_whispers[STORY_WHISPER_COUNT] = {
    { REGION_MOSS_POOL,       -14.0f,  9.5f, "PATIO STONE",
      "REM", "Mrrp! Every good journey starts with dry paws, warm pajamas, and one snack stashed in the pocket." },
    { REGION_MOSS_POOL,        10.5f, -10.5f, "MOSS CAIRN",
      "BUTTERCUP", "Woof! *sniff* This stone smells like pine needles, toasted marshmallows, and adventure!" },
    { REGION_CHIMING_STREAMS,  11.0f,  8.5f, "RIVER CRYSTALS",
      "ROBERT", "Listen close -- each ripple plays a tiny lullaby note! Even the fish swim in 4/4 time." },
    { REGION_CHIMING_STREAMS, -13.0f, -9.5f, "DEEP ROOT ARCH",
      "BRAMBLE", "Hrrrm... these roots reach all the way back under your porch patio. No wonder the map woke there." },
    { REGION_CRYSTAL_FOREST,  -11.5f,  7.5f, "GLASS BLOSSOMS",
      "WALKER", "Every crystal flower reflects a different star color! If we tapped all of them, it'd sound like a chime choir." },
    { REGION_CRYSTAL_FOREST,   14.0f,  9.5f, "BRIAR-WOLF DEN",
      "BRIAR-WOLF", "*soft leafy wag* My paw feels brand new! Guard that silver feather well, young friends." },
    { REGION_TURTLE_COAST,      0.0f, -12.0f, "DRIFTWOOD BEACON",
      "SHELL-VOYAGER", "Hooooom... follow the brightest lantern stars across the bay when tides run deep." },
    { REGION_TURTLE_COAST,    -14.0f, -5.0f, "SHELL COVE",
      "BUTTERCUP", "Arf! I tried chasing the sparkling sea foam, and now my paws look dusted with stars!" },
    { REGION_FARMSTEAD,        14.0f, -9.5f, "FORGE SIGNPOST",
      "FLINT", "A steady bellows and good company beat any mountain blizzard. Stop by whenever you need warm cocoa!" },
    { REGION_FARMSTEAD,       -14.5f, -1.5f, "IRON BOUNDARY",
      "GRUMBLE-TOOTH", "Grumble-snort... best skipping stone in seven peaks. You kids can come visit anytime!" }
};
