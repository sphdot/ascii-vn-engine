#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>   // For _kbhit() and _getch()
#include <windows.h> // For Sleep(), CreateDirectoryA(), SetConsoleTextAttribute()

#define MAX_SCENES 100
#define MAX_OPTIONS 4
#define MAX_TEXT_LEN 512
#define MAX_ASCII_HEIGHT 20
#define MAX_ASCII_WIDTH 128
#define MAX_SLOTS 3

#define SAVE_FOLDER "saves"
#define SAVE_FILE_FORMAT "saves/save_slot%d.dat"

// Structural Definitions
typedef struct {
    int id;
    char text_color; // Color code for main text: 'R','G','B','Y','C','M','W'
    int ascii_line_count;
    char ascii_color; // Color code for ASCII block
    char ascii_art[MAX_ASCII_HEIGHT][MAX_ASCII_WIDTH];
    float speed;
    char text[MAX_TEXT_LEN];
    int op_count;
    char option_colors[MAX_OPTIONS];
    char options[MAX_OPTIONS][128];
    int next_ids[MAX_OPTIONS];
} Scene;

typedef struct {
    char name[32];
    int current_scene_id;
    int stage;
    int exists;
} Profile;

// Global Game State
Scene game_scenes[MAX_SCENES];
int total_scenes = 0;

// Helper: Trim trailing newlines and carriage returns
void trim_newline(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

// -------------------------------------------------------------
// COLOR & TERMINAL CONTROL
// -------------------------------------------------------------
void set_text_color(char color_code) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD attribute = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE; // Default White

    switch (color_code) {
        case 'R': attribute = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
        case 'G': attribute = FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
        case 'B': attribute = FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case 'Y': attribute = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
        case 'C': attribute = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case 'M': attribute = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case 'W': 
        default:  attribute = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
    }

    SetConsoleTextAttribute(hConsole, attribute);
}

void reset_text_color(void) {
    set_text_color('W');
}

// -------------------------------------------------------------
// SAVE DIRECTORY MANAGEMENT
// -------------------------------------------------------------
void ensure_save_directory_exists(void) {
    CreateDirectoryA(SAVE_FOLDER, NULL);
}

// -------------------------------------------------------------
// TYPEWRITER & ANIMATION SKIPPING LOGIC
// -------------------------------------------------------------
void print_typewriter(const char *text, float speed_mult, char color_code) {
    if (!text) return;

    set_text_color(color_code);

    // speed_mult <= 0 prints instantly
    if (speed_mult <= 0.0f) {
        printf("%s\n", text);
        reset_text_color();
        return;
    }

    // Fast base animation speed (8ms per character unit)
    int delay = (int)(speed_mult * 8.0f);
    if (delay < 1) delay = 1;

    int len = (int)strlen(text);
    int skip_animation = 0;

    for (int i = 0; i < len; i++) {
        putchar(text[i]);
        fflush(stdout);

        // Check for player keypress to skip animation
        if (!skip_animation && _kbhit()) {
            _getch(); // Clear keypress buffer
            skip_animation = 1;
        }

        if (!skip_animation) {
            Sleep(delay);
        }
    }
    printf("\n");

    reset_text_color();
}

void play_scene(const Scene *sc) {
    system("cls");

    // Render ASCII banner line-by-line with fast typewriter and skip support
    if (sc->ascii_line_count > 0) {
        for (int i = 0; i < sc->ascii_line_count; i++) {
            print_typewriter(sc->ascii_art[i], sc->speed, sc->ascii_color);
        }
        set_text_color('W');
        printf("\n--------------------------------------------------\n\n");
    }

    // Render Dialogue
    set_text_color('W');
    printf("q- ");
    print_typewriter(sc->text, sc->speed, sc->text_color);
}

int handle_scene_input(const Scene *sc) {
    // If option count is zero, wait for keypress to continue
    if (sc->op_count == 0) {
        set_text_color('W');
        printf("\n[ press any key to continue... ]\n");
        _getch();
        return sc->next_ids[0];
    }

    // Print choices
    for (int i = 0; i < sc->op_count; i++) {
        set_text_color('W');
        printf("\n%d. ", i + 1);
        print_typewriter(sc->options[i], sc->speed, sc->option_colors[i]);
    }

    int choice = 0;
    while (choice < 1 || choice > sc->op_count) {
        set_text_color('W');
        printf("\n--> ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n'); // Clear invalid input stream
        }
    }

    return sc->next_ids[choice - 1];
}

// -------------------------------------------------------------
// SCRIPT PARSER (info.txt)
// -------------------------------------------------------------
int load_scenes(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("error: could not open %s!\n", filename);
        return 0;
    }

    char line[256];
    Scene *current = NULL;
    total_scenes = 0;
    int art_idx = 0;

    while (fgets(line, sizeof(line), file)) {
        trim_newline(line);

        if (strncmp(line, "[SCENE]", 7) == 0) {
            if (total_scenes >= MAX_SCENES) break;
            current = &game_scenes[total_scenes++];
            memset(current, 0, sizeof(Scene));
            current->speed = 1.0f;     // Default faster speed multiplier
            current->text_color = 'W';
            current->ascii_color = 'W';
            for (int k = 0; k < MAX_OPTIONS; k++) {
                current->option_colors[k] = 'W';
            }
            art_idx = 0;
            continue;
        }

        if (!current) continue;

        if (strncmp(line, "id=", 3) == 0) {
            current->id = atoi(line + 3);
        } else if (strncmp(line, "color=", 6) == 0) {
            current->text_color = line[6];
        } else if (strncmp(line, "ascii_lines=", 12) == 0) {
            current->ascii_line_count = atoi(line + 12);
        } else if (strncmp(line, "art_color=", 10) == 0) {
            current->ascii_color = line[10];
        } else if (strncmp(line, "art_line=", 9) == 0) {
            if (art_idx < MAX_ASCII_HEIGHT) {
                strncpy(current->ascii_art[art_idx], line + 9, MAX_ASCII_WIDTH - 1);
                art_idx++;
            }
        } else if (strncmp(line, "speed=", 6) == 0) {
            current->speed = (float)atof(line + 6);
        } else if (strncmp(line, "text=", 5) == 0) {
            strncpy(current->text, line + 5, MAX_TEXT_LEN - 1);
        } else if (strncmp(line, "op_count=", 9) == 0) {
            current->op_count = atoi(line + 9);
        } else if (strncmp(line, "op1_color=", 10) == 0) {
            current->option_colors[0] = line[10];
        } else if (strncmp(line, "op1_text=", 9) == 0) {
            strncpy(current->options[0], line + 9, 127);
        } else if (strncmp(line, "op1_next=", 9) == 0) {
            current->next_ids[0] = atoi(line + 9);
        } else if (strncmp(line, "op2_color=", 10) == 0) {
            current->option_colors[1] = line[10];
        } else if (strncmp(line, "op2_text=", 9) == 0) {
            strncpy(current->options[1], line + 9, 127);
        } else if (strncmp(line, "op2_next=", 9) == 0) {
            current->next_ids[1] = atoi(line + 9);
        } else if (strncmp(line, "op3_color=", 10) == 0) {
            current->option_colors[2] = line[10];
        } else if (strncmp(line, "op3_text=", 9) == 0) {
            strncpy(current->options[2], line + 9, 127);
        } else if (strncmp(line, "op3_next=", 9) == 0) {
            current->next_ids[2] = atoi(line + 9);
        }
    }

    fclose(file);
    return total_scenes;
}

Scene* get_scene_by_id(int id) {
    for (int i = 0; i < total_scenes; i++) {
        if (game_scenes[i].id == id) {
            return &game_scenes[i];
        }
    }
    return NULL;
}

// -------------------------------------------------------------
// SAVE & PROFILE SYSTEM WITH DELETE
// -------------------------------------------------------------
void save_game(int slot, const Profile *prof) {
    ensure_save_directory_exists();

    char filename[64];
    snprintf(filename, sizeof(filename), SAVE_FILE_FORMAT, slot);

    FILE *file = fopen(filename, "wb");
    if (!file) return;

    fwrite(prof, sizeof(Profile), 1, file);
    fclose(file);
}

int load_game(int slot, Profile *prof) {
    char filename[64];
    snprintf(filename, sizeof(filename), SAVE_FILE_FORMAT, slot);

    FILE *file = fopen(filename, "rb");
    if (!file) {
        prof->exists = 0;
        return 0;
    }

    fread(prof, sizeof(Profile), 1, file);
    fclose(file);
    prof->exists = 1;
    return 1;
}

void delete_save(int slot) {
    char filename[64];
    snprintf(filename, sizeof(filename), SAVE_FILE_FORMAT, slot);
    remove(filename);
}

void profile_select_menu(Profile *active_profile, int *active_slot) {
    while (1) {
        Profile slots[MAX_SLOTS];

        system("cls");
        set_text_color('C');
        printf("=========================================\n");
        printf("        ASCII VN ENGINE - PROFILES      \n");
        printf("=========================================\n");
        set_text_color('M');
        printf("            by sphdot*\n\n");

        set_text_color('W');
        for (int i = 0; i < MAX_SLOTS; i++) {
            if (load_game(i + 1, &slots[i])) {
                set_text_color('G');
                printf("%d. [ %s ] - stage: %d | scene id: %d\n", i + 1, slots[i].name, slots[i].stage, slots[i].current_scene_id);
            } else {
                set_text_color('R');
                printf("%d. [ empty slot ]\n", i + 1);
            }
        }
        set_text_color('C');
        printf("-----------------------------------------\n");
        set_text_color('Y');
        printf("actions:\n");
        printf(" 1-%d : load or create slot\n", MAX_SLOTS);
        printf(" 9   : delete a save slot\n");
        printf("-----------------------------------------\n");

        set_text_color('W');
        printf("select option: ");
        int choice = 0;
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            continue;
        }

        // Handle Delete Option
        if (choice == 9) {
            printf("enter slot to delete (1-%d): ", MAX_SLOTS);
            int del_slot = 0;
            if (scanf("%d", &del_slot) == 1 && del_slot >= 1 && del_slot <= MAX_SLOTS) {
                delete_save(del_slot);
                printf("slot %d deleted!\n", del_slot);
                Sleep(800);
            }
            continue; // Refresh menu
        }

        // Handle Profile Load/Creation
        if (choice >= 1 && choice <= MAX_SLOTS) {
            *active_slot = choice;
            int slot_idx = choice - 1;

            if (slots[slot_idx].exists) {
                *active_profile = slots[slot_idx];
            } else {
                printf("\ncreating new profile in slot %d\n", choice);
                printf("enter name: ");
                scanf("%31s", active_profile->name);

                active_profile->current_scene_id = 1;
                active_profile->stage = 0;
                active_profile->exists = 1;

                save_game(choice, active_profile);
            }
            reset_text_color();
            break; // Exit menu loop and enter main game
        }
    }
}

// -------------------------------------------------------------
// MAIN GAME LOOP
// -------------------------------------------------------------
int main(void) {
    // 1. Directory Checks
    ensure_save_directory_exists();

    // 2. Parse Script File
    if (load_scenes("info.txt") == 0) {
        printf("failed to load game scenes. exiting...\n");
        return 1;
    }

    // 3. Profile Selection
    Profile player;
    int active_slot = 0;
    profile_select_menu(&player, &active_slot);

    // 4. Game Execution Loop
    while (player.current_scene_id != -1) {
        Scene *current_scene = get_scene_by_id(player.current_scene_id);

        if (!current_scene) {
            set_text_color('R');
            printf("\nerror: scene id %d missing in info.txt!\n", player.current_scene_id);
            reset_text_color();
            break;
        }

        play_scene(current_scene);
        int next_id = handle_scene_input(current_scene);

        // Advance progress and update save slot inside saves/
        player.current_scene_id = next_id;
        player.stage++;
        save_game(active_slot, &player);
    }

    system("cls");
    set_text_color('G');
    printf("\n=== end of demo ===\n");
    reset_text_color();
    return 0;
}