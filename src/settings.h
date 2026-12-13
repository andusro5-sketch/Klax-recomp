/* settings.h - klax.ini: controls, sound, window and extras.
 * The file is plain "key = value" lines in [sections]; ';' or '#' start a comment.
 * A commented default file is written on first run. Unknown keys are reported and ignored. */
#ifndef KLAX_SETTINGS_H
#define KLAX_SETTINGS_H

enum { ACT_LEFT, ACT_RIGHT, ACT_UP, ACT_DOWN, ACT_FLIP, ACT_DROP, ACT_CONFIRM, ACT_PAUSE, ACT_MENU, ACT_COUNT };
#define SETTINGS_LIST 96   /* "W, Up" style list of names */

typedef struct {
    char keys[ACT_COUNT][SETTINGS_LIST];   /* keyboard: SDL key names, comma separated */
    char pad[ACT_COUNT][SETTINGS_LIST];    /* controller: SDL button names (a, b, x, y, back, start, dpup...) */
    int stick_deadzone;                    /* 0..32767 */
    int sid_model;                         /* [sound] 6581 or 8580 */
    int volume;                            /* [sound] 0..100 % */
    int fullscreen, scale, crt, integer_scale;   /* [window] */
    int save_hiscores;                     /* [extras] keep the top scores between sessions */
} Settings;

extern const char *const settings_action_names[ACT_COUNT];   /* "left", "right", ... as used in the file */
void settings_default(Settings *s);
/* returns 0 if the file was read, -1 if it does not exist; malformed lines are skipped (count in *bad if given) */
int  settings_load(const char *path, Settings *s, int *bad);
int  settings_save_default(const char *path);   /* writes the commented default file */
int  settings_save(const char *path, const Settings *s);   /* writes all settings (same commented layout) */
#endif
