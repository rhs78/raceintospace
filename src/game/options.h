#ifndef _OPTIONS_H
#define _OPTIONS_H

struct game_options {
    char* dir_savegame;
    char* dir_gamedata;
    unsigned want_audio;
    unsigned want_fullscreen;
    unsigned want_4xscale;
    unsigned want_intro;
    unsigned want_cheats;
    unsigned want_debug;
    unsigned classic;
    unsigned want_classic_missions; /**< 1 = no crisis dialogs (see mis_d.h) */
    unsigned show_test_scenarios; /**< 1 = hidden scenarios selectable in prefs */
    unsigned feat_shorter_advanced_training;
    unsigned feat_female_nauts;
    unsigned feat_random_nauts;
    unsigned feat_compat_nauts;
    unsigned feat_no_cTraining;
    unsigned feat_no_backup;
    unsigned feat_show_recruit_stats;
    unsigned feat_use_endurance;
    unsigned cheat_no_damage;
    unsigned no_money_cheat;
    unsigned feat_random_eq;
    unsigned feat_eq_new_name;
    unsigned cheat_atlasOnMoon;
    unsigned cheat_addMaxS;
    unsigned boosterSafety;
    unsigned autoplay;              /**< 1 = headless AI vs. AI run (autoplay.h) */
};

extern game_options options;
extern int setup_options(int argc, char** argv);

#endif /* _OPTIONS_H */
