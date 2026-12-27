#include "game.h"
#include <stdio.h>
#include <string.h>

static void set_line(GameState *gs, const char *speaker, const char *text) {
    if (gs->story_count >= MAX_STORY_LINES) return;
    StoryLine *ln = &gs->story_lines[gs->story_count++];
    strncpy(ln->speaker, speaker, sizeof(ln->speaker) - 1);
    ln->speaker[sizeof(ln->speaker) - 1] = '\0';
    strncpy(ln->text, text, sizeof(ln->text) - 1);
    ln->text[sizeof(ln->text) - 1] = '\0';
}

void story_load(GameState *gs) {
    gs->story_count = 0;

    FILE *fp = fopen(STORY_PATH_HDD, "r");
    if (fp) {
        char buf[220];
        while (fgets(buf, sizeof(buf), fp) && gs->story_count < MAX_STORY_LINES) {
            size_t len = strlen(buf);
            while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
                buf[--len] = '\0';
            }
            if (len == 0) continue;
            char *sep = strchr(buf, '|');
            if (!sep) continue;
            *sep = '\0';
            set_line(gs, buf, sep + 1);
        }
        fclose(fp);
    }

    if (gs->story_count == 0) {
        set_line(gs, "BRAMBLE", "Welcome back, Walker and Robert. The Midnight Map led you to the Whispering Moss Pool.");
        set_line(gs, "WALKER",  "Whoa, look at those purple crystal flowers! And the curved stone stairs climb up to that glowing door.");
        set_line(gs, "ROBERT",  "My lantern is humming! Step on the floor switch to unlock the door, or check the Map with L1/R1.");
        set_line(gs, "BUTTERCUP", "Woof! (Buried shards shimmer near the stepping stones in the pond!)");
        set_line(gs, "BRAMBLE", "Press Square to clear bramble critters. Anyone can press START on another controller to jump in!");
    }
}
