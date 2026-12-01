// ===========================================================================
// VICE: Project Doom - Single-File Build (main.cpp)
//
// Constraints enforced:
//   - Ubuntu / g++ -Wall -Wextra compatible, SFML 2.6.x only
//   - ZERO file-scope variables or constants (all consts live inside functions)
//   - No struct/class, no enum, no std::vector, no <string>/<cstring>/<cstdlib>
//   - Parallel arrays with active flags (never delete entities mid-game)
//   - Reverse-order delete[] for all dynamic allocations
//   - Flip-screen camera scrolling
// ===========================================================================

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>

#include <cmath>
#include <ctime>
#include <fstream>
#include <iostream>

using namespace sf;
using namespace std;

// ===========================================================================
// Function Prototypes (Organized by Subsystem)
// ===========================================================================

// 1. Small Helpers: Maths, Random, Audio & Text
float clamp_float(float value, float low, float high);
int clamp_int(int value, int low, int high);
int max_int(int a, int b);
float min_float(float a, float b);
bool boxes_overlap(float ax, float ay, float aw, float ah, float bx, float by,
                   float bw, float bh);
unsigned int next_random(unsigned int &rng_state);
int random_int(unsigned int &rng_state, int low, int high);
void play_sfx(bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor, int id, float vol);
bool load_texture_fallback(Texture &texture, const char *primary_path,
                           const char *secondary_path);
void draw_text(RenderWindow &window, Text &ui_text, bool font_ready,
               const char *str, float x, float y, unsigned int char_size,
               Color color);
void draw_text_center(RenderWindow &window, Text &ui_text, bool font_ready,
                      const char *str, int char_count, float y,
                      unsigned int char_size, Color color, int screen_w);
float draw_number(RenderWindow &window, Text &ui_text, bool font_ready,
                  int value, float x, float y, unsigned int char_size,
                  Color color);

// 2. Level Grid, File Loading & Memory Cleanup
char tile_at(char **grid, int level_columns, int level_rows, int row, int col);
bool is_crumbling_tile(char c);
bool is_vine_tile(char c);
bool tile_solid(char **grid, int level_columns, int level_rows, int row,
                int col, int electric_timer);
bool box_solid(char **grid, int level_columns, int level_rows, float x, float y,
               float w, float h, int electric_timer, int tile_size);
void free_level(char **&grid, int &level_columns, int &level_rows,
                int *&tile_timer, int *&tile_state);
bool open_level_file(ifstream &file, int stage);
bool measure_level(int stage, int &rows, int &columns);
char **load_level(int stage, int &level_columns, int &level_rows,
                  float &start_x, float &start_y, int &exit_col, int &exit_row,
                  int *&tile_timer, int *&tile_state, int tile_size,
                  int player_stand_h);

// 3. Enemy Spawning & Scoring
void spawn_enemy(float enemy_floats[][7], int enemy_ints[][9], int max_enemies,
                 const float enemy_type_settings[][14], int enemy_type_count,
                 int type, float x, float y, unsigned int &rng_state);
int parse_enemy_token(char c);
void spawn_map_enemies(char **grid, int level_columns, int level_rows,
                       float enemy_floats[][7], int enemy_ints[][9],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int stage, int tile_size,
                       unsigned int &rng_state);
void record_kill(int type, int level_ticks, int kill_tick_history[][32],
                 int kill_history_next[], int enemy_type_count,
                 int history_size);
int recent_kills_all(int level_ticks, int window,
                     const int kill_tick_history[][32], int enemy_type_count,
                     int history_size);
int award_kill(int type, int base_points, int level_ticks,
               int kill_tick_history[][32], int kill_history_next[],
               int enemy_type_count, int history_size, int ticks_per_sec,
               bool mid_air);
int death_penalty(int score);

// 4. Player Movement, Vines & Damage
void move_player_x(float player_motion[8], int player_stats[21], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount);
void move_player_y(float player_motion[8], int player_stats[21], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount, bool drop_through);
void detach_vine(float player_motion[8], int player_stats[21], bool left,
                 bool right, bool jump_away, bool jump_pressed,
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor);
void update_vine(float player_motion[8], int player_stats[21], char **grid,
                 int level_columns, int level_rows, int electric_timer,
                 int tile_size, bool left, bool right, bool down,
                 bool jump_pressed, bool audio_enabled,
                 SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                 int pool_size, int &sfx_cursor);
void grab_vine(float player_motion[8], int player_stats[21], char **grid,
               int level_columns, int level_rows, int electric_timer,
               int tile_size, bool up);
void update_player(float player_motion[8], int player_stats[21], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, bool left, bool right, bool up, bool down,
                   bool jump_pressed, bool audio_enabled,
                   SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                   int pool_size, int &sfx_cursor);
bool hurt_player(int player_stats[21], int amount, int game_info[12],
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor, int sfx_id);

// 5. Effects, Pickups & Enemy Damage
void spawn_effect(float effect_floats[][2], int effect_ints[][4],
                  int max_effects, int kind, float x, float y, int life);
void spawn_pickup(float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, int kind, float x, float y, int life);
void update_effects(int effect_ints[][4], int max_effects);
void update_pickups(float pickup_floats[][3], int pickup_ints[][2],
                    int max_pickups, const float player_motion[8],
                    int player_stats[21], bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor);
void damage_enemy(float enemy_floats[][7], int enemy_ints[][9], int max_enemies,
                  int index, int amount, const float enemy_type_settings[][14],
                  int enemy_type_count, int player_stats[21], int game_info[12],
                  int kill_tick_history[][32], int kill_history_next[],
                  int history_size, int ticks_per_sec, float effect_floats[][2],
                  int effect_ints[][4], int max_effects,
                  float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, bool audio_enabled,
                  SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                  int pool_size, int &sfx_cursor, unsigned int &rng_state);

// 6. Enemy AI & Projectiles
void enemy_shoot(const float enemy_floats[][7], int i,
                 const float player_motion[8], const int player_stats[21],
                 float shot_floats[][4], int shot_ints[][4], int max_shots,
                 int kind, float speed, int damage);
void enemy_gravity(float enemy_floats[][7], int enemy_ints[][9], int i,
                   char **grid, int level_columns, int level_rows,
                   int electric_timer, int tile_size);
void enemy_move_x(float enemy_floats[][7], int enemy_ints[][9], int i,
                  char **grid, int level_columns, int level_rows,
                  int electric_timer, int tile_size);
void update_single_enemy(float enemy_floats[][7], int enemy_ints[][9], int i,
                         const float enemy_type_settings[][14],
                         int enemy_type_count, char **grid, int level_columns,
                         int level_rows, const float player_motion[8],
                         const int player_stats[21], float shot_floats[][4],
                         int shot_ints[][4], int max_shots, int electric_timer,
                         int tile_size);
void update_enemies(float enemy_floats[][7], int enemy_ints[][9],
                    int max_enemies, const float enemy_type_settings[][14],
                    int enemy_type_count, char **grid, int level_columns,
                    int level_rows, const float player_motion[8],
                    int player_stats[21], float shot_floats[][4],
                    int shot_ints[][4], int max_shots, int game_info[12],
                    int tile_size, bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor);
void spawn_shot(float shot_floats[][4], int shot_ints[][4], int max_shots,
                int kind, float x, float y, float vx, float vy, int damage,
                int life);
void explode_grenade(float ex, float ey, float enemy_floats[][7],
                     int enemy_ints[][9], int max_enemies, int damage,
                     const float enemy_type_settings[][14],
                     int enemy_type_count, int player_stats[21],
                     int game_info[12], int kill_tick_history[][32],
                     int kill_history_next[], int history_size,
                     int ticks_per_sec, float effect_floats[][2],
                     int effect_ints[][4], int max_effects,
                     float pickup_floats[][3], int pickup_ints[][2],
                     int max_pickups, bool audio_enabled,
                     SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                     int pool_size, int &sfx_cursor, unsigned int &rng_state);
void update_shots(float shot_floats[][4], int shot_ints[][4], int max_shots,
                  char **grid, int level_columns, int level_rows,
                  const float player_motion[8], int player_stats[21],
                  float enemy_floats[][7], int enemy_ints[][9], int max_enemies,
                  const float enemy_type_settings[][14], int enemy_type_count,
                  float effect_floats[][2], int effect_ints[][4],
                  int max_effects, float pickup_floats[][3],
                  int pickup_ints[][2], int max_pickups, int game_info[12],
                  int kill_tick_history[][32], int kill_history_next[],
                  int history_size, int ticks_per_sec, int tile_size,
                  bool audio_enabled, SoundBuffer sfx_buffers[],
                  Sound sfx_pool[], int sfx_count, int pool_size,
                  int &sfx_cursor, unsigned int &rng_state);

// 7. Weapons & Stage Hazards
void cut_vines(const float player_motion[8], int player_stats[21], char **grid,
               int level_columns, int level_rows, int *tile_timer,
               int *tile_state, int tile_size, int ticks_per_sec);
void try_whip(const float player_motion[8], int player_stats[21], char **grid,
              int level_columns, int level_rows, int *tile_timer,
              int *tile_state, float enemy_floats[][7], int enemy_ints[][9],
              int max_enemies, const float enemy_type_settings[][14],
              int enemy_type_count, int game_info[12],
              int kill_tick_history[][32], int kill_history_next[],
              int history_size, int ticks_per_sec, float effect_floats[][2],
              int effect_ints[][4], int max_effects, float pickup_floats[][3],
              int pickup_ints[][2], int max_pickups, int tile_size,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor,
              unsigned int &rng_state);
void fire_gun(const float player_motion[8], int player_stats[21],
              float shot_floats[][4], int shot_ints[][4], int max_shots,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor);
void throw_grenade(const float player_motion[8], int player_stats[21],
                   float shot_floats[][4], int shot_ints[][4], int max_shots,
                   bool audio_enabled, SoundBuffer sfx_buffers[],
                   Sound sfx_pool[], int sfx_count, int pool_size,
                   int &sfx_cursor);
void handle_weapons(const float player_motion[8], int player_stats[21],
                    char **grid, int level_columns, int level_rows,
                    int *tile_timer, int *tile_state, float enemy_floats[][7],
                    int enemy_ints[][9], int max_enemies,
                    const float enemy_type_settings[][14], int enemy_type_count,
                    float shot_floats[][4], int shot_ints[][4], int max_shots,
                    int game_info[12], int kill_tick_history[][32],
                    int kill_history_next[], int history_size,
                    int ticks_per_sec, float effect_floats[][2],
                    int effect_ints[][4], int max_effects,
                    float pickup_floats[][3], int pickup_ints[][2],
                    int max_pickups, int tile_size, bool attack_pressed,
                    bool switch_pressed, bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor, unsigned int &rng_state);
void update_stage_tiles(char **grid, int level_columns, int level_rows,
                        int *tile_timer, int *tile_state,
                        const float player_motion[8], int player_stats[21],
                        int game_info[12], int tile_size, int ticks_per_sec,
                        bool audio_enabled, SoundBuffer sfx_buffers[],
                        Sound sfx_pool[], int sfx_count, int pool_size,
                        int &sfx_cursor);

// 8. Rendering
void draw_picture(RenderWindow &window, Sprite &sprite, Texture textures[],
                  int max_textures, int index, float x, float y, float w,
                  float h, bool flip);
int visual_theme_for_stage(int stage);
void draw_background(RenderWindow &window, Sprite &sprite, Texture textures[],
                     int max_textures, int stage, int screen_w, int screen_h);
int tile_atlas_index(char c, int electric_timer);
void draw_tiles(RenderWindow &window, Sprite &sprite, Texture textures[],
                int max_textures, char **grid, int level_columns,
                int level_rows, int camera_x, int electric_timer, int stage,
                int tile_size, int screen_w);
void draw_world_entities(
    RenderWindow &window, Sprite &sprite, Texture textures[], int max_textures,
    const float enemy_floats[][7], const int enemy_ints[][9], int max_enemies,
    const float shot_floats[][4], const int shot_ints[][4], int max_shots,
    const float effect_floats[][2], const int effect_ints[][4], int max_effects,
    const float pickup_floats[][3], const int pickup_ints[][2], int max_pickups,
    const float player_motion[8], const int player_stats[21], int camera_x,
    int level_ticks);

// 9. Stage Metadata, Reset, Asset Loader & Overlays
const char *stage_name(int stage);
const char *stage_objective(int stage);
int stage_name_chars(int stage);
int stage_objective_chars(int stage);
void reset_entities(int enemy_ints[][9], int max_enemies, int shot_ints[][4],
                    int max_shots, int effect_ints[][4], int max_effects,
                    int pickup_ints[][2], int max_pickups);
void reset_kill_history(int kill_tick_history[][32], int kill_history_next[],
                        int enemy_type_count, int history_size);
bool prepare_stage(int new_stage, int game_info[12], float player_motion[8],
                   int player_stats[21], char **&grid, int &level_columns,
                   int &level_rows, int *&tile_timer, int *&tile_state,
                   float &start_x, float &start_y, int &exit_col, int &exit_row,
                   float enemy_floats[][7], int enemy_ints[][9],
                   int max_enemies, int shot_ints[][4], int max_shots,
                   int effect_ints[][4], int max_effects, int pickup_ints[][2],
                   int max_pickups, const float enemy_type_settings[][14],
                   int enemy_type_count, int tile_size, int &message_kind,
                   unsigned int &rng_state);
bool load_game_assets(Texture textures[], int texture_count, Font &font,
                      bool &font_ready, bool &audio_enabled,
                      SoundBuffer sfx_buffers[], int max_sfx, Music &menu_music,
                      bool &menu_music_ok, Music &level_music,
                      bool &level_music_ok);
void update_music(bool in_menu, Music &menu_music, bool menu_music_ok,
                  Music &level_music, bool level_music_ok);
void draw_hud_and_overlays(RenderWindow &window, Text &ui_text, bool font_ready,
                           const int game_info[12], const int player_stats[21],
                           int message_kind, int screen_w, int screen_h,
                           int ticks_per_sec);
void draw_menu_screen(RenderWindow &window, Sprite &sprite, Texture textures[],
                      int max_textures, Text &ui_text, bool font_ready,
                      int screen_w, int screen_h);

// ===========================================================================
// Main Entry Point (ALL constants and game state live inside main())
// ===========================================================================

int main() {
  // Screen, Grid & Timing constants
  const int SCREEN_W = 1152; // 18 * 64
  const int SCREEN_H = 896;  // 14 * 64
  const int TILE_SIZE = 64;
  const int TICKS_PER_SEC = 60;
  const float FIXED_DT = 1.0f / 60.0f;
  const float MAX_FRAME_SECONDS = 0.25f;
  const int MAX_CATCHUP_STEPS = 4;
  const char WINDOW_TITLE[] = "VICE: Project Doom";

  // Array capacities
  const int MAX_STAGES = 5;
  const int ENEMY_TYPE_COUNT = 7;
  const int ENEMY_CFG_COLS = 14;
  const int MAX_ENEMIES = 64;
  const int MAX_SHOTS = 128;
  const int MAX_EFFECTS = 128;
  const int MAX_PICKUPS = 16;
  const int MAX_TEXTURES = 32;
  const int MAX_SFX = 12;
  const int SFX_POOL_SIZE = 24;
  const int KILL_HISTORY_SIZE = 32;
  const int LEVEL_BONUS_TIERS = 3;

  // Entity field widths
  const int ENEMY_FLOAT_FIELDS = 7;
  const int ENEMY_INT_FIELDS = 9;
  const int SHOT_FLOAT_FIELDS = 4;
  const int SHOT_INT_FIELDS = 4;
  const int EFFECT_FLOAT_FIELDS = 2;
  const int EFFECT_INT_FIELDS = 4;
  const int PICKUP_FLOAT_FIELDS = 3;
  const int PICKUP_INT_FIELDS = 2;
  const int PLAYER_FLOAT_FIELDS = 8;
  const int PLAYER_INT_FIELDS = 21;
  const int GAME_FIELDS = 12;

  // Game modes, stages & state indices
  const int GAME_MODE = 0, GAME_STAGE = 1, GAME_MODE_TIMER = 2, GAME_SCORE = 3;
  const int GAME_DEATHS = 4, GAME_DAMAGED = 5, GAME_LEVEL_TICKS = 6;
  const int GAME_CAMERA_X = 7, GAME_ELECTRIC_TIMER = 8, GAME_HEALTH_TIMER = 9;
  const int GAME_MESSAGE_TIMER = 10, GAME_DAMAGE_FLASH = 11;

  const int MODE_MENU = 0, MODE_STAGE_INTRO = 1, MODE_PLAYING = 2;
  const int MODE_STAGE_CLEAR = 3, MODE_GAME_OVER = 4, MODE_VICTORY = 5;

  const int STAGE_TUTORIAL = 0, STAGE_LEVEL1 = 1, STAGE_LEVEL2 = 2;
  const int STAGE_LEVEL3 = 3, STAGE_LEVELX = 4;

  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_ON_LADDER = 6,
            STAT_ON_VINE = 7;
  const int STAT_HEALTH = 8, STAT_INVULNERABLE_TICKS = 10;
  const int SHOT_ACTIVE = 0;
  const int PICKUP_KIND_HEALTH = 1;
  const int MESSAGE_STAGE_NAME = 0, MESSAGE_LEVEL_CLEAR = 1;
  const int MESSAGE_CLEAR_TICKS = 180, STAGE_CLEAR_TICKS = 180;
  const int RETRY_INVULN_TICKS = 120;
  const int HEALTH_SPAWN_INTERVAL = 25 * TICKS_PER_SEC;
  const int HEALTH_LIFETIME = 6 * TICKS_PER_SEC;
  const int HEALTH_SPAWN_MIN_X = 120, HEALTH_SPAWN_RIGHT_GAP = 160;
  const float PICKUP_EDGE_LEFT = 20.0f, PICKUP_EDGE_RIGHT = 60.0f;
  const char TILE_EXIT = 'X';
  const int SFX_DEATH = 7, SFX_CLEAR = 9, SFX_MENU = 10;
  const float VOL_DEATH = 90.0f, VOL_CLEAR = 85.0f, VOL_MENU_SELECT = 80.0f;

  // Per-enemy-type tuning constants
  const float CRAWLER_W = 56.0f, CRAWLER_H = 40.0f, CRAWLER_HP = 20.0f,
              CRAWLER_DMG = 10.0f, CRAWLER_SPD = 2.0f, CRAWLER_PTS = 100.0f;
  const float JUMPER_W = 48.0f, JUMPER_H = 64.0f, JUMPER_HP = 30.0f,
              JUMPER_DMG = 10.0f, JUMPER_PTS = 75.0f;
  const float JUMPER_JUMP_VX = 4.0f, JUMPER_JUMP_VY = 16.0f, JUMPER_CD = 60.0f,
              JUMPER_RANGE = 500.0f;
  const float INSECT_W = 40.0f, INSECT_H = 32.0f, INSECT_HP = 10.0f,
              INSECT_DMG = 5.0f, INSECT_PTS = 75.0f;
  const float INSECT_VX = 2.5f, INSECT_DRIFT = 1.5f, INSECT_FREQ = 0.1f,
              INSECT_AMP = 3.0f;
  const float LEOPARD_W = 80.0f, LEOPARD_H = 48.0f, LEOPARD_HP = 40.0f,
              LEOPARD_DMG = 20.0f, LEOPARD_SPD = 1.5f, LEOPARD_PTS = 100.0f;
  const float LEOPARD_DASH_VX = 7.0f, LEOPARD_RANGE_X = 420.0f,
              LEOPARD_RANGE_Y = 100.0f, LEOPARD_DASH_T = 45.0f,
              LEOPARD_REST_T = 60.0f;
  const float SHOOTER_W = 48.0f, SHOOTER_H = 80.0f, SHOOTER_HP = 20.0f,
              SHOOTER_DMG = 10.0f, SHOOTER_PTS = 100.0f;
  const float SHOOTER_RANGE_X = 520.0f, SHOOTER_RANGE_Y = 120.0f,
              SHOOTER_CD = 90.0f;
  const float TRIBAL_W = 56.0f, TRIBAL_H = 96.0f, TRIBAL_HP = 50.0f,
              TRIBAL_DMG = 20.0f, TRIBAL_SPD = 1.2f, TRIBAL_PTS = 125.0f;
  const float TRIBAL_STALK_VX = 1.5f, TRIBAL_LUNGE_VX = 6.0f,
              TRIBAL_DETECT_X = 360.0f, TRIBAL_DETECT_Y = 110.0f;
  const float TRIBAL_WINDUP_DIST = 90.0f, TRIBAL_WINDUP_T = 30.0f,
              TRIBAL_LUNGE_T = 15.0f, TRIBAL_REST_T = 60.0f;
  const float FISH_W = 32.0f, FISH_H = 40.0f, FISH_HP = 20.0f, FISH_DMG = 15.0f,
              FISH_PTS = 100.0f;
  const float FISH_LEAP_VY = 18.0f, FISH_CD = 90.0f;

  const float enemy_type_settings[ENEMY_TYPE_COUNT][ENEMY_CFG_COLS] = {
      {CRAWLER_W, CRAWLER_H, CRAWLER_HP, CRAWLER_DMG, CRAWLER_SPD, CRAWLER_PTS,
       0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
      {JUMPER_W, JUMPER_H, JUMPER_HP, JUMPER_DMG, 0.0f, JUMPER_PTS,
       JUMPER_JUMP_VX, JUMPER_JUMP_VY, JUMPER_CD, JUMPER_RANGE, 0.0f, 0.0f,
       0.0f, 0.0f},
      {INSECT_W, INSECT_H, INSECT_HP, INSECT_DMG, 0.0f, INSECT_PTS, INSECT_VX,
       INSECT_DRIFT, INSECT_FREQ, INSECT_AMP, 0.0f, 0.0f, 0.0f, 0.0f},
      {LEOPARD_W, LEOPARD_H, LEOPARD_HP, LEOPARD_DMG, LEOPARD_SPD, LEOPARD_PTS,
       LEOPARD_DASH_VX, LEOPARD_RANGE_X, LEOPARD_RANGE_Y, LEOPARD_DASH_T,
       LEOPARD_REST_T, 0.0f, 0.0f, 0.0f},
      {SHOOTER_W, SHOOTER_H, SHOOTER_HP, SHOOTER_DMG, 0.0f, SHOOTER_PTS,
       SHOOTER_RANGE_X, SHOOTER_RANGE_Y, SHOOTER_CD, 0.0f, 0.0f, 0.0f, 0.0f,
       0.0f},
      {TRIBAL_W, TRIBAL_H, TRIBAL_HP, TRIBAL_DMG, TRIBAL_SPD, TRIBAL_PTS,
       TRIBAL_STALK_VX, TRIBAL_LUNGE_VX, TRIBAL_DETECT_X, TRIBAL_DETECT_Y,
       TRIBAL_WINDUP_DIST, TRIBAL_WINDUP_T, TRIBAL_LUNGE_T, TRIBAL_REST_T},
      {FISH_W, FISH_H, FISH_HP, FISH_DMG, 0.0f, FISH_PTS, FISH_LEAP_VY, FISH_CD,
       0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}};

  // Stage clear points and speed-run bonus tiers
  const int STAGE_CLEAR_PTS_0 = 250, STAGE_CLEAR_PTS_1 = 1000,
            STAGE_CLEAR_PTS_2 = 1500;
  const int STAGE_CLEAR_PTS_3 = 2000, STAGE_CLEAR_PTS_4 = 3000;
  const int L1_TIME_TIER_1 = 60, L1_TIME_TIER_2 = 45, L1_TIME_TIER_3 = 30;
  const int L1_BONUS_TIER_1 = 500, L1_BONUS_TIER_2 = 1000,
            L1_BONUS_TIER_3 = 1200;
  const int LX_TIME_TIER_1 = 120, LX_TIME_TIER_2 = 90, LX_TIME_TIER_3 = 75;
  const int LX_BONUS_TIER_1 = 1500, LX_BONUS_TIER_2 = 2000,
            LX_BONUS_TIER_3 = 2500;

  const int level_points[MAX_STAGES] = {STAGE_CLEAR_PTS_0, STAGE_CLEAR_PTS_1,
                                        STAGE_CLEAR_PTS_2, STAGE_CLEAR_PTS_3,
                                        STAGE_CLEAR_PTS_4};
  const int l1_limit[LEVEL_BONUS_TIERS] = {L1_TIME_TIER_1, L1_TIME_TIER_2,
                                           L1_TIME_TIER_3};
  const int l1_bonus[LEVEL_BONUS_TIERS] = {L1_BONUS_TIER_1, L1_BONUS_TIER_2,
                                           L1_BONUS_TIER_3};
  const int lx_limit[LEVEL_BONUS_TIERS] = {LX_TIME_TIER_1, LX_TIME_TIER_2,
                                           LX_TIME_TIER_3};
  const int lx_bonus[LEVEL_BONUS_TIERS] = {LX_BONUS_TIER_1, LX_BONUS_TIER_2,
                                           LX_BONUS_TIER_3};

  unsigned int rng_state = static_cast<unsigned int>(time(nullptr));

  Texture textures[MAX_TEXTURES];
  Sprite sprite;
  Font font;
  bool font_ready = false;
  Text ui_text;

  bool audio_enabled = false;
  SoundBuffer sfx_buffers[MAX_SFX];
  Sound sfx_pool[SFX_POOL_SIZE];
  int sfx_cursor = 0;

  Music menu_music;
  Music level_music;
  bool menu_music_ok = false;
  bool level_music_ok = false;

  load_game_assets(textures, MAX_TEXTURES, font, font_ready, audio_enabled,
                   sfx_buffers, MAX_SFX, menu_music, menu_music_ok, level_music,
                   level_music_ok);
  if (font_ready) {
    ui_text.setFont(font);
  }

  int game_info[GAME_FIELDS] = {};
  float player_motion[PLAYER_FLOAT_FIELDS] = {};
  int player_stats[PLAYER_INT_FIELDS] = {};
  char **grid = nullptr;
  int level_columns = 0;
  int level_rows = 0;
  int *tile_timer = nullptr;
  int *tile_state = nullptr;
  float start_x = 0.0f;
  float start_y = 0.0f;
  int exit_col = -1;
  int exit_row = -1;

  float enemy_floats[MAX_ENEMIES][ENEMY_FLOAT_FIELDS] = {};
  int enemy_ints[MAX_ENEMIES][ENEMY_INT_FIELDS] = {};
  float shot_floats[MAX_SHOTS][SHOT_FLOAT_FIELDS] = {};
  int shot_ints[MAX_SHOTS][SHOT_INT_FIELDS] = {};
  float effect_floats[MAX_EFFECTS][EFFECT_FLOAT_FIELDS] = {};
  int effect_ints[MAX_EFFECTS][EFFECT_INT_FIELDS] = {};
  float pickup_floats[MAX_PICKUPS][PICKUP_FLOAT_FIELDS] = {};
  int pickup_ints[MAX_PICKUPS][PICKUP_INT_FIELDS] = {};

  int kill_tick_history[ENEMY_TYPE_COUNT][KILL_HISTORY_SIZE];
  int kill_history_next[ENEMY_TYPE_COUNT] = {};
  reset_kill_history(kill_tick_history, kill_history_next, ENEMY_TYPE_COUNT,
                     KILL_HISTORY_SIZE);

  int message_kind = MESSAGE_STAGE_NAME;

  RenderWindow window(VideoMode(static_cast<unsigned int>(SCREEN_W),
                                static_cast<unsigned int>(SCREEN_H)),
                      WINDOW_TITLE);
  window.setFramerateLimit(static_cast<unsigned int>(TICKS_PER_SEC));

  Clock clock;
  float accumulator = 0.0f;
  bool jump_held = false;
  bool attack_held = false;
  bool switch_held = false;

  while (window.isOpen()) {
    Event event;
    while (window.pollEvent(event)) {
      if (event.type == Event::Closed) {
        window.close();
      }
    }

    bool left_pressed = Keyboard::isKeyPressed(Keyboard::Left) ||
                        Keyboard::isKeyPressed(Keyboard::A);
    bool right_pressed = Keyboard::isKeyPressed(Keyboard::Right) ||
                         Keyboard::isKeyPressed(Keyboard::D);
    bool up_pressed = Keyboard::isKeyPressed(Keyboard::Up) ||
                      Keyboard::isKeyPressed(Keyboard::W);
    bool down_pressed = Keyboard::isKeyPressed(Keyboard::Down) ||
                        Keyboard::isKeyPressed(Keyboard::S);

    bool jump_down = Keyboard::isKeyPressed(Keyboard::Space);
    bool attack_down = Keyboard::isKeyPressed(Keyboard::J) ||
                       Keyboard::isKeyPressed(Keyboard::Z) ||
                       Keyboard::isKeyPressed(Keyboard::K) ||
                       Keyboard::isKeyPressed(Keyboard::F);
    bool switch_down = Keyboard::isKeyPressed(Keyboard::Q) ||
                       Keyboard::isKeyPressed(Keyboard::X) ||
                       Keyboard::isKeyPressed(Keyboard::Tab);

    bool jump_just_pressed = jump_down && !jump_held;
    bool attack_just_pressed = attack_down && !attack_held;
    bool switch_just_pressed = switch_down && !switch_held;

    jump_held = jump_down;
    attack_held = attack_down;
    switch_held = switch_down;

    int menu_stage_choice = -1;
    if (game_info[GAME_MODE] == MODE_MENU) {
      if (Keyboard::isKeyPressed(Keyboard::T) ||
          Keyboard::isKeyPressed(Keyboard::Num0)) {
        menu_stage_choice = STAGE_TUTORIAL;
      } else if (Keyboard::isKeyPressed(Keyboard::Num1)) {
        menu_stage_choice = STAGE_LEVEL1;
      } else if (Keyboard::isKeyPressed(Keyboard::Num2)) {
        menu_stage_choice = STAGE_LEVEL2;
      } else if (Keyboard::isKeyPressed(Keyboard::Num3)) {
        menu_stage_choice = STAGE_LEVEL3;
      } else if (Keyboard::isKeyPressed(Keyboard::Num4) ||
                 Keyboard::isKeyPressed(Keyboard::X)) {
        menu_stage_choice = STAGE_LEVELX;
      }
    }

    Time frame_dt = clock.restart();
    float elapsed = frame_dt.asSeconds();
    if (elapsed > MAX_FRAME_SECONDS) {
      elapsed = MAX_FRAME_SECONDS;
    }
    accumulator += elapsed;

    bool ticked = false;
    int guard = 0;
    while (accumulator >= FIXED_DT && guard < MAX_CATCHUP_STEPS) {
      accumulator -= FIXED_DT;
      guard++;
      ticked = true;

      bool tick_jump = jump_just_pressed;
      bool tick_attack = attack_just_pressed;
      bool tick_switch = switch_just_pressed;
      jump_just_pressed = false;
      attack_just_pressed = false;
      switch_just_pressed = false;

      int &state = game_info[GAME_MODE];
      if (state == MODE_MENU) {
        int chosen = menu_stage_choice;
        if (chosen < 0 && tick_jump) {
          chosen = STAGE_TUTORIAL;
        }
        if (chosen >= 0) {
          menu_stage_choice = -1;
          play_sfx(audio_enabled, sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE,
                   sfx_cursor, SFX_MENU, VOL_MENU_SELECT);
          game_info[GAME_SCORE] = 0;
          game_info[GAME_DEATHS] = 0;
          game_info[GAME_DAMAGED] = 0;
          reset_kill_history(kill_tick_history, kill_history_next,
                             ENEMY_TYPE_COUNT, KILL_HISTORY_SIZE);
          if (!prepare_stage(chosen, game_info, player_motion, player_stats,
                             grid, level_columns, level_rows, tile_timer,
                             tile_state, start_x, start_y, exit_col, exit_row,
                             enemy_floats, enemy_ints, MAX_ENEMIES, shot_ints,
                             MAX_SHOTS, effect_ints, MAX_EFFECTS, pickup_ints,
                             MAX_PICKUPS, enemy_type_settings, ENEMY_TYPE_COUNT,
                             TILE_SIZE, message_kind, rng_state) &&
              chosen == STAGE_TUTORIAL) {
            prepare_stage(STAGE_LEVEL1, game_info, player_motion, player_stats,
                          grid, level_columns, level_rows, tile_timer,
                          tile_state, start_x, start_y, exit_col, exit_row,
                          enemy_floats, enemy_ints, MAX_ENEMIES, shot_ints,
                          MAX_SHOTS, effect_ints, MAX_EFFECTS, pickup_ints,
                          MAX_PICKUPS, enemy_type_settings, ENEMY_TYPE_COUNT,
                          TILE_SIZE, message_kind, rng_state);
          }
        }
        continue;
      }

      if (state == MODE_STAGE_INTRO) {
        if (game_info[GAME_MODE_TIMER] > 0) {
          game_info[GAME_MODE_TIMER]--;
        }
        if (game_info[GAME_MODE_TIMER] <= 0) {
          state = MODE_PLAYING;
        }
        continue;
      }

      if (state == MODE_STAGE_CLEAR) {
        if (game_info[GAME_MODE_TIMER] > 0) {
          game_info[GAME_MODE_TIMER]--;
        }
        if (game_info[GAME_MODE_TIMER] <= 0) {
          if (game_info[GAME_STAGE] + 1 < MAX_STAGES) {
            prepare_stage(game_info[GAME_STAGE] + 1, game_info, player_motion,
                          player_stats, grid, level_columns, level_rows,
                          tile_timer, tile_state, start_x, start_y, exit_col,
                          exit_row, enemy_floats, enemy_ints, MAX_ENEMIES,
                          shot_ints, MAX_SHOTS, effect_ints, MAX_EFFECTS,
                          pickup_ints, MAX_PICKUPS, enemy_type_settings,
                          ENEMY_TYPE_COUNT, TILE_SIZE, message_kind, rng_state);
          } else {
            state = MODE_VICTORY;
          }
        }
        continue;
      }

      if (state == MODE_GAME_OVER) {
        if (tick_jump) {
          reset_kill_history(kill_tick_history, kill_history_next,
                             ENEMY_TYPE_COUNT, KILL_HISTORY_SIZE);
          prepare_stage(game_info[GAME_STAGE], game_info, player_motion,
                        player_stats, grid, level_columns, level_rows,
                        tile_timer, tile_state, start_x, start_y, exit_col,
                        exit_row, enemy_floats, enemy_ints, MAX_ENEMIES,
                        shot_ints, MAX_SHOTS, effect_ints, MAX_EFFECTS,
                        pickup_ints, MAX_PICKUPS, enemy_type_settings,
                        ENEMY_TYPE_COUNT, TILE_SIZE, message_kind, rng_state);
          player_stats[STAT_INVULNERABLE_TICKS] = RETRY_INVULN_TICKS;
          state = MODE_PLAYING;
        }
        continue;
      }

      if (state == MODE_VICTORY) {
        if (tick_jump) {
          play_sfx(audio_enabled, sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE,
                   sfx_cursor, SFX_MENU, VOL_MENU_SELECT);
          state = MODE_MENU;
        }
        continue;
      }

      if (grid == nullptr) {
        continue;
      }

      // Active gameplay tick
      game_info[GAME_LEVEL_TICKS]++;
      game_info[GAME_ELECTRIC_TIMER]++;
      if (player_stats[STAT_INVULNERABLE_TICKS] > 0) {
        player_stats[STAT_INVULNERABLE_TICKS]--;
      }
      if (game_info[GAME_MESSAGE_TIMER] > 0) {
        game_info[GAME_MESSAGE_TIMER]--;
      }
      if (game_info[GAME_DAMAGE_FLASH] > 0) {
        game_info[GAME_DAMAGE_FLASH]--;
      }

      update_player(player_motion, player_stats, grid, level_columns,
                    level_rows, game_info[GAME_ELECTRIC_TIMER], TILE_SIZE,
                    left_pressed, right_pressed, up_pressed, down_pressed,
                    tick_jump, audio_enabled, sfx_buffers, sfx_pool, MAX_SFX,
                    SFX_POOL_SIZE, sfx_cursor);

      handle_weapons(
          player_motion, player_stats, grid, level_columns, level_rows,
          tile_timer, tile_state, enemy_floats, enemy_ints, MAX_ENEMIES,
          enemy_type_settings, ENEMY_TYPE_COUNT, shot_floats, shot_ints,
          MAX_SHOTS, game_info, kill_tick_history, kill_history_next,
          KILL_HISTORY_SIZE, TICKS_PER_SEC, effect_floats, effect_ints,
          MAX_EFFECTS, pickup_floats, pickup_ints, MAX_PICKUPS, TILE_SIZE,
          tick_attack, tick_switch, audio_enabled, sfx_buffers, sfx_pool,
          MAX_SFX, SFX_POOL_SIZE, sfx_cursor, rng_state);

      update_enemies(enemy_floats, enemy_ints, MAX_ENEMIES, enemy_type_settings,
                     ENEMY_TYPE_COUNT, grid, level_columns, level_rows,
                     player_motion, player_stats, shot_floats, shot_ints,
                     MAX_SHOTS, game_info, TILE_SIZE, audio_enabled,
                     sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE, sfx_cursor);

      update_shots(shot_floats, shot_ints, MAX_SHOTS, grid, level_columns,
                   level_rows, player_motion, player_stats, enemy_floats,
                   enemy_ints, MAX_ENEMIES, enemy_type_settings,
                   ENEMY_TYPE_COUNT, effect_floats, effect_ints, MAX_EFFECTS,
                   pickup_floats, pickup_ints, MAX_PICKUPS, game_info,
                   kill_tick_history, kill_history_next, KILL_HISTORY_SIZE,
                   TICKS_PER_SEC, TILE_SIZE, audio_enabled, sfx_buffers,
                   sfx_pool, MAX_SFX, SFX_POOL_SIZE, sfx_cursor, rng_state);

      update_effects(effect_ints, MAX_EFFECTS);
      update_pickups(pickup_floats, pickup_ints, MAX_PICKUPS, player_motion,
                     player_stats, audio_enabled, sfx_buffers, sfx_pool,
                     MAX_SFX, SFX_POOL_SIZE, sfx_cursor);

      update_stage_tiles(grid, level_columns, level_rows, tile_timer,
                         tile_state, player_motion, player_stats, game_info,
                         TILE_SIZE, TICKS_PER_SEC, audio_enabled, sfx_buffers,
                         sfx_pool, MAX_SFX, SFX_POOL_SIZE, sfx_cursor);

      if (player_stats[STAT_HEALTH] <= 0 && state == MODE_PLAYING) {
        player_stats[STAT_HEALTH] = 0;
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE,
                 sfx_cursor, SFX_DEATH, VOL_DEATH);
        game_info[GAME_DEATHS]++;
        game_info[GAME_SCORE] = death_penalty(game_info[GAME_SCORE]);
        state = MODE_GAME_OVER;
      }

      if (state == MODE_GAME_OVER) {
        for (int i = 0; i < MAX_SHOTS; i++) {
          shot_ints[i][SHOT_ACTIVE] = 0;
        }
        player_stats[STAT_ON_VINE] = 0;
        player_stats[STAT_ON_LADDER] = 0;
        continue;
      }

      // Periodic health pickup spawn on current screen page
      float world_w_f = static_cast<float>(level_columns * TILE_SIZE);
      game_info[GAME_HEALTH_TIMER]++;
      if (game_info[GAME_HEALTH_TIMER] >= HEALTH_SPAWN_INTERVAL) {
        game_info[GAME_HEALTH_TIMER] = 0;
        float hx = clamp_float(
            static_cast<float>(game_info[GAME_CAMERA_X] +
                               random_int(rng_state, HEALTH_SPAWN_MIN_X,
                                          SCREEN_W - HEALTH_SPAWN_RIGHT_GAP)),
            PICKUP_EDGE_LEFT, world_w_f - PICKUP_EDGE_RIGHT);
        float hy = player_motion[PLAYER_POS_Y];
        spawn_pickup(pickup_floats, pickup_ints, MAX_PICKUPS,
                     PICKUP_KIND_HEALTH, hx, hy, HEALTH_LIFETIME);
      }

      // Flip-screen camera (snaps in SCREEN_W steps)
      float player_center_x =
          player_motion[PLAYER_POS_X] +
          static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f;
      int screen_page =
          max_int(0, static_cast<int>(player_center_x) / SCREEN_W);
      int max_cam = max_int(0, level_columns * TILE_SIZE - SCREEN_W);
      game_info[GAME_CAMERA_X] = clamp_int(screen_page * SCREEN_W, 0, max_cam);

      // Exit check
      float tile_size_f = static_cast<float>(TILE_SIZE);
      int left_col =
          clamp_int(static_cast<int>(player_motion[PLAYER_POS_X] / tile_size_f),
                    0, level_columns - 1);
      int right_col =
          clamp_int(static_cast<int>(
                        (player_motion[PLAYER_POS_X] +
                         static_cast<float>(player_stats[STAT_WIDTH]) - 1.0f) /
                        tile_size_f),
                    0, level_columns - 1);
      int top_row =
          clamp_int(static_cast<int>(player_motion[PLAYER_POS_Y] / tile_size_f),
                    0, level_rows - 1);
      int bottom_row =
          clamp_int(static_cast<int>(
                        (player_motion[PLAYER_POS_Y] +
                         static_cast<float>(player_stats[STAT_HEIGHT]) - 1.0f) /
                        tile_size_f),
                    0, level_rows - 1);

      bool found_exit = false;
      for (int row = top_row; row <= bottom_row; row++) {
        for (int col = left_col; col <= right_col; col++) {
          if (grid[row][col] == TILE_EXIT) {
            found_exit = true;
          }
        }
      }

      if (found_exit) {
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE,
                 sfx_cursor, SFX_CLEAR, VOL_CLEAR);
        int stage = game_info[GAME_STAGE];
        game_info[GAME_SCORE] += level_points[stage];
        float seconds = static_cast<float>(game_info[GAME_LEVEL_TICKS]) /
                        static_cast<float>(TICKS_PER_SEC);
        if (stage == STAGE_LEVEL1) {
          for (int i = 0; i < LEVEL_BONUS_TIERS; i++) {
            if (seconds < static_cast<float>(l1_limit[i])) {
              game_info[GAME_SCORE] += l1_bonus[i];
              break;
            }
          }
        } else if (stage >= STAGE_LEVEL2) {
          for (int i = 0; i < LEVEL_BONUS_TIERS; i++) {
            if (seconds < static_cast<float>(lx_limit[i])) {
              game_info[GAME_SCORE] += lx_bonus[i];
              break;
            }
          }
        }
        state = MODE_STAGE_CLEAR;
        game_info[GAME_MODE_TIMER] = STAGE_CLEAR_TICKS;
        message_kind = MESSAGE_LEVEL_CLEAR;
        game_info[GAME_MESSAGE_TIMER] = MESSAGE_CLEAR_TICKS;
      }
    }

    if (!ticked) {
      sleep(milliseconds(1));
      continue;
    }

    update_music(game_info[GAME_MODE] == MODE_MENU, menu_music, menu_music_ok,
                 level_music, level_music_ok);

    window.clear(Color::Black);

    if (game_info[GAME_MODE] == MODE_MENU || grid == nullptr) {
      draw_menu_screen(window, sprite, textures, MAX_TEXTURES, ui_text,
                       font_ready, SCREEN_W, SCREEN_H);
      window.display();
      continue;
    }

    draw_background(window, sprite, textures, MAX_TEXTURES,
                    game_info[GAME_STAGE], SCREEN_W, SCREEN_H);
    draw_tiles(window, sprite, textures, MAX_TEXTURES, grid, level_columns,
               level_rows, game_info[GAME_CAMERA_X],
               game_info[GAME_ELECTRIC_TIMER], game_info[GAME_STAGE], TILE_SIZE,
               SCREEN_W);
    draw_world_entities(window, sprite, textures, MAX_TEXTURES, enemy_floats,
                        enemy_ints, MAX_ENEMIES, shot_floats, shot_ints,
                        MAX_SHOTS, effect_floats, effect_ints, MAX_EFFECTS,
                        pickup_floats, pickup_ints, MAX_PICKUPS, player_motion,
                        player_stats, game_info[GAME_CAMERA_X],
                        game_info[GAME_LEVEL_TICKS]);
    draw_hud_and_overlays(window, ui_text, font_ready, game_info, player_stats,
                          message_kind, SCREEN_W, SCREEN_H, TICKS_PER_SEC);

    window.display();
  }

  free_level(grid, level_columns, level_rows, tile_timer, tile_state);
  return 0;
}

// ===========================================================================
// 1. Small Helpers: Maths, Random, Audio & Text
// ===========================================================================

float clamp_float(float value, float low, float high) {
  if (high < low) {
    return low;
  }
  if (value < low) {
    return low;
  }
  if (value > high) {
    return high;
  }
  return value;
}

int clamp_int(int value, int low, int high) {
  if (high < low) {
    return low;
  }
  if (value < low) {
    return low;
  }
  if (value > high) {
    return high;
  }
  return value;
}

int max_int(int a, int b) { return a > b ? a : b; }

float min_float(float a, float b) { return a < b ? a : b; }

bool boxes_overlap(float ax, float ay, float aw, float ah, float bx, float by,
                   float bw, float bh) {
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

unsigned int next_random(unsigned int &rng_state) {
  const unsigned int LCG_MULTIPLIER = 1664525u;
  const unsigned int LCG_INCREMENT = 1013904223u;
  rng_state = rng_state * LCG_MULTIPLIER + LCG_INCREMENT;
  return rng_state;
}

int random_int(unsigned int &rng_state, int low, int high) {
  if (high <= low) {
    return low;
  }
  unsigned int span = static_cast<unsigned int>(high - low + 1);
  return low + static_cast<int>((next_random(rng_state) >> 8) % span);
}

void play_sfx(bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor, int id,
              float vol) {
  if (!audio_enabled || id < 0 || id >= sfx_count) {
    return;
  }
  sfx_pool[sfx_cursor].setBuffer(sfx_buffers[id]);
  sfx_pool[sfx_cursor].setVolume(vol);
  sfx_pool[sfx_cursor].play();
  sfx_cursor = (sfx_cursor + 1) % pool_size;
}

bool load_texture_fallback(Texture &texture, const char *primary_path,
                           const char *secondary_path) {
  if (texture.loadFromFile(primary_path)) {
    return true;
  }
  if (secondary_path != nullptr && texture.loadFromFile(secondary_path)) {
    return true;
  }
  return false;
}

void draw_text(RenderWindow &window, Text &ui_text, bool font_ready,
               const char *str, float x, float y, unsigned int char_size,
               Color color) {
  if (!font_ready || str == nullptr) {
    return;
  }
  ui_text.setString(str);
  ui_text.setCharacterSize(char_size);
  ui_text.setFillColor(color);
  ui_text.setPosition(x, y);
  window.draw(ui_text);
}

void draw_text_center(RenderWindow &window, Text &ui_text, bool font_ready,
                      const char *str, int char_count, float y,
                      unsigned int char_size, Color color, int screen_w) {
  const float GLYPH_WIDTH_RATIO = 0.6f;
  float text_width = static_cast<float>(char_count) *
                     static_cast<float>(char_size) * GLYPH_WIDTH_RATIO;
  float centered_x = (static_cast<float>(screen_w) - text_width) / 2.0f;
  draw_text(window, ui_text, font_ready, str, centered_x, y, char_size, color);
}

float draw_number(RenderWindow &window, Text &ui_text, bool font_ready,
                  int value, float x, float y, unsigned int char_size,
                  Color color) {
  const int DECIMAL_BASE = 10;
  const float GLYPH_WIDTH_RATIO = 0.6f;
  const char *digit_text[DECIMAL_BASE] = {"0", "1", "2", "3", "4",
                                          "5", "6", "7", "8", "9"};
  if (value < 0) {
    value = 0;
  }

  int divisor = 1;
  while (value / divisor >= DECIMAL_BASE) {
    divisor *= DECIMAL_BASE;
  }

  float pen_x = x;
  float advance = static_cast<float>(char_size) * GLYPH_WIDTH_RATIO;
  while (divisor > 0) {
    int digit = (value / divisor) % DECIMAL_BASE;
    draw_text(window, ui_text, font_ready, digit_text[digit], pen_x, y,
              char_size, color);
    pen_x += advance;
    divisor /= DECIMAL_BASE;
  }
  return pen_x;
}

// ===========================================================================
// 2. Level Grid, File Loading & Memory Cleanup
// ===========================================================================

char tile_at(char **grid, int level_columns, int level_rows, int row, int col) {
  const char TILE_EMPTY = '.';
  if (grid == nullptr || row < 0 || row >= level_rows || col < 0 ||
      col >= level_columns) {
    return TILE_EMPTY;
  }
  return grid[row][col];
}

bool is_crumbling_tile(char c) {
  const char TILE_CRUMBLE = 'c';
  const char TILE_CRUMBLE_ALT = 'C';
  return c == TILE_CRUMBLE || c == TILE_CRUMBLE_ALT;
}

bool is_vine_tile(char c) {
  const char TILE_VINE = 'v';
  const char TILE_VINE_ALT = 'V';
  return c == TILE_VINE || c == TILE_VINE_ALT;
}

bool tile_solid(char **grid, int level_columns, int level_rows, int row,
                int col, int electric_timer) {
  const char TILE_SOLID = '#';
  const char TILE_BELT_RIGHT = '>';
  const char TILE_BELT_LEFT = '<';
  const char TILE_ELECTRIC = 'Z';
  const int ELECTRIC_CYCLE_TICKS = 60;
  const int ELECTRIC_CYCLE_STEPS = 5;
  const int ELECTRIC_ON_STEPS = 3;

  if (col < 0 || col >= level_columns) {
    return true;
  }
  if (row < 0 || row >= level_rows) {
    return false;
  }

  char c = grid[row][col];
  if (c == TILE_SOLID || is_crumbling_tile(c) || c == TILE_BELT_RIGHT ||
      c == TILE_BELT_LEFT) {
    return true;
  }
  if (c == TILE_ELECTRIC) {
    return (electric_timer / ELECTRIC_CYCLE_TICKS) % ELECTRIC_CYCLE_STEPS <
           ELECTRIC_ON_STEPS;
  }
  return false;
}

bool box_solid(char **grid, int level_columns, int level_rows, float x, float y,
               float w, float h, int electric_timer, int tile_size) {
  const float COLLISION_EPS = 0.01f;
  float tile_size_f = static_cast<float>(tile_size);
  int left = static_cast<int>(floor(x / tile_size_f));
  int right = static_cast<int>(floor((x + w - COLLISION_EPS) / tile_size_f));
  int top = static_cast<int>(floor(y / tile_size_f));
  int bottom = static_cast<int>(floor((y + h - COLLISION_EPS) / tile_size_f));

  for (int row = top; row <= bottom; row++) {
    for (int col = left; col <= right; col++) {
      if (tile_solid(grid, level_columns, level_rows, row, col,
                     electric_timer)) {
        return true;
      }
    }
  }
  return false;
}

// Frees all dynamic memory in reverse allocation order.
void free_level(char **&grid, int &level_columns, int &level_rows,
                int *&tile_timer, int *&tile_state) {
  if (tile_state != nullptr) {
    delete[] tile_state;
    tile_state = nullptr;
  }
  if (tile_timer != nullptr) {
    delete[] tile_timer;
    tile_timer = nullptr;
  }
  if (grid != nullptr) {
    for (int i = level_rows - 1; i >= 0; i--) {
      delete[] grid[i];
    }
    delete[] grid;
    grid = nullptr;
  }
  level_columns = 0;
  level_rows = 0;
}

bool open_level_file(ifstream &file, int stage) {
  const int MAX_STAGES = 5;
  const char *paths[MAX_STAGES] = {"levels/tutorial.txt", "levels/level1.txt",
                                   "levels/level2.txt", "levels/level3.txt",
                                   "levels/levelx.txt"};

  int idx = clamp_int(stage, 0, MAX_STAGES - 1);
  file.clear();
  file.open(paths[idx]);
  return file.is_open();
}

bool measure_level(int stage, int &rows, int &columns) {
  ifstream file;
  if (!open_level_file(file, stage)) {
    return false;
  }

  rows = 0;
  columns = 0;
  int line_length = 0;
  char ch = '\0';
  while (file.get(ch)) {
    if (ch == '\n') {
      rows++;
      columns = max_int(columns, line_length);
      line_length = 0;
    } else if (ch != '\r') {
      line_length++;
    }
  }
  if (line_length > 0) {
    rows++;
    columns = max_int(columns, line_length);
  }
  file.close();
  return rows > 0 && columns > 0;
}

char **load_level(int stage, int &level_columns, int &level_rows,
                  float &start_x, float &start_y, int &exit_col, int &exit_row,
                  int *&tile_timer, int *&tile_state, int tile_size,
                  int player_stand_h) {
  const char TILE_EMPTY = '.';
  const char TILE_SOLID = '#';
  const char TILE_PLATFORM = '=';
  const char TILE_BELT_RIGHT = '>';
  const char TILE_BELT_LEFT = '<';
  const char TILE_EXIT = 'X';
  const char TILE_PLAYER_START = 'P';

  int rows = 0;
  int columns = 0;
  if (!measure_level(stage, rows, columns)) {
    return nullptr;
  }

  ifstream file;
  if (!open_level_file(file, stage)) {
    return nullptr;
  }

  char **grid = new char *[rows];
  for (int i = 0; i < rows; i++) {
    grid[i] = new char[columns];
    for (int j = 0; j < columns; j++) {
      grid[i][j] = TILE_EMPTY;
    }
  }

  start_x = static_cast<float>(tile_size);
  start_y = static_cast<float>((rows - 1) * tile_size - player_stand_h);
  exit_col = -1;
  exit_row = -1;

  int row = 0;
  int col = 0;
  char ch = '\0';
  while (row < rows && file.get(ch)) {
    if (ch == '\n') {
      row++;
      col = 0;
    } else if (ch != '\r') {
      if (col < columns) {
        grid[row][col] = ch;
        if (ch == TILE_PLAYER_START) {
          start_x = static_cast<float>(col * tile_size);
          start_y = static_cast<float>((row + 1) * tile_size - player_stand_h);
          grid[row][col] = TILE_EMPTY;
        }
        if (ch == TILE_EXIT) {
          exit_col = col;
          exit_row = row;
        }
      }
      col++;
    }
  }
  file.close();

  if (exit_col < 0 && columns >= 2 && rows >= 2) {
    int fallback_col = columns - 2;
    int fallback_row = rows - 2;
    for (int r = rows - 1; r >= 1; r--) {
      char below = grid[r][fallback_col];
      if ((below == TILE_SOLID || below == TILE_PLATFORM ||
           below == TILE_BELT_RIGHT || below == TILE_BELT_LEFT ||
           is_crumbling_tile(below)) &&
          grid[r - 1][fallback_col] == TILE_EMPTY) {
        fallback_row = r - 1;
        break;
      }
    }
    grid[fallback_row][fallback_col] = TILE_EXIT;
    exit_col = fallback_col;
    exit_row = fallback_row;
  }

  level_columns = columns;
  level_rows = rows;
  tile_timer = new int[rows * columns]();
  tile_state = new int[rows * columns]();
  return grid;
}

// ===========================================================================
// 3. Enemy Spawning & Scoring
// ===========================================================================

void spawn_enemy(float enemy_floats[][7], int enemy_ints[][9], int max_enemies,
                 const float enemy_type_settings[][14], int enemy_type_count,
                 int type, float x, float y, unsigned int &rng_state) {
  const int CFG_WIDTH = 0, CFG_HEIGHT = 1, CFG_HEALTH = 2;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2, ENEMY_VEL_Y = 3;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5, ENEMY_WATER_Y = 6;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2;
  const int ENEMY_MAX_HEALTH = 3, ENEMY_DIRECTION = 4, ENEMY_STATE = 5;
  const int ENEMY_TIMER = 6, ENEMY_GROUNDED = 7, ENEMY_SCORED = 8;
  const int ENEMY_TIMER_MIN = 20, ENEMY_TIMER_MAX = 80;

  if (type < 0 || type >= enemy_type_count) {
    return;
  }

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE]) {
      enemy_ints[i][ENEMY_ACTIVE] = 1;
      enemy_ints[i][ENEMY_KIND] = type;
      enemy_floats[i][ENEMY_X] = x;
      enemy_floats[i][ENEMY_Y] = y;
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_floats[i][ENEMY_VEL_Y] = 0.0f;
      enemy_floats[i][ENEMY_WIDTH] = enemy_type_settings[type][CFG_WIDTH];
      enemy_floats[i][ENEMY_HEIGHT] = enemy_type_settings[type][CFG_HEIGHT];
      enemy_floats[i][ENEMY_WATER_Y] = y + enemy_floats[i][ENEMY_HEIGHT];
      enemy_ints[i][ENEMY_HEALTH] =
          static_cast<int>(enemy_type_settings[type][CFG_HEALTH]);
      enemy_ints[i][ENEMY_MAX_HEALTH] = enemy_ints[i][ENEMY_HEALTH];
      enemy_ints[i][ENEMY_DIRECTION] =
          (random_int(rng_state, 0, 1) == 0) ? -1 : 1;
      enemy_ints[i][ENEMY_STATE] = 0;
      enemy_ints[i][ENEMY_TIMER] =
          random_int(rng_state, ENEMY_TIMER_MIN, ENEMY_TIMER_MAX);
      enemy_ints[i][ENEMY_GROUNDED] = 0;
      enemy_ints[i][ENEMY_SCORED] = 0;
      return;
    }
  }
}

int parse_enemy_token(char c) {
  const int KIND_CRAWLER = 0, KIND_JUMPER = 1, KIND_INSECT = 2;
  const int KIND_LEOPARD = 3, KIND_SHOOTER = 4, KIND_TRIBAL = 5, KIND_FISH = 6;

  if (c >= '0' && c <= '6') {
    return c - '0';
  }
  if (c == 'e' || c == 'E') {
    return KIND_CRAWLER;
  }
  if (c == 'j' || c == 'J') {
    return KIND_JUMPER;
  }
  if (c == 'i' || c == 'I') {
    return KIND_INSECT;
  }
  if (c == 'l' || c == 'L') {
    return KIND_LEOPARD;
  }
  if (c == 's' || c == 'S' || c == 'g' || c == 'G') {
    return KIND_SHOOTER;
  }
  if (c == 't' || c == 'T' || c == 'w' || c == 'B') {
    return KIND_TRIBAL;
  }
  if (c == 'f') {
    return KIND_FISH;
  }
  return -1;
}

void spawn_map_enemies(char **grid, int level_columns, int level_rows,
                       float enemy_floats[][7], int enemy_ints[][9],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int stage, int tile_size,
                       unsigned int &rng_state) {
  const int CFG_HEIGHT = 1;
  const char TILE_EMPTY = '.', TILE_SOLID = '#', TILE_PLATFORM = '=';
  const char TILE_BELT_RIGHT = '>', TILE_BELT_LEFT = '<';
  const int MAX_STAGES = 5, STAGE_POOL_SIZE = 3;
  const int FALLBACK_START_COL = 6, FALLBACK_END_GAP = 4, FALLBACK_STEP = 8;
  const int KIND_CRAWLER = 0, KIND_JUMPER = 1, KIND_INSECT = 2;
  const int KIND_LEOPARD = 3, KIND_SHOOTER = 4, KIND_TRIBAL = 5, KIND_FISH = 6;

  float tile_size_f = static_cast<float>(tile_size);
  int spawned = 0;

  for (int row = 0; row < level_rows; row++) {
    for (int col = 0; col < level_columns; col++) {
      int type = parse_enemy_token(grid[row][col]);
      if (type >= 0) {
        float x = static_cast<float>(col) * tile_size_f;
        float y = static_cast<float>(row + 1) * tile_size_f -
                  enemy_type_settings[type][CFG_HEIGHT];
        spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                    enemy_type_count, type, x, y, rng_state);
        grid[row][col] = TILE_EMPTY;
        spawned++;
      }
    }
  }

  if (spawned == 0) {
    const int stage_pool[MAX_STAGES][STAGE_POOL_SIZE] = {
        {KIND_CRAWLER, KIND_SHOOTER, KIND_CRAWLER},
        {KIND_CRAWLER, KIND_JUMPER, KIND_SHOOTER},
        {KIND_FISH, KIND_INSECT, KIND_SHOOTER},
        {KIND_LEOPARD, KIND_TRIBAL, KIND_INSECT},
        {KIND_TRIBAL, KIND_LEOPARD, KIND_SHOOTER}};
    int s_idx = clamp_int(stage, 0, MAX_STAGES - 1);
    int pick = 0;

    for (int col = FALLBACK_START_COL; col < level_columns - FALLBACK_END_GAP;
         col += FALLBACK_STEP) {
      for (int row = level_rows - 2; row >= 2; row--) {
        char below = grid[row + 1][col];
        if ((below == TILE_SOLID || below == TILE_PLATFORM ||
             below == TILE_BELT_RIGHT || below == TILE_BELT_LEFT ||
             is_crumbling_tile(below)) &&
            grid[row][col] == TILE_EMPTY) {
          int type = stage_pool[s_idx][pick % STAGE_POOL_SIZE];
          pick++;
          float x = static_cast<float>(col) * tile_size_f;
          float y = static_cast<float>(row + 1) * tile_size_f -
                    enemy_type_settings[type][CFG_HEIGHT];
          spawn_enemy(enemy_floats, enemy_ints, max_enemies,
                      enemy_type_settings, enemy_type_count, type, x, y,
                      rng_state);
          break;
        }
      }
    }
  }
}

void record_kill(int type, int level_ticks, int kill_tick_history[][32],
                 int kill_history_next[], int enemy_type_count,
                 int history_size) {
  if (type < 0 || type >= enemy_type_count) {
    return;
  }
  int slot = kill_history_next[type] % history_size;
  kill_tick_history[type][slot] = level_ticks;
  kill_history_next[type]++;
}

int recent_kills_all(int level_ticks, int window,
                     const int kill_tick_history[][32], int enemy_type_count,
                     int history_size) {
  int total = 0;
  for (int t = 0; t < enemy_type_count; t++) {
    for (int i = 0; i < history_size; i++) {
      if (kill_tick_history[t][i] >= level_ticks - window) {
        total++;
      }
    }
  }
  return total;
}

int award_kill(int type, int base_points, int level_ticks,
               int kill_tick_history[][32], int kill_history_next[],
               int enemy_type_count, int history_size, int ticks_per_sec,
               bool mid_air) {
  const int STREAK_DOUBLE_COUNT = 2, STREAK_DOUBLE_BONUS = 200;
  const int STREAK_TRIPLE_COUNT = 3, STREAK_TRIPLE_BONUS = 500;
  const int MID_AIR_BONUS = 350;

  record_kill(type, level_ticks, kill_tick_history, kill_history_next,
              enemy_type_count, history_size);
  int points = base_points;
  int streak = recent_kills_all(level_ticks, ticks_per_sec, kill_tick_history,
                                enemy_type_count, history_size);
  if (streak == STREAK_DOUBLE_COUNT) {
    points += STREAK_DOUBLE_BONUS;
  } else if (streak >= STREAK_TRIPLE_COUNT) {
    points += STREAK_TRIPLE_BONUS;
  }
  if (mid_air) {
    points += MID_AIR_BONUS;
  }
  return points;
}

int death_penalty(int score) {
  const int DEATH_SCORE_PENALTY = 200;
  score -= DEATH_SCORE_PENALTY;
  return score < 0 ? 0 : score;
}

// ===========================================================================
// 4. Player Movement, Vines & Damage
// ===========================================================================

void move_player_x(float player_motion[8], int player_stats[21], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const float COLLISION_EPS = 0.01f;

  if (amount == 0.0f) {
    return;
  }

  float tile_size_f = static_cast<float>(tile_size);
  float width_f = static_cast<float>(player_stats[STAT_WIDTH]);
  float height_f = static_cast<float>(player_stats[STAT_HEIGHT]);

  player_motion[PLAYER_POS_X] += amount;
  if (box_solid(grid, level_columns, level_rows, player_motion[PLAYER_POS_X],
                player_motion[PLAYER_POS_Y], width_f, height_f, electric_timer,
                tile_size)) {
    if (amount > 0.0f) {
      int col = static_cast<int>((player_motion[PLAYER_POS_X] + width_f) /
                                 tile_size_f);
      player_motion[PLAYER_POS_X] =
          static_cast<float>(col * tile_size) - width_f - COLLISION_EPS;
    } else {
      int col = static_cast<int>(player_motion[PLAYER_POS_X] / tile_size_f);
      player_motion[PLAYER_POS_X] =
          static_cast<float>((col + 1) * tile_size) + COLLISION_EPS;
    }
  }

  player_motion[PLAYER_POS_X] = clamp_float(
      player_motion[PLAYER_POS_X], 0.0f,
      static_cast<float>(level_columns * tile_size - player_stats[STAT_WIDTH]));
}

void move_player_y(float player_motion[8], int player_stats[21], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount, bool drop_through) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, PLAYER_VEL_Y = 3;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_GROUND_TILE = 3;
  const int STAT_ON_GROUND = 4;
  const char TILE_PLATFORM = '=';
  const float COLLISION_EPS = 0.01f, FOOT_INSET = 2.0f, GROUND_PROBE = 2.0f;

  float tile_size_f = static_cast<float>(tile_size);
  float width_f = static_cast<float>(player_stats[STAT_WIDTH]);
  float height_f = static_cast<float>(player_stats[STAT_HEIGHT]);

  float old_bottom = player_motion[PLAYER_POS_Y] + height_f;
  player_motion[PLAYER_POS_Y] += amount;
  bool landed = false;

  if (box_solid(grid, level_columns, level_rows, player_motion[PLAYER_POS_X],
                player_motion[PLAYER_POS_Y], width_f, height_f, electric_timer,
                tile_size)) {
    if (amount > 0.0f) {
      int row = static_cast<int>((player_motion[PLAYER_POS_Y] + height_f) /
                                 tile_size_f);
      player_motion[PLAYER_POS_Y] =
          static_cast<float>(row * tile_size) - height_f - COLLISION_EPS;
      landed = true;
    } else if (amount < 0.0f) {
      int row = static_cast<int>(player_motion[PLAYER_POS_Y] / tile_size_f);
      player_motion[PLAYER_POS_Y] =
          static_cast<float>((row + 1) * tile_size) + COLLISION_EPS;
    }
    player_motion[PLAYER_VEL_Y] = 0.0f;
  } else if (amount > 0.0f && !drop_through) {
    int row = static_cast<int>((player_motion[PLAYER_POS_Y] + height_f) /
                               tile_size_f);
    int left = static_cast<int>((player_motion[PLAYER_POS_X] + FOOT_INSET) /
                                tile_size_f);
    int right = static_cast<int>(
        (player_motion[PLAYER_POS_X] + width_f - FOOT_INSET) / tile_size_f);

    for (int col = left; col <= right; col++) {
      if (tile_at(grid, level_columns, level_rows, row, col) == TILE_PLATFORM &&
          old_bottom <= static_cast<float>(row * tile_size) + COLLISION_EPS) {
        player_motion[PLAYER_POS_Y] =
            static_cast<float>(row * tile_size) - height_f - COLLISION_EPS;
        player_motion[PLAYER_VEL_Y] = 0.0f;
        landed = true;
        break;
      }
    }
  }

  player_stats[STAT_ON_GROUND] = landed ? 1 : 0;
  int ground_row = static_cast<int>(
      (player_motion[PLAYER_POS_Y] + height_f + GROUND_PROBE) / tile_size_f);
  int ground_col = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_X] + width_f / 2.0f) /
                       tile_size_f),
      0, level_columns - 1);
  player_stats[STAT_GROUND_TILE] =
      tile_at(grid, level_columns, level_rows, ground_row, ground_col);
}

void detach_vine(float player_motion[8], int player_stats[21], bool left,
                 bool right, bool jump_away, bool jump_pressed,
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor) {
  const int PLAYER_VEL_X = 2, PLAYER_VEL_Y = 3;
  const int VINE_ANGLE = 6, VINE_SWING_SPEED = 7;
  const int STAT_ON_VINE = 7, STAT_VINE_LENGTH = 20;
  const int VINE_DEFAULT_LEN = 210, SFX_JUMP = 0;
  const float PLAYER_JUMP_SPEED = 20.0f, VINE_DROP_JUMP_FACTOR = 0.7f;
  const float VINE_AIR_PUSH = 3.5f, VOL_JUMP = 70.0f;

  float vine_len = player_stats[STAT_VINE_LENGTH] > 0
                       ? static_cast<float>(player_stats[STAT_VINE_LENGTH])
                       : static_cast<float>(VINE_DEFAULT_LEN);
  player_stats[STAT_ON_VINE] = 0;

  if (!jump_away) {
    player_motion[PLAYER_VEL_X] = 0.0f;
    player_motion[PLAYER_VEL_Y] = 0.0f;
    return;
  }

  player_motion[PLAYER_VEL_X] = cos(player_motion[VINE_ANGLE]) * vine_len *
                                player_motion[VINE_SWING_SPEED];
  player_motion[PLAYER_VEL_Y] =
      jump_pressed ? -PLAYER_JUMP_SPEED
                   : -PLAYER_JUMP_SPEED * VINE_DROP_JUMP_FACTOR;
  player_motion[PLAYER_VEL_X] +=
      (right ? VINE_AIR_PUSH : 0.0f) - (left ? VINE_AIR_PUSH : 0.0f);
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_JUMP, VOL_JUMP);
}

void update_vine(float player_motion[8], int player_stats[21], char **grid,
                 int level_columns, int level_rows, int electric_timer,
                 int tile_size, bool left, bool right, bool down,
                 bool jump_pressed, bool audio_enabled,
                 SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                 int pool_size, int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, PLAYER_VEL_X = 2,
            PLAYER_VEL_Y = 3;
  const int VINE_ANCHOR_X = 4, VINE_ANCHOR_Y = 5, VINE_ANGLE = 6,
            VINE_SWING_SPEED = 7;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2,
            STAT_ON_GROUND = 4;
  const int STAT_ON_VINE = 7, STAT_VINE_COLUMN = 19, STAT_VINE_LENGTH = 20;
  const int VINE_DEFAULT_LEN = 210;
  const float VINE_SWING_INPUT = 0.003f, VINE_PENDULUM = 0.0018f;
  const float VINE_DAMPING = 0.995f, VINE_MAX_SPEED = 0.08f;
  const float VINE_MAX_ANGLE = 1.2f, VINE_BOUNCE = 0.5f;

  float tile_size_f = static_cast<float>(tile_size);
  float vine_len = player_stats[STAT_VINE_LENGTH] > 0
                       ? static_cast<float>(player_stats[STAT_VINE_LENGTH])
                       : static_cast<float>(VINE_DEFAULT_LEN);
  int anchor_row = static_cast<int>(player_motion[VINE_ANCHOR_Y] / tile_size_f);

  if (player_stats[STAT_VINE_COLUMN] < 0 ||
      player_stats[STAT_VINE_COLUMN] >= level_columns ||
      !is_vine_tile(tile_at(grid, level_columns, level_rows, anchor_row,
                            player_stats[STAT_VINE_COLUMN]))) {
    player_stats[STAT_ON_VINE] = 0;
    return;
  }

  player_motion[VINE_SWING_SPEED] +=
      (right ? VINE_SWING_INPUT : 0.0f) - (left ? VINE_SWING_INPUT : 0.0f) -
      sin(player_motion[VINE_ANGLE]) * VINE_PENDULUM;
  player_motion[VINE_SWING_SPEED] *= VINE_DAMPING;
  player_motion[VINE_SWING_SPEED] = clamp_float(
      player_motion[VINE_SWING_SPEED], -VINE_MAX_SPEED, VINE_MAX_SPEED);
  float next_angle =
      clamp_float(player_motion[VINE_ANGLE] + player_motion[VINE_SWING_SPEED],
                  -VINE_MAX_ANGLE, VINE_MAX_ANGLE);

  float next_x = player_motion[VINE_ANCHOR_X] + sin(next_angle) * vine_len -
                 static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f;
  float next_y = player_motion[VINE_ANCHOR_Y] + cos(next_angle) * vine_len;
  next_x = clamp_float(
      next_x, 0.0f,
      static_cast<float>(level_columns * tile_size - player_stats[STAT_WIDTH]));
  next_y = clamp_float(
      next_y, 0.0f,
      static_cast<float>(level_rows * tile_size - player_stats[STAT_HEIGHT]));

  if (!box_solid(grid, level_columns, level_rows, next_x, next_y,
                 static_cast<float>(player_stats[STAT_WIDTH]),
                 static_cast<float>(player_stats[STAT_HEIGHT]), electric_timer,
                 tile_size)) {
    player_motion[VINE_ANGLE] = next_angle;
    player_motion[PLAYER_POS_X] = next_x;
    player_motion[PLAYER_POS_Y] = next_y;
  } else {
    player_motion[VINE_SWING_SPEED] =
        -player_motion[VINE_SWING_SPEED] * VINE_BOUNCE;
  }

  player_stats[STAT_ON_GROUND] = 0;
  player_motion[PLAYER_VEL_X] = 0.0f;
  player_motion[PLAYER_VEL_Y] = 0.0f;
  if (right) {
    player_stats[STAT_FACING] = 1;
  }
  if (left) {
    player_stats[STAT_FACING] = -1;
  }

  if (jump_pressed) {
    detach_vine(player_motion, player_stats, left, right, true, true,
                audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                sfx_cursor);
  } else if (down) {
    detach_vine(player_motion, player_stats, left, right, false, false,
                audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                sfx_cursor);
  }
}

void grab_vine(float player_motion[8], int player_stats[21], char **grid,
               int level_columns, int level_rows, int electric_timer,
               int tile_size, bool up) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, PLAYER_VEL_X = 2,
            PLAYER_VEL_Y = 3;
  const int VINE_ANCHOR_X = 4, VINE_ANCHOR_Y = 5, VINE_ANGLE = 6,
            VINE_SWING_SPEED = 7;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_ON_VINE = 7;
  const int STAT_VINE_COLUMN = 19, STAT_VINE_LENGTH = 20;
  const int VINE_MIN_CELLS = 3;

  if (!up || player_stats[STAT_ON_VINE]) {
    return;
  }

  float tile_size_f = static_cast<float>(tile_size);
  int col = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_X] +
                        static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f) /
                       tile_size_f),
      0, level_columns - 1);
  int row = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_Y] +
                        static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f) /
                       tile_size_f),
      0, level_rows - 1);

  bool found = false;
  int top_row = row;
  int bottom_row = row;
  for (int r = row; r >= 0; r--) {
    if (is_vine_tile(tile_at(grid, level_columns, level_rows, r, col))) {
      found = true;
      top_row = r;
    } else if (found) {
      break;
    }
  }
  if (!found) {
    return;
  }
  for (int r = row + 1; r < level_rows; r++) {
    if (is_vine_tile(tile_at(grid, level_columns, level_rows, r, col))) {
      bottom_row = r;
    } else {
      break;
    }
  }

  int chain_cells = max_int(VINE_MIN_CELLS, bottom_row - top_row);
  float vine_len = static_cast<float>(chain_cells * tile_size);
  float anchor_x = static_cast<float>(col * tile_size + tile_size / 2);
  float anchor_y = static_cast<float>(top_row * tile_size);
  float target_x =
      anchor_x - static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f;
  float target_y = anchor_y + vine_len;

  if (box_solid(grid, level_columns, level_rows, target_x, target_y,
                static_cast<float>(player_stats[STAT_WIDTH]),
                static_cast<float>(player_stats[STAT_HEIGHT]), electric_timer,
                tile_size)) {
    return;
  }

  player_stats[STAT_ON_VINE] = 1;
  player_stats[STAT_VINE_COLUMN] = col;
  player_stats[STAT_VINE_LENGTH] = static_cast<int>(vine_len);
  player_motion[VINE_ANCHOR_X] = anchor_x;
  player_motion[VINE_ANCHOR_Y] = anchor_y;
  player_motion[VINE_ANGLE] = 0.0f;
  player_motion[VINE_SWING_SPEED] = 0.0f;
  player_motion[PLAYER_POS_X] = target_x;
  player_motion[PLAYER_POS_Y] = target_y;
  player_motion[PLAYER_VEL_X] = 0.0f;
  player_motion[PLAYER_VEL_Y] = 0.0f;
}

void update_player(float player_motion[8], int player_stats[21], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, bool left, bool right, bool up, bool down,
                   bool jump_pressed, bool audio_enabled,
                   SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                   int pool_size, int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, PLAYER_VEL_X = 2,
            PLAYER_VEL_Y = 3;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2,
            STAT_GROUND_TILE = 3;
  const int STAT_ON_GROUND = 4, STAT_CROUCHING = 5, STAT_ON_LADDER = 6;
  const int STAT_ON_VINE = 7, STAT_HEALTH = 8, STAT_WATERFALL_TICKS = 18;
  const char TILE_WATER = 'F', TILE_LADDER = 'H', TILE_PLATFORM = '=';
  const char TILE_BELT_RIGHT = '>', TILE_BELT_LEFT = '<';
  const char TILE_CURRENT_RIGHT = '}', TILE_CURRENT_LEFT = '{';
  const char TILE_WATERFALL = 'W';
  const int PLAYER_STAND_H = 96, PLAYER_CROUCH_H = 56;
  const int WATERFALL_CROUCH_TICKS = 120, SFX_JUMP = 0;
  const float GRAVITY = 1.0f, TERMINAL_FALL_SPEED = 20.0f;
  const float PLAYER_WALK_SPEED = 5.5f, PLAYER_CROUCH_SPEED = 6.5f;
  const float PLAYER_JUMP_SPEED = 20.0f, PLAYER_LADDER_SPEED = 5.0f;
  const float PLAYER_FEET_PROBE = 4.0f, DROP_THROUGH_SPEED = 2.0f;
  const float WATER_SPEED_FACTOR = 0.72f, WATER_JUMP_FACTOR = 0.55f;
  const float WATER_SINK_GRAVITY = 0.8f, WATER_SINK_MAX = 0.45f;
  const float WATER_FLOAT_GRAVITY = 0.35f, WATER_FLOAT_MAX = 0.3f;
  const float BELT_SPEED = 1.6f, CURRENT_SPEED = 1.2f;
  const float WATERFALL_IDLE_SPEED = 0.1f, FALL_DEATH_MARGIN = 120.0f;
  const float VOL_JUMP = 70.0f, VOL_JUMP_WATER = 60.0f;

  if (player_stats[STAT_ON_VINE]) {
    update_vine(player_motion, player_stats, grid, level_columns, level_rows,
                electric_timer, tile_size, left, right, down, jump_pressed,
                audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                sfx_cursor);
    return;
  }

  float tile_size_f = static_cast<float>(tile_size);
  int center_col = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_X] +
                        static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f) /
                       tile_size_f),
      0, level_columns - 1);
  int center_row = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_Y] +
                        static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f) /
                       tile_size_f),
      0, level_rows - 1);
  int lower_row = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_Y] +
                        static_cast<float>(player_stats[STAT_HEIGHT]) -
                        PLAYER_FEET_PROBE) /
                       tile_size_f),
      0, level_rows - 1);
  char middle =
      tile_at(grid, level_columns, level_rows, center_row, center_col);
  char lower_tile =
      tile_at(grid, level_columns, level_rows, lower_row, center_col);
  bool in_water = (middle == TILE_WATER || lower_tile == TILE_WATER);

  float feet = player_motion[PLAYER_POS_Y] +
               static_cast<float>(player_stats[STAT_HEIGHT]);
  bool want_crouch = down && (player_stats[STAT_ON_GROUND] != 0) && !in_water;

  if (want_crouch && !player_stats[STAT_CROUCHING]) {
    player_stats[STAT_CROUCHING] = 1;
    player_stats[STAT_HEIGHT] = PLAYER_CROUCH_H;
    player_motion[PLAYER_POS_Y] =
        feet - static_cast<float>(player_stats[STAT_HEIGHT]);
  } else if (!want_crouch && player_stats[STAT_CROUCHING] &&
             player_stats[STAT_WATERFALL_TICKS] <= WATERFALL_CROUCH_TICKS) {
    float stand_y = feet - static_cast<float>(PLAYER_STAND_H);
    if (!box_solid(grid, level_columns, level_rows, player_motion[PLAYER_POS_X],
                   stand_y, static_cast<float>(player_stats[STAT_WIDTH]),
                   static_cast<float>(PLAYER_STAND_H), electric_timer,
                   tile_size)) {
      player_stats[STAT_CROUCHING] = 0;
      player_stats[STAT_HEIGHT] = PLAYER_STAND_H;
      player_motion[PLAYER_POS_Y] = stand_y;
    }
  }

  grab_vine(player_motion, player_stats, grid, level_columns, level_rows,
            electric_timer, tile_size, up);
  if (player_stats[STAT_ON_VINE]) {
    return;
  }

  bool ladder_here = (middle == TILE_LADDER || lower_tile == TILE_LADDER);
  if (!ladder_here) {
    player_stats[STAT_ON_LADDER] = 0;
  } else if (up || down) {
    player_stats[STAT_ON_LADDER] = 1;
  }

  float speed =
      player_stats[STAT_CROUCHING] ? PLAYER_CROUCH_SPEED : PLAYER_WALK_SPEED;
  if (in_water) {
    speed *= WATER_SPEED_FACTOR;
  }
  player_motion[PLAYER_VEL_X] = 0.0f;
  if (left) {
    player_motion[PLAYER_VEL_X] = -speed;
    player_stats[STAT_FACING] = -1;
  }
  if (right) {
    player_motion[PLAYER_VEL_X] = speed;
    player_stats[STAT_FACING] = 1;
  }

  bool drop_through = false;
  if (player_stats[STAT_ON_LADDER]) {
    player_motion[PLAYER_VEL_Y] = 0.0f;
    if (up) {
      player_motion[PLAYER_VEL_Y] = -PLAYER_LADDER_SPEED;
    }
    if (down) {
      player_motion[PLAYER_VEL_Y] = PLAYER_LADDER_SPEED;
    }
    player_stats[STAT_ON_GROUND] = 0;
  } else if (in_water) {
    if (jump_pressed || up) {
      player_motion[PLAYER_VEL_Y] = -PLAYER_JUMP_SPEED * WATER_JUMP_FACTOR;
      player_stats[STAT_ON_GROUND] = 0;
      if (jump_pressed) {
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                 sfx_cursor, SFX_JUMP, VOL_JUMP_WATER);
      }
    } else if (down) {
      player_motion[PLAYER_VEL_Y] =
          min_float(player_motion[PLAYER_VEL_Y] + GRAVITY * WATER_SINK_GRAVITY,
                    TERMINAL_FALL_SPEED * WATER_SINK_MAX);
      drop_through = true;
    } else {
      player_motion[PLAYER_VEL_Y] += GRAVITY * WATER_FLOAT_GRAVITY;
      if (player_motion[PLAYER_VEL_Y] > TERMINAL_FALL_SPEED * WATER_FLOAT_MAX) {
        player_motion[PLAYER_VEL_Y] = TERMINAL_FALL_SPEED * WATER_FLOAT_MAX;
      }
    }
  } else {
    if (down && jump_pressed && player_stats[STAT_ON_GROUND] &&
        player_stats[STAT_GROUND_TILE] == TILE_PLATFORM) {
      drop_through = true;
      player_stats[STAT_ON_GROUND] = 0;
      player_motion[PLAYER_VEL_Y] = DROP_THROUGH_SPEED;
    } else if (jump_pressed && player_stats[STAT_ON_GROUND]) {
      player_motion[PLAYER_VEL_Y] = -PLAYER_JUMP_SPEED;
      player_stats[STAT_ON_GROUND] = 0;
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, SFX_JUMP, VOL_JUMP);
    }
    player_motion[PLAYER_VEL_Y] += GRAVITY;
    if (player_motion[PLAYER_VEL_Y] > TERMINAL_FALL_SPEED) {
      player_motion[PLAYER_VEL_Y] = TERMINAL_FALL_SPEED;
    }
  }

  move_player_x(player_motion, player_stats, grid, level_columns, level_rows,
                electric_timer, tile_size, player_motion[PLAYER_VEL_X]);
  move_player_y(player_motion, player_stats, grid, level_columns, level_rows,
                electric_timer, tile_size, player_motion[PLAYER_VEL_Y],
                drop_through);

  center_col = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_X] +
                        static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f) /
                       tile_size_f),
      0, level_columns - 1);
  center_row = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_Y] +
                        static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f) /
                       tile_size_f),
      0, level_rows - 1);
  middle = tile_at(grid, level_columns, level_rows, center_row, center_col);

  float push = 0.0f;
  if (player_stats[STAT_ON_GROUND] &&
      player_stats[STAT_GROUND_TILE] == TILE_BELT_RIGHT) {
    push = BELT_SPEED;
  } else if (player_stats[STAT_ON_GROUND] &&
             player_stats[STAT_GROUND_TILE] == TILE_BELT_LEFT) {
    push = -BELT_SPEED;
  }
  if (middle == TILE_CURRENT_RIGHT) {
    push += CURRENT_SPEED;
  } else if (middle == TILE_CURRENT_LEFT) {
    push -= CURRENT_SPEED;
  }

  if (push != 0.0f) {
    float old_x = player_motion[PLAYER_POS_X];
    player_motion[PLAYER_POS_X] += push;
    if (box_solid(grid, level_columns, level_rows, player_motion[PLAYER_POS_X],
                  player_motion[PLAYER_POS_Y],
                  static_cast<float>(player_stats[STAT_WIDTH]),
                  static_cast<float>(player_stats[STAT_HEIGHT]), electric_timer,
                  tile_size)) {
      player_motion[PLAYER_POS_X] = old_x;
    }
    player_motion[PLAYER_POS_X] =
        clamp_float(player_motion[PLAYER_POS_X], 0.0f,
                    static_cast<float>(level_columns * tile_size -
                                       player_stats[STAT_WIDTH]));
  }

  if (middle == TILE_WATERFALL && player_stats[STAT_ON_GROUND] &&
      fabs(player_motion[PLAYER_VEL_X]) < WATERFALL_IDLE_SPEED) {
    player_stats[STAT_WATERFALL_TICKS]++;
  } else {
    player_stats[STAT_WATERFALL_TICKS] = 0;
  }
  if (player_stats[STAT_WATERFALL_TICKS] > WATERFALL_CROUCH_TICKS &&
      !player_stats[STAT_CROUCHING]) {
    float old_feet = player_motion[PLAYER_POS_Y] +
                     static_cast<float>(player_stats[STAT_HEIGHT]);
    player_stats[STAT_CROUCHING] = 1;
    player_stats[STAT_HEIGHT] = PLAYER_CROUCH_H;
    player_motion[PLAYER_POS_Y] =
        old_feet - static_cast<float>(player_stats[STAT_HEIGHT]);
  }

  if (player_motion[PLAYER_POS_Y] >
      static_cast<float>(level_rows * tile_size) + FALL_DEATH_MARGIN) {
    player_stats[STAT_HEALTH] = 0;
  }
}

bool hurt_player(int player_stats[21], int amount, int game_info[12],
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor, int sfx_id) {
  const int STAT_HEALTH = 8, STAT_INVULNERABLE_TICKS = 10;
  const int GAME_MODE = 0, GAME_SCORE = 3, GAME_DEATHS = 4;
  const int GAME_DAMAGED = 5, GAME_DAMAGE_FLASH = 11;
  const int MODE_PLAYING = 2, MODE_GAME_OVER = 4;
  const int PLAYER_INVULN_TICKS = 60, DAMAGE_FLASH_TICKS = 8, SFX_DEATH = 7;
  const float VOL_HURT = 85.0f, VOL_DEATH = 90.0f;

  if (player_stats[STAT_INVULNERABLE_TICKS] > 0 ||
      game_info[GAME_MODE] != MODE_PLAYING) {
    return false;
  }

  player_stats[STAT_HEALTH] -= amount;
  player_stats[STAT_INVULNERABLE_TICKS] = PLAYER_INVULN_TICKS;
  game_info[GAME_DAMAGE_FLASH] = DAMAGE_FLASH_TICKS;
  game_info[GAME_DAMAGED] = 1;

  if (player_stats[STAT_HEALTH] <= 0) {
    player_stats[STAT_HEALTH] = 0;
    game_info[GAME_DEATHS]++;
    game_info[GAME_SCORE] = death_penalty(game_info[GAME_SCORE]);
    game_info[GAME_MODE] = MODE_GAME_OVER;
    play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor, SFX_DEATH, VOL_DEATH);
    return true;
  }
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, sfx_id, VOL_HURT);
  return false;
}

// ===========================================================================
// 5. Effects, Pickups & Enemy Damage
// ===========================================================================

void spawn_effect(float effect_floats[][2], int effect_ints[][4],
                  int max_effects, int kind, float x, float y, int life) {
  const int EFFECT_X = 0, EFFECT_Y = 1;
  const int EFFECT_ACTIVE = 0, EFFECT_KIND = 1, EFFECT_LIFE = 2,
            EFFECT_MAX_LIFE = 3;

  for (int i = 0; i < max_effects; i++) {
    if (!effect_ints[i][EFFECT_ACTIVE]) {
      effect_ints[i][EFFECT_ACTIVE] = 1;
      effect_ints[i][EFFECT_KIND] = kind;
      effect_ints[i][EFFECT_LIFE] = life;
      effect_ints[i][EFFECT_MAX_LIFE] = life;
      effect_floats[i][EFFECT_X] = x;
      effect_floats[i][EFFECT_Y] = y;
      return;
    }
  }
}

void spawn_pickup(float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, int kind, float x, float y, int life) {
  const int PICKUP_X = 0, PICKUP_Y = 1, PICKUP_LIFE = 2;
  const int PICKUP_ACTIVE = 0, PICKUP_KIND = 1;

  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][PICKUP_ACTIVE]) {
      pickup_ints[i][PICKUP_ACTIVE] = 1;
      pickup_ints[i][PICKUP_KIND] = kind;
      pickup_floats[i][PICKUP_X] = x;
      pickup_floats[i][PICKUP_Y] = y;
      pickup_floats[i][PICKUP_LIFE] = static_cast<float>(life);
      return;
    }
  }
}

void update_effects(int effect_ints[][4], int max_effects) {
  const int EFFECT_ACTIVE = 0, EFFECT_LIFE = 2;
  for (int i = 0; i < max_effects; i++) {
    if (!effect_ints[i][EFFECT_ACTIVE]) {
      continue;
    }
    effect_ints[i][EFFECT_LIFE]--;
    if (effect_ints[i][EFFECT_LIFE] <= 0) {
      effect_ints[i][EFFECT_ACTIVE] = 0;
    }
  }
}

void update_pickups(float pickup_floats[][3], int pickup_ints[][2],
                    int max_pickups, const float player_motion[8],
                    int player_stats[21], bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor) {
  const int PICKUP_X = 0, PICKUP_Y = 1, PICKUP_LIFE = 2;
  const int PICKUP_ACTIVE = 0, PICKUP_KIND = 1;
  const int PICKUP_KIND_AMMO = 0, PICKUP_KIND_HEALTH = 1;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_HEALTH = 8, STAT_AMMO = 12;
  const int AMMO_PICKUP_AMOUNT = 3, MAGNUM_MAX_AMMO = 10;
  const int HEALTH_PICKUP_AMOUNT = 50, PLAYER_MAX_HP = 100, SFX_PICKUP = 8;
  const float PICKUP_SIZE = 32.0f, VOL_PICKUP = 80.0f;

  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][PICKUP_ACTIVE]) {
      continue;
    }

    pickup_floats[i][PICKUP_LIFE]--;
    bool taken =
        boxes_overlap(player_motion[PLAYER_POS_X], player_motion[PLAYER_POS_Y],
                      static_cast<float>(player_stats[STAT_WIDTH]),
                      static_cast<float>(player_stats[STAT_HEIGHT]),
                      pickup_floats[i][PICKUP_X], pickup_floats[i][PICKUP_Y],
                      PICKUP_SIZE, PICKUP_SIZE);
    if (taken) {
      if (pickup_ints[i][PICKUP_KIND] == PICKUP_KIND_AMMO) {
        player_stats[STAT_AMMO] = clamp_int(
            player_stats[STAT_AMMO] + AMMO_PICKUP_AMOUNT, 0, MAGNUM_MAX_AMMO);
      } else if (pickup_ints[i][PICKUP_KIND] == PICKUP_KIND_HEALTH) {
        player_stats[STAT_HEALTH] = clamp_int(
            player_stats[STAT_HEALTH] + HEALTH_PICKUP_AMOUNT, 0, PLAYER_MAX_HP);
      }
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, SFX_PICKUP, VOL_PICKUP);
    }
    if (taken || pickup_floats[i][PICKUP_LIFE] <= 0.0f) {
      pickup_ints[i][PICKUP_ACTIVE] = 0;
    }
  }
}

void damage_enemy(float enemy_floats[][7], int enemy_ints[][9], int max_enemies,
                  int index, int amount, const float enemy_type_settings[][14],
                  int enemy_type_count, int player_stats[21], int game_info[12],
                  int kill_tick_history[][32], int kill_history_next[],
                  int history_size, int ticks_per_sec, float effect_floats[][2],
                  int effect_ints[][4], int max_effects,
                  float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, bool audio_enabled,
                  SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                  int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  const int CFG_SCORE = 5;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2;
  const int ENEMY_STATE = 5, ENEMY_TIMER = 6, ENEMY_SCORED = 8;
  const int ENEMY_STATE_DEAD = 4, ENEMY_SCORED_DONE = 2;
  const int STAT_ON_GROUND = 4, GAME_SCORE = 3, GAME_LEVEL_TICKS = 6;
  const int KIND_CRAWLER = 0, EFFECT_EXPLOSION = 0, PICKUP_KIND_AMMO = 0;
  const int ENEMY_DEATH_FX_TICKS = 18, PERCENT_BASE = 100;
  const int AMMO_DROP_PERCENT = 35, AMMO_PICKUP_LIFETIME = 10 * ticks_per_sec;
  const int SFX_HIT = 5;
  const float VOL_HIT = 65.0f;

  if (index < 0 || index >= max_enemies || !enemy_ints[index][ENEMY_ACTIVE]) {
    return;
  }

  enemy_ints[index][ENEMY_HEALTH] -= amount;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_HIT, VOL_HIT);

  if (enemy_ints[index][ENEMY_HEALTH] <= 0) {
    enemy_ints[index][ENEMY_HEALTH] = 0;
    enemy_ints[index][ENEMY_ACTIVE] = 0;
    enemy_ints[index][ENEMY_STATE] = ENEMY_STATE_DEAD;
    enemy_ints[index][ENEMY_TIMER] = 0;
    enemy_ints[index][ENEMY_SCORED] = ENEMY_SCORED_DONE;

    int type = enemy_ints[index][ENEMY_KIND];
    if (type >= 0 && type < enemy_type_count) {
      game_info[GAME_SCORE] += award_kill(
          type, static_cast<int>(enemy_type_settings[type][CFG_SCORE]),
          game_info[GAME_LEVEL_TICKS], kill_tick_history, kill_history_next,
          enemy_type_count, history_size, ticks_per_sec,
          player_stats[STAT_ON_GROUND] == 0);
      spawn_effect(effect_floats, effect_ints, max_effects, EFFECT_EXPLOSION,
                   enemy_floats[index][ENEMY_X] +
                       enemy_floats[index][ENEMY_WIDTH] / 2.0f,
                   enemy_floats[index][ENEMY_Y] +
                       enemy_floats[index][ENEMY_HEIGHT] / 2.0f,
                   ENEMY_DEATH_FX_TICKS);
      if (type == KIND_CRAWLER &&
          random_int(rng_state, 0, PERCENT_BASE - 1) < AMMO_DROP_PERCENT) {
        spawn_pickup(pickup_floats, pickup_ints, max_pickups, PICKUP_KIND_AMMO,
                     enemy_floats[index][ENEMY_X], enemy_floats[index][ENEMY_Y],
                     AMMO_PICKUP_LIFETIME);
      }
    }
  }
}

// ===========================================================================
// 6. Enemy AI & Projectiles
// ===========================================================================

void enemy_shoot(const float enemy_floats[][7], int i,
                 const float player_motion[8], const int player_stats[21],
                 float shot_floats[][4], int shot_ints[][4], int max_shots,
                 int kind, float speed, int damage) {
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int SHOT_X = 0, SHOT_Y = 1, SHOT_VEL_X = 2, SHOT_VEL_Y = 3;
  const int SHOT_ACTIVE = 0, SHOT_KIND = 1, SHOT_DAMAGE = 2, SHOT_LIFE = 3;
  const int ENEMY_SHOT_LIFE = 180;
  const float MIN_SHOT_LENGTH = 1.0f;

  float start_x =
      enemy_floats[i][ENEMY_X] + enemy_floats[i][ENEMY_WIDTH] / 2.0f;
  float start_y =
      enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT] / 2.0f;
  float dx = player_motion[PLAYER_POS_X] +
             static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f - start_x;
  float dy = player_motion[PLAYER_POS_Y] +
             static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f - start_y;
  float length = sqrt(dx * dx + dy * dy);
  if (length < MIN_SHOT_LENGTH) {
    length = MIN_SHOT_LENGTH;
  }

  for (int s = 0; s < max_shots; s++) {
    if (!shot_ints[s][SHOT_ACTIVE]) {
      shot_ints[s][SHOT_ACTIVE] = 1;
      shot_ints[s][SHOT_KIND] = kind;
      shot_ints[s][SHOT_DAMAGE] = damage;
      shot_ints[s][SHOT_LIFE] = ENEMY_SHOT_LIFE;
      shot_floats[s][SHOT_X] = start_x;
      shot_floats[s][SHOT_Y] = start_y;
      shot_floats[s][SHOT_VEL_X] = dx / length * speed;
      shot_floats[s][SHOT_VEL_Y] = dy / length * speed;
      return;
    }
  }
}

void enemy_gravity(float enemy_floats[][7], int enemy_ints[][9], int i,
                   char **grid, int level_columns, int level_rows,
                   int electric_timer, int tile_size) {
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_Y = 3;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5, ENEMY_GROUNDED = 7;
  const char TILE_PLATFORM = '=';
  const float GRAVITY = 1.0f, TERMINAL_FALL_SPEED = 20.0f;
  const float ENEMY_FOOT_INSET = 3.0f, COLLISION_EPS = 0.01f;

  float tile_size_f = static_cast<float>(tile_size);
  float old_bottom = enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT];

  enemy_floats[i][ENEMY_VEL_Y] += GRAVITY;
  if (enemy_floats[i][ENEMY_VEL_Y] > TERMINAL_FALL_SPEED) {
    enemy_floats[i][ENEMY_VEL_Y] = TERMINAL_FALL_SPEED;
  }

  enemy_floats[i][ENEMY_Y] += enemy_floats[i][ENEMY_VEL_Y];
  enemy_ints[i][ENEMY_GROUNDED] = 0;

  if (enemy_floats[i][ENEMY_VEL_Y] >= 0.0f) {
    int row = static_cast<int>(
        (enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT]) /
        tile_size_f);
    int left = static_cast<int>((enemy_floats[i][ENEMY_X] + ENEMY_FOOT_INSET) /
                                tile_size_f);
    int right =
        static_cast<int>((enemy_floats[i][ENEMY_X] +
                          enemy_floats[i][ENEMY_WIDTH] - ENEMY_FOOT_INSET) /
                         tile_size_f);
    for (int col = left; col <= right; col++) {
      char c = tile_at(grid, level_columns, level_rows, row, col);
      bool floor_here = tile_solid(grid, level_columns, level_rows, row, col,
                                   electric_timer) ||
                        c == TILE_PLATFORM;
      if (floor_here &&
          old_bottom <= static_cast<float>(row * tile_size) + COLLISION_EPS) {
        enemy_floats[i][ENEMY_Y] =
            static_cast<float>(row * tile_size) - enemy_floats[i][ENEMY_HEIGHT];
        enemy_floats[i][ENEMY_VEL_Y] = 0.0f;
        enemy_ints[i][ENEMY_GROUNDED] = 1;
        break;
      }
    }
  }
}

void enemy_move_x(float enemy_floats[][7], int enemy_ints[][9], int i,
                  char **grid, int level_columns, int level_rows,
                  int electric_timer, int tile_size) {
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_KIND = 1, ENEMY_DIRECTION = 4, ENEMY_GROUNDED = 7;
  const int KIND_CRAWLER = 0, KIND_LEOPARD = 3;
  const char TILE_PLATFORM = '=';
  const float ENEMY_WALL_PROBE = 2.0f, ENEMY_EDGE_PIXEL = 1.0f;
  const float GROUND_PROBE = 2.0f;

  float tile_size_f = static_cast<float>(tile_size);
  float next_x = enemy_floats[i][ENEMY_X] + enemy_floats[i][ENEMY_VEL_X];
  int row =
      static_cast<int>((enemy_floats[i][ENEMY_Y] +
                        enemy_floats[i][ENEMY_HEIGHT] - ENEMY_WALL_PROBE) /
                       tile_size_f);
  int col = enemy_floats[i][ENEMY_VEL_X] > 0.0f
                ? static_cast<int>((next_x + enemy_floats[i][ENEMY_WIDTH] -
                                    ENEMY_EDGE_PIXEL) /
                                   tile_size_f)
                : static_cast<int>(next_x / tile_size_f);

  if (tile_solid(grid, level_columns, level_rows, row, col, electric_timer)) {
    enemy_ints[i][ENEMY_DIRECTION] = -enemy_ints[i][ENEMY_DIRECTION];
    enemy_floats[i][ENEMY_VEL_X] = -enemy_floats[i][ENEMY_VEL_X];
    return;
  }

  enemy_floats[i][ENEMY_X] = next_x;

  int type = enemy_ints[i][ENEMY_KIND];
  if (enemy_ints[i][ENEMY_GROUNDED] &&
      (type == KIND_CRAWLER || type == KIND_LEOPARD)) {
    int below_col =
        enemy_floats[i][ENEMY_VEL_X] > 0.0f
            ? static_cast<int>(
                  (enemy_floats[i][ENEMY_X] + enemy_floats[i][ENEMY_WIDTH]) /
                  tile_size_f)
            : static_cast<int>(enemy_floats[i][ENEMY_X] / tile_size_f);
    int below_row =
        static_cast<int>((enemy_floats[i][ENEMY_Y] +
                          enemy_floats[i][ENEMY_HEIGHT] + GROUND_PROBE) /
                         tile_size_f);
    char c = tile_at(grid, level_columns, level_rows, below_row, below_col);
    bool floor_here = tile_solid(grid, level_columns, level_rows, below_row,
                                 below_col, electric_timer) ||
                      c == TILE_PLATFORM;
    if (!floor_here) {
      enemy_ints[i][ENEMY_DIRECTION] = -enemy_ints[i][ENEMY_DIRECTION];
      enemy_floats[i][ENEMY_VEL_X] = -enemy_floats[i][ENEMY_VEL_X];
    }
  }

  enemy_floats[i][ENEMY_X] =
      clamp_float(enemy_floats[i][ENEMY_X], 0.0f,
                  static_cast<float>(level_columns * tile_size) -
                      enemy_floats[i][ENEMY_WIDTH]);
}

void update_single_enemy(float enemy_floats[][7], int enemy_ints[][9], int i,
                         const float enemy_type_settings[][14],
                         int enemy_type_count, char **grid, int level_columns,
                         int level_rows, const float player_motion[8],
                         const int player_stats[21], float shot_floats[][4],
                         int shot_ints[][4], int max_shots, int electric_timer,
                         int tile_size) {
  const int CFG_WALK_SPEED = 4;
  const int CFG_PARAM_1 = 6, CFG_PARAM_2 = 7, CFG_PARAM_3 = 8, CFG_PARAM_4 = 9;
  const int CFG_PARAM_5 = 10, CFG_PARAM_6 = 11, CFG_PARAM_7 = 12,
            CFG_PARAM_8 = 13;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2, ENEMY_VEL_Y = 3;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5, ENEMY_WATER_Y = 6;
  const int ENEMY_KIND = 1, ENEMY_DIRECTION = 4, ENEMY_STATE = 5;
  const int ENEMY_TIMER = 6, ENEMY_GROUNDED = 7;
  const int KIND_CRAWLER = 0, KIND_JUMPER = 1, KIND_INSECT = 2;
  const int KIND_LEOPARD = 3, KIND_SHOOTER = 4, KIND_TRIBAL = 5, KIND_FISH = 6;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int SHOT_KIND_ENEMY_BULLET = 0, SHOT_KIND_FISH_SPIT = 5;
  const int ENEMY_BULLET_DAMAGE = 10, FISH_SPIT_DAMAGE = 15;
  const float ENEMY_BULLET_SPEED = 6.0f, FISH_LEAP_SPEED = 2.0f;
  const float FISH_SPIT_SPEED = 5.0f, GRAVITY = 1.0f;

  int type = enemy_ints[i][ENEMY_KIND];
  if (type < 0 || type >= enemy_type_count) {
    return;
  }

  const float *cfg = enemy_type_settings[type];
  float target_x = player_motion[PLAYER_POS_X] +
                   static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f;
  float target_y = player_motion[PLAYER_POS_Y] +
                   static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f;
  float center_x =
      enemy_floats[i][ENEMY_X] + enemy_floats[i][ENEMY_WIDTH] / 2.0f;
  float center_y =
      enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT] / 2.0f;

  if (type == KIND_CRAWLER) {
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
        cfg[CFG_WALK_SPEED];
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == KIND_JUMPER) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    if (enemy_ints[i][ENEMY_GROUNDED]) {
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0 &&
          fabs(target_x - center_x) < cfg[CFG_PARAM_4]) {
        enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            cfg[CFG_PARAM_1];
        enemy_floats[i][ENEMY_VEL_Y] = -cfg[CFG_PARAM_2];
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_3]);
      }
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == KIND_INSECT) {
    enemy_ints[i][ENEMY_TIMER]++;
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) * cfg[CFG_PARAM_1];
    float drift = 0.0f;
    if (target_y > center_y + cfg[CFG_PARAM_2]) {
      drift = cfg[CFG_PARAM_2];
    } else if (target_y < center_y - cfg[CFG_PARAM_2]) {
      drift = -cfg[CFG_PARAM_2];
    }
    enemy_floats[i][ENEMY_X] += enemy_floats[i][ENEMY_VEL_X];
    enemy_floats[i][ENEMY_Y] +=
        drift +
        sin(static_cast<float>(enemy_ints[i][ENEMY_TIMER]) * cfg[CFG_PARAM_3]) *
            cfg[CFG_PARAM_4];
    enemy_floats[i][ENEMY_X] =
        clamp_float(enemy_floats[i][ENEMY_X], 0.0f,
                    static_cast<float>(level_columns * tile_size) -
                        enemy_floats[i][ENEMY_WIDTH]);
    enemy_floats[i][ENEMY_Y] =
        clamp_float(enemy_floats[i][ENEMY_Y], 0.0f,
                    static_cast<float>(level_rows * tile_size) -
                        enemy_floats[i][ENEMY_HEIGHT]);
  } else if (type == KIND_LEOPARD) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    if (enemy_ints[i][ENEMY_STATE] == 0) {
      enemy_floats[i][ENEMY_VEL_X] =
          static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
          cfg[CFG_WALK_SPEED];
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (fabs(target_x - center_x) < cfg[CFG_PARAM_2] &&
          fabs(target_y - center_y) < cfg[CFG_PARAM_3]) {
        enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            cfg[CFG_PARAM_1];
        enemy_ints[i][ENEMY_STATE] = 1;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_4]);
      }
    } else if (enemy_ints[i][ENEMY_STATE] == 1) {
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_floats[i][ENEMY_VEL_X] = 0.0f;
        enemy_ints[i][ENEMY_STATE] = 2;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_5]);
      }
    } else {
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_ints[i][ENEMY_STATE] = 0;
      }
    }
  } else if (type == KIND_SHOOTER) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    if (enemy_ints[i][ENEMY_TIMER] > 0) {
      enemy_ints[i][ENEMY_TIMER]--;
    }
    if (enemy_ints[i][ENEMY_TIMER] <= 0 &&
        fabs(target_x - center_x) < cfg[CFG_PARAM_1] &&
        fabs(target_y - center_y) < cfg[CFG_PARAM_2]) {
      enemy_shoot(enemy_floats, i, player_motion, player_stats, shot_floats,
                  shot_ints, max_shots, SHOT_KIND_ENEMY_BULLET,
                  ENEMY_BULLET_SPEED, ENEMY_BULLET_DAMAGE);
      enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_3]);
    }
  } else if (type == KIND_TRIBAL) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    float dist = fabs(target_x - center_x);
    if (enemy_ints[i][ENEMY_STATE] == 0) {
      if (dist < cfg[CFG_PARAM_3] &&
          fabs(target_y - center_y) < cfg[CFG_PARAM_4]) {
        enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
        if (dist < cfg[CFG_PARAM_5]) {
          enemy_floats[i][ENEMY_VEL_X] = 0.0f;
          enemy_ints[i][ENEMY_STATE] = 1;
          enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_6]);
        } else {
          enemy_floats[i][ENEMY_VEL_X] =
              static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
              cfg[CFG_PARAM_1];
          enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns,
                       level_rows, electric_timer, tile_size);
        }
      } else {
        enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      }
    } else if (enemy_ints[i][ENEMY_STATE] == 1) {
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            cfg[CFG_PARAM_2];
        enemy_ints[i][ENEMY_STATE] = 2;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_7]);
      }
    } else if (enemy_ints[i][ENEMY_STATE] == 2) {
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_floats[i][ENEMY_VEL_X] = 0.0f;
        enemy_ints[i][ENEMY_STATE] = 3;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_8]);
      }
    } else {
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_ints[i][ENEMY_STATE] = 0;
      }
    }
  } else if (type == KIND_FISH) {
    if (enemy_ints[i][ENEMY_STATE] == 0) {
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
        enemy_floats[i][ENEMY_VEL_Y] = -cfg[CFG_PARAM_1];
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            FISH_LEAP_SPEED;
        enemy_ints[i][ENEMY_STATE] = 1;
        enemy_shoot(enemy_floats, i, player_motion, player_stats, shot_floats,
                    shot_ints, max_shots, SHOT_KIND_FISH_SPIT, FISH_SPIT_SPEED,
                    FISH_SPIT_DAMAGE);
      }
    } else {
      enemy_floats[i][ENEMY_VEL_Y] += GRAVITY;
      enemy_floats[i][ENEMY_Y] += enemy_floats[i][ENEMY_VEL_Y];
      enemy_floats[i][ENEMY_X] += enemy_floats[i][ENEMY_VEL_X];
      if (enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT] >=
          enemy_floats[i][ENEMY_WATER_Y]) {
        enemy_floats[i][ENEMY_Y] =
            enemy_floats[i][ENEMY_WATER_Y] - enemy_floats[i][ENEMY_HEIGHT];
        enemy_floats[i][ENEMY_VEL_Y] = 0.0f;
        enemy_ints[i][ENEMY_STATE] = 0;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_2]);
      }
    }
  }
}

void update_enemies(float enemy_floats[][7], int enemy_ints[][9],
                    int max_enemies, const float enemy_type_settings[][14],
                    int enemy_type_count, char **grid, int level_columns,
                    int level_rows, const float player_motion[8],
                    int player_stats[21], float shot_floats[][4],
                    int shot_ints[][4], int max_shots, int game_info[12],
                    int tile_size, bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor) {
  const int CFG_CONTACT_DAMAGE = 3;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2,
            ENEMY_SCORED = 8;
  const int ENEMY_SCORED_DONE = 2;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int GAME_ELECTRIC_TIMER = 8, SFX_HURT = 6;
  const float ENEMY_KILL_MARGIN_X = 800.0f, ENEMY_KILL_MARGIN_Y = 300.0f;

  float world_w = static_cast<float>(level_columns * tile_size);
  float world_h = static_cast<float>(level_rows * tile_size);
  int electric_timer = game_info[GAME_ELECTRIC_TIMER];

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE]) {
      continue;
    }

    update_single_enemy(enemy_floats, enemy_ints, i, enemy_type_settings,
                        enemy_type_count, grid, level_columns, level_rows,
                        player_motion, player_stats, shot_floats, shot_ints,
                        max_shots, electric_timer, tile_size);

    if (enemy_floats[i][ENEMY_Y] > world_h + ENEMY_KILL_MARGIN_Y ||
        enemy_floats[i][ENEMY_X] < -ENEMY_KILL_MARGIN_X ||
        enemy_floats[i][ENEMY_X] > world_w + ENEMY_KILL_MARGIN_X) {
      enemy_ints[i][ENEMY_ACTIVE] = 0;
      enemy_ints[i][ENEMY_HEALTH] = 0;
      enemy_ints[i][ENEMY_SCORED] = ENEMY_SCORED_DONE;
      continue;
    }

    if (boxes_overlap(player_motion[PLAYER_POS_X], player_motion[PLAYER_POS_Y],
                      static_cast<float>(player_stats[STAT_WIDTH]),
                      static_cast<float>(player_stats[STAT_HEIGHT]),
                      enemy_floats[i][ENEMY_X], enemy_floats[i][ENEMY_Y],
                      enemy_floats[i][ENEMY_WIDTH],
                      enemy_floats[i][ENEMY_HEIGHT])) {
      hurt_player(
          player_stats,
          static_cast<int>(enemy_type_settings[enemy_ints[i][ENEMY_KIND]]
                                              [CFG_CONTACT_DAMAGE]),
          game_info, audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
          sfx_cursor, SFX_HURT);
    }
  }
}

void spawn_shot(float shot_floats[][4], int shot_ints[][4], int max_shots,
                int kind, float x, float y, float vx, float vy, int damage,
                int life) {
  const int SHOT_X = 0, SHOT_Y = 1, SHOT_VEL_X = 2, SHOT_VEL_Y = 3;
  const int SHOT_ACTIVE = 0, SHOT_KIND = 1, SHOT_DAMAGE = 2, SHOT_LIFE = 3;

  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][SHOT_ACTIVE]) {
      shot_ints[i][SHOT_ACTIVE] = 1;
      shot_ints[i][SHOT_KIND] = kind;
      shot_ints[i][SHOT_DAMAGE] = damage;
      shot_ints[i][SHOT_LIFE] = life;
      shot_floats[i][SHOT_X] = x;
      shot_floats[i][SHOT_Y] = y;
      shot_floats[i][SHOT_VEL_X] = vx;
      shot_floats[i][SHOT_VEL_Y] = vy;
      return;
    }
  }
}

void explode_grenade(float ex, float ey, float enemy_floats[][7],
                     int enemy_ints[][9], int max_enemies, int damage,
                     const float enemy_type_settings[][14],
                     int enemy_type_count, int player_stats[21],
                     int game_info[12], int kill_tick_history[][32],
                     int kill_history_next[], int history_size,
                     int ticks_per_sec, float effect_floats[][2],
                     int effect_ints[][4], int max_effects,
                     float pickup_floats[][3], int pickup_ints[][2],
                     int max_pickups, bool audio_enabled,
                     SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                     int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0;
  const int EFFECT_EXPLOSION = 0, GRENADE_FX_TICKS = 24, SFX_EXPLOSION = 4;
  const float GRENADE_RADIUS = 130.0f, VOL_EXPLOSION = 85.0f;

  spawn_effect(effect_floats, effect_ints, max_effects, EFFECT_EXPLOSION, ex,
               ey, GRENADE_FX_TICKS);
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_EXPLOSION, VOL_EXPLOSION);

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE]) {
      continue;
    }
    float center_x =
        enemy_floats[i][ENEMY_X] + enemy_floats[i][ENEMY_WIDTH] / 2.0f;
    float center_y =
        enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT] / 2.0f;
    float dx = center_x - ex;
    float dy = center_y - ey;
    if (sqrt(dx * dx + dy * dy) < GRENADE_RADIUS) {
      damage_enemy(enemy_floats, enemy_ints, max_enemies, i, damage,
                   enemy_type_settings, enemy_type_count, player_stats,
                   game_info, kill_tick_history, kill_history_next,
                   history_size, ticks_per_sec, effect_floats, effect_ints,
                   max_effects, pickup_floats, pickup_ints, max_pickups,
                   audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                   sfx_cursor, rng_state);
    }
  }
}

void update_shots(float shot_floats[][4], int shot_ints[][4], int max_shots,
                  char **grid, int level_columns, int level_rows,
                  const float player_motion[8], int player_stats[21],
                  float enemy_floats[][7], int enemy_ints[][9], int max_enemies,
                  const float enemy_type_settings[][14], int enemy_type_count,
                  float effect_floats[][2], int effect_ints[][4],
                  int max_effects, float pickup_floats[][3],
                  int pickup_ints[][2], int max_pickups, int game_info[12],
                  int kill_tick_history[][32], int kill_history_next[],
                  int history_size, int ticks_per_sec, int tile_size,
                  bool audio_enabled, SoundBuffer sfx_buffers[],
                  Sound sfx_pool[], int sfx_count, int pool_size,
                  int &sfx_cursor, unsigned int &rng_state) {
  const int SHOT_X = 0, SHOT_Y = 1, SHOT_VEL_X = 2, SHOT_VEL_Y = 3;
  const int SHOT_ACTIVE = 0, SHOT_KIND = 1, SHOT_DAMAGE = 2, SHOT_LIFE = 3;
  const int SHOT_KIND_PLAYER_BULLET = 1, SHOT_KIND_PLAYER_GRENADE = 4;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int GAME_ELECTRIC_TIMER = 8, SFX_HURT = 6;
  const char TILE_PLATFORM = '=';
  const float GRAVITY = 1.0f, GRENADE_GRAVITY_FACTOR = 0.5f;
  const float GRENADE_HIT_HALF = 10.0f, GRENADE_HIT_SIZE = 20.0f;
  const float GRENADE_FLOOR_OFFSET = 12.0f, GRENADE_BOUNCE = 0.35f;
  const float GRENADE_FRICTION = 0.8f;
  const float BULLET_HIT_HALF = 6.0f, BULLET_HIT_SIZE = 12.0f;
  const float ENEMY_SHOT_HIT_HALF = 8.0f, ENEMY_SHOT_HIT_SIZE = 16.0f;
  const float SHOT_MARGIN_X = 200.0f, SHOT_MARGIN_Y = 400.0f;

  float tile_size_f = static_cast<float>(tile_size);
  int electric_timer = game_info[GAME_ELECTRIC_TIMER];

  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][SHOT_ACTIVE]) {
      continue;
    }

    int kind = shot_ints[i][SHOT_KIND];
    if (kind == SHOT_KIND_PLAYER_GRENADE) {
      shot_floats[i][SHOT_VEL_Y] += GRAVITY * GRENADE_GRAVITY_FACTOR;
    }

    shot_floats[i][SHOT_X] += shot_floats[i][SHOT_VEL_X];
    shot_floats[i][SHOT_Y] += shot_floats[i][SHOT_VEL_Y];
    shot_ints[i][SHOT_LIFE]--;
    bool dead = false;

    if (kind == SHOT_KIND_PLAYER_GRENADE) {
      bool hit_enemy = false;
      for (int e = 0; e < max_enemies; e++) {
        if (enemy_ints[e][ENEMY_ACTIVE] &&
            boxes_overlap(shot_floats[i][SHOT_X] - GRENADE_HIT_HALF,
                          shot_floats[i][SHOT_Y] - GRENADE_HIT_HALF,
                          GRENADE_HIT_SIZE, GRENADE_HIT_SIZE,
                          enemy_floats[e][ENEMY_X], enemy_floats[e][ENEMY_Y],
                          enemy_floats[e][ENEMY_WIDTH],
                          enemy_floats[e][ENEMY_HEIGHT])) {
          hit_enemy = true;
          break;
        }
      }

      int row = static_cast<int>(
          (shot_floats[i][SHOT_Y] + GRENADE_FLOOR_OFFSET) / tile_size_f);
      int col = static_cast<int>(shot_floats[i][SHOT_X] / tile_size_f);
      if (tile_solid(grid, level_columns, level_rows, row, col,
                     electric_timer) ||
          tile_at(grid, level_columns, level_rows, row, col) == TILE_PLATFORM) {
        shot_floats[i][SHOT_Y] =
            static_cast<float>(row * tile_size) - GRENADE_FLOOR_OFFSET;
        shot_floats[i][SHOT_VEL_Y] =
            -fabs(shot_floats[i][SHOT_VEL_Y]) * GRENADE_BOUNCE;
        shot_floats[i][SHOT_VEL_X] *= GRENADE_FRICTION;
      }

      if (hit_enemy || shot_ints[i][SHOT_LIFE] <= 0) {
        explode_grenade(
            shot_floats[i][SHOT_X], shot_floats[i][SHOT_Y], enemy_floats,
            enemy_ints, max_enemies, shot_ints[i][SHOT_DAMAGE],
            enemy_type_settings, enemy_type_count, player_stats, game_info,
            kill_tick_history, kill_history_next, history_size, ticks_per_sec,
            effect_floats, effect_ints, max_effects, pickup_floats, pickup_ints,
            max_pickups, audio_enabled, sfx_buffers, sfx_pool, sfx_count,
            pool_size, sfx_cursor, rng_state);
        dead = true;
      }
    } else {
      int row = static_cast<int>(shot_floats[i][SHOT_Y] / tile_size_f);
      int col = static_cast<int>(shot_floats[i][SHOT_X] / tile_size_f);
      if (tile_solid(grid, level_columns, level_rows, row, col,
                     electric_timer)) {
        dead = true;
      }
    }

    if (!dead && kind == SHOT_KIND_PLAYER_BULLET) {
      for (int e = 0; e < max_enemies; e++) {
        if (enemy_ints[e][ENEMY_ACTIVE] &&
            boxes_overlap(shot_floats[i][SHOT_X] - BULLET_HIT_HALF,
                          shot_floats[i][SHOT_Y] - BULLET_HIT_HALF,
                          BULLET_HIT_SIZE, BULLET_HIT_SIZE,
                          enemy_floats[e][ENEMY_X], enemy_floats[e][ENEMY_Y],
                          enemy_floats[e][ENEMY_WIDTH],
                          enemy_floats[e][ENEMY_HEIGHT])) {
          damage_enemy(enemy_floats, enemy_ints, max_enemies, e,
                       shot_ints[i][SHOT_DAMAGE], enemy_type_settings,
                       enemy_type_count, player_stats, game_info,
                       kill_tick_history, kill_history_next, history_size,
                       ticks_per_sec, effect_floats, effect_ints, max_effects,
                       pickup_floats, pickup_ints, max_pickups, audio_enabled,
                       sfx_buffers, sfx_pool, sfx_count, pool_size, sfx_cursor,
                       rng_state);
          dead = true;
          break;
        }
      }
    } else if (!dead && kind != SHOT_KIND_PLAYER_GRENADE) {
      if (boxes_overlap(shot_floats[i][SHOT_X] - ENEMY_SHOT_HIT_HALF,
                        shot_floats[i][SHOT_Y] - ENEMY_SHOT_HIT_HALF,
                        ENEMY_SHOT_HIT_SIZE, ENEMY_SHOT_HIT_SIZE,
                        player_motion[PLAYER_POS_X],
                        player_motion[PLAYER_POS_Y],
                        static_cast<float>(player_stats[STAT_WIDTH]),
                        static_cast<float>(player_stats[STAT_HEIGHT]))) {
        hurt_player(player_stats, shot_ints[i][SHOT_DAMAGE], game_info,
                    audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                    sfx_cursor, SFX_HURT);
        dead = true;
      }
    }

    if (shot_floats[i][SHOT_X] < -SHOT_MARGIN_X ||
        shot_floats[i][SHOT_X] >
            tile_size_f * static_cast<float>(level_columns) + SHOT_MARGIN_X ||
        shot_floats[i][SHOT_Y] < -SHOT_MARGIN_Y ||
        shot_floats[i][SHOT_Y] >
            tile_size_f * static_cast<float>(level_rows) + SHOT_MARGIN_Y) {
      dead = true;
    }

    if (dead) {
      shot_ints[i][SHOT_ACTIVE] = 0;
    }
  }
}

// ===========================================================================
// 7. Weapons & Stage Hazards
// ===========================================================================

void cut_vines(const float player_motion[8], int player_stats[21], char **grid,
               int level_columns, int level_rows, int *tile_timer,
               int *tile_state, int tile_size, int ticks_per_sec) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2;
  const int STAT_ON_VINE = 7, STAT_VINE_COLUMN = 19;
  const char TILE_EMPTY = '.';
  const int WHIP_RANGE = 120;
  const int VINE_REGROW_TICKS = 8 * ticks_per_sec;

  float tile_size_f = static_cast<float>(tile_size);
  float range_f = static_cast<float>(WHIP_RANGE);
  float start_x = player_stats[STAT_FACING] > 0
                      ? player_motion[PLAYER_POS_X] +
                            static_cast<float>(player_stats[STAT_WIDTH])
                      : player_motion[PLAYER_POS_X] - range_f;
  int first_col = static_cast<int>(start_x / tile_size_f);
  int last_col = static_cast<int>((start_x + range_f) / tile_size_f);
  int top_row =
      clamp_int(static_cast<int>(player_motion[PLAYER_POS_Y] / tile_size_f) - 1,
                0, level_rows - 1);
  int bottom_row = clamp_int(
      static_cast<int>((player_motion[PLAYER_POS_Y] +
                        static_cast<float>(player_stats[STAT_HEIGHT])) /
                       tile_size_f) +
          1,
      0, level_rows - 1);

  for (int row = top_row; row <= bottom_row; row++) {
    for (int col = first_col; col <= last_col; col++) {
      if (is_vine_tile(tile_at(grid, level_columns, level_rows, row, col))) {
        grid[row][col] = TILE_EMPTY;
        int index = row * level_columns + col;
        tile_timer[index] = VINE_REGROW_TICKS;
        tile_state[index] = 1;
        if (player_stats[STAT_ON_VINE] &&
            player_stats[STAT_VINE_COLUMN] == col) {
          player_stats[STAT_ON_VINE] = 0;
        }
      }
    }
  }
}

void try_whip(const float player_motion[8], int player_stats[21], char **grid,
              int level_columns, int level_rows, int *tile_timer,
              int *tile_state, float enemy_floats[][7], int enemy_ints[][9],
              int max_enemies, const float enemy_type_settings[][14],
              int enemy_type_count, int game_info[12],
              int kill_tick_history[][32], int kill_history_next[],
              int history_size, int ticks_per_sec, float effect_floats[][2],
              int effect_ints[][4], int max_effects, float pickup_floats[][3],
              int pickup_ints[][2], int max_pickups, int tile_size,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor,
              unsigned int &rng_state) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2;
  const int STAT_WHIP_COOLDOWN = 14, STAT_WHIP_FLASH = 17;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0;
  const int WHIP_RANGE = 120, WHIP_DAMAGE = 30, WHIP_COOLDOWN = 18;
  const int WHIP_FLASH_TICKS = 10, SFX_WHIP = 1;
  const float WHIP_Y_OFFSET = 10.0f, WHIP_HEIGHT_TRIM = 20.0f, VOL_WHIP = 75.0f;

  if (player_stats[STAT_WHIP_COOLDOWN] > 0) {
    return;
  }

  player_stats[STAT_WHIP_COOLDOWN] = WHIP_COOLDOWN;
  player_stats[STAT_WHIP_FLASH] = WHIP_FLASH_TICKS;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_WHIP, VOL_WHIP);

  float range_f = static_cast<float>(WHIP_RANGE);
  float x = player_stats[STAT_FACING] > 0
                ? player_motion[PLAYER_POS_X] +
                      static_cast<float>(player_stats[STAT_WIDTH])
                : player_motion[PLAYER_POS_X] - range_f;
  float y = player_motion[PLAYER_POS_Y] + WHIP_Y_OFFSET;
  float h = static_cast<float>(player_stats[STAT_HEIGHT]) - WHIP_HEIGHT_TRIM;

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE]) {
      continue;
    }
    if (boxes_overlap(x, y, range_f, h, enemy_floats[i][ENEMY_X],
                      enemy_floats[i][ENEMY_Y], enemy_floats[i][ENEMY_WIDTH],
                      enemy_floats[i][ENEMY_HEIGHT])) {
      damage_enemy(enemy_floats, enemy_ints, max_enemies, i, WHIP_DAMAGE,
                   enemy_type_settings, enemy_type_count, player_stats,
                   game_info, kill_tick_history, kill_history_next,
                   history_size, ticks_per_sec, effect_floats, effect_ints,
                   max_effects, pickup_floats, pickup_ints, max_pickups,
                   audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                   sfx_cursor, rng_state);
    }
  }

  cut_vines(player_motion, player_stats, grid, level_columns, level_rows,
            tile_timer, tile_state, tile_size, ticks_per_sec);
}

void fire_gun(const float player_motion[8], int player_stats[21],
              float shot_floats[][4], int shot_ints[][4], int max_shots,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2;
  const int STAT_AMMO = 12, STAT_MAGNUM_COOLDOWN = 15;
  const int SHOT_KIND_PLAYER_BULLET = 1;
  const int MAGNUM_DAMAGE = 10, MAGNUM_COOLDOWN = 24, PLAYER_BULLET_LIFE = 180;
  const int SFX_SHOT = 2;
  const float MAGNUM_BULLET_SPEED = 18.0f, BULLET_SPAWN_OFFSET = 18.0f;
  const float VOL_SHOT = 75.0f;

  if (player_stats[STAT_MAGNUM_COOLDOWN] > 0 || player_stats[STAT_AMMO] <= 0) {
    return;
  }

  player_stats[STAT_MAGNUM_COOLDOWN] = MAGNUM_COOLDOWN;
  player_stats[STAT_AMMO]--;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_SHOT, VOL_SHOT);

  float x = player_stats[STAT_FACING] > 0
                ? player_motion[PLAYER_POS_X] +
                      static_cast<float>(player_stats[STAT_WIDTH])
                : player_motion[PLAYER_POS_X] - BULLET_SPAWN_OFFSET;
  float y = player_motion[PLAYER_POS_Y] +
            static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f;
  spawn_shot(shot_floats, shot_ints, max_shots, SHOT_KIND_PLAYER_BULLET, x, y,
             static_cast<float>(player_stats[STAT_FACING]) *
                 MAGNUM_BULLET_SPEED,
             0.0f, MAGNUM_DAMAGE, PLAYER_BULLET_LIFE);
}

void throw_grenade(const float player_motion[8], int player_stats[21],
                   float shot_floats[][4], int shot_ints[][4], int max_shots,
                   bool audio_enabled, SoundBuffer sfx_buffers[],
                   Sound sfx_pool[], int sfx_count, int pool_size,
                   int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_FACING = 2;
  const int STAT_GRENADES = 13, STAT_GRENADE_COOLDOWN = 16;
  const int SHOT_KIND_PLAYER_GRENADE = 4;
  const int GRENADE_DAMAGE = 40, GRENADE_COOLDOWN = 60, GRENADE_FUSE_TICKS = 90;
  const int SFX_GRENADE = 3;
  const float GRENADE_THROW_SPEED = 8.0f, GRENADE_LOB_SPEED = 9.0f;
  const float GRENADE_SPAWN_OFFSET = 24.0f, GRENADE_SPAWN_HEIGHT = 20.0f;
  const float VOL_GRENADE_THROW = 80.0f;

  if (player_stats[STAT_GRENADE_COOLDOWN] > 0 ||
      player_stats[STAT_GRENADES] <= 0) {
    return;
  }

  player_stats[STAT_GRENADE_COOLDOWN] = GRENADE_COOLDOWN;
  player_stats[STAT_GRENADES]--;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_GRENADE, VOL_GRENADE_THROW);

  float x = player_stats[STAT_FACING] > 0
                ? player_motion[PLAYER_POS_X] +
                      static_cast<float>(player_stats[STAT_WIDTH])
                : player_motion[PLAYER_POS_X] - GRENADE_SPAWN_OFFSET;
  spawn_shot(shot_floats, shot_ints, max_shots, SHOT_KIND_PLAYER_GRENADE, x,
             player_motion[PLAYER_POS_Y] + GRENADE_SPAWN_HEIGHT,
             static_cast<float>(player_stats[STAT_FACING]) *
                 GRENADE_THROW_SPEED,
             -GRENADE_LOB_SPEED, GRENADE_DAMAGE, GRENADE_FUSE_TICKS);
}

void handle_weapons(const float player_motion[8], int player_stats[21],
                    char **grid, int level_columns, int level_rows,
                    int *tile_timer, int *tile_state, float enemy_floats[][7],
                    int enemy_ints[][9], int max_enemies,
                    const float enemy_type_settings[][14], int enemy_type_count,
                    float shot_floats[][4], int shot_ints[][4], int max_shots,
                    int game_info[12], int kill_tick_history[][32],
                    int kill_history_next[], int history_size,
                    int ticks_per_sec, float effect_floats[][2],
                    int effect_ints[][4], int max_effects,
                    float pickup_floats[][3], int pickup_ints[][2],
                    int max_pickups, int tile_size, bool attack_pressed,
                    bool switch_pressed, bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  const int STAT_WEAPON = 11, STAT_WHIP_COOLDOWN = 14;
  const int STAT_MAGNUM_COOLDOWN = 15, STAT_GRENADE_COOLDOWN = 16,
            STAT_WHIP_FLASH = 17;
  const int WEAPON_COUNT = 3, WEAPON_WHIP = 0, WEAPON_MAGNUM = 1;
  const int SFX_MENU = 10;
  const float VOL_MENU_SWITCH = 60.0f;

  if (player_stats[STAT_WHIP_COOLDOWN] > 0) {
    player_stats[STAT_WHIP_COOLDOWN]--;
  }
  if (player_stats[STAT_MAGNUM_COOLDOWN] > 0) {
    player_stats[STAT_MAGNUM_COOLDOWN]--;
  }
  if (player_stats[STAT_GRENADE_COOLDOWN] > 0) {
    player_stats[STAT_GRENADE_COOLDOWN]--;
  }
  if (player_stats[STAT_WHIP_FLASH] > 0) {
    player_stats[STAT_WHIP_FLASH]--;
  }

  if (switch_pressed) {
    player_stats[STAT_WEAPON] = (player_stats[STAT_WEAPON] + 1) % WEAPON_COUNT;
    play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor, SFX_MENU, VOL_MENU_SWITCH);
  }

  if (!attack_pressed) {
    return;
  }

  if (player_stats[STAT_WEAPON] == WEAPON_WHIP) {
    try_whip(player_motion, player_stats, grid, level_columns, level_rows,
             tile_timer, tile_state, enemy_floats, enemy_ints, max_enemies,
             enemy_type_settings, enemy_type_count, game_info,
             kill_tick_history, kill_history_next, history_size, ticks_per_sec,
             effect_floats, effect_ints, max_effects, pickup_floats,
             pickup_ints, max_pickups, tile_size, audio_enabled, sfx_buffers,
             sfx_pool, sfx_count, pool_size, sfx_cursor, rng_state);
  } else if (player_stats[STAT_WEAPON] == WEAPON_MAGNUM) {
    fire_gun(player_motion, player_stats, shot_floats, shot_ints, max_shots,
             audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor);
  } else {
    throw_grenade(player_motion, player_stats, shot_floats, shot_ints,
                  max_shots, audio_enabled, sfx_buffers, sfx_pool, sfx_count,
                  pool_size, sfx_cursor);
  }
}

void update_stage_tiles(char **grid, int level_columns, int level_rows,
                        int *tile_timer, int *tile_state,
                        const float player_motion[8], int player_stats[21],
                        int game_info[12], int tile_size, int ticks_per_sec,
                        bool audio_enabled, SoundBuffer sfx_buffers[],
                        Sound sfx_pool[], int sfx_count, int pool_size,
                        int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_ON_GROUND = 4;
  const int GAME_ELECTRIC_TIMER = 8;
  const char TILE_EMPTY = '.', TILE_ELECTRIC = 'Z';
  const char TILE_CRUMBLE = 'c', TILE_VINE = 'v';
  const int ELECTRIC_DAMAGE = 12, SFX_ZAP = 11;
  const int CRUMBLE_DELAY_TICKS = 45;
  const int CRUMBLE_RESPAWN_TICKS = 6 * ticks_per_sec;
  const float FOOT_INSET = 2.0f, GROUND_PROBE = 2.0f;

  float tile_size_f = static_cast<float>(tile_size);

  int p_left = static_cast<int>(player_motion[PLAYER_POS_X] / tile_size_f);
  int p_right =
      static_cast<int>((player_motion[PLAYER_POS_X] +
                        static_cast<float>(player_stats[STAT_WIDTH])) /
                       tile_size_f);
  int p_top = static_cast<int>(player_motion[PLAYER_POS_Y] / tile_size_f);
  int p_bottom =
      static_cast<int>((player_motion[PLAYER_POS_Y] +
                        static_cast<float>(player_stats[STAT_HEIGHT])) /
                       tile_size_f);

  for (int row = p_top; row <= p_bottom; row++) {
    for (int col = p_left; col <= p_right; col++) {
      if (tile_at(grid, level_columns, level_rows, row, col) == TILE_ELECTRIC &&
          tile_solid(grid, level_columns, level_rows, row, col,
                     game_info[GAME_ELECTRIC_TIMER])) {
        hurt_player(player_stats, ELECTRIC_DAMAGE, game_info, audio_enabled,
                    sfx_buffers, sfx_pool, sfx_count, pool_size, sfx_cursor,
                    SFX_ZAP);
      }
    }
  }

  for (int row = 0; row < level_rows; row++) {
    for (int col = 0; col < level_columns; col++) {
      int index = row * level_columns + col;
      char c = grid[row][col];
      if (is_crumbling_tile(c) || tile_state[index] == 2) {
        if (tile_state[index] == 1) {
          tile_timer[index]--;
          if (tile_timer[index] <= 0) {
            grid[row][col] = TILE_EMPTY;
            tile_state[index] = 2;
            tile_timer[index] = CRUMBLE_RESPAWN_TICKS;
          }
        } else if (tile_state[index] == 2) {
          tile_timer[index]--;
          if (tile_timer[index] <= 0) {
            grid[row][col] = TILE_CRUMBLE;
            tile_state[index] = 0;
          }
        }
      } else if (c == TILE_EMPTY && tile_state[index] == 1) {
        tile_timer[index]--;
        if (tile_timer[index] <= 0) {
          grid[row][col] = TILE_VINE;
          tile_state[index] = 0;
        }
      }
    }
  }

  if (player_stats[STAT_ON_GROUND]) {
    int row = static_cast<int>((player_motion[PLAYER_POS_Y] +
                                static_cast<float>(player_stats[STAT_HEIGHT]) +
                                GROUND_PROBE) /
                               tile_size_f);
    int left_foot =
        clamp_int(static_cast<int>((player_motion[PLAYER_POS_X] + FOOT_INSET) /
                                   tile_size_f),
                  0, level_columns - 1);
    int right_foot = clamp_int(
        static_cast<int>((player_motion[PLAYER_POS_X] +
                          static_cast<float>(player_stats[STAT_WIDTH]) -
                          FOOT_INSET) /
                         tile_size_f),
        0, level_columns - 1);
    if (row >= 0 && row < level_rows) {
      for (int col = left_foot; col <= right_foot; col++) {
        if (is_crumbling_tile(grid[row][col])) {
          int index = row * level_columns + col;
          if (tile_state[index] == 0) {
            tile_state[index] = 1;
            tile_timer[index] = CRUMBLE_DELAY_TICKS;
          }
        }
      }
    }
  }
}

// ===========================================================================
// 8. Rendering (Allowed SFML calls + built-in Color values only)
// ===========================================================================

void draw_picture(RenderWindow &window, Sprite &sprite, Texture textures[],
                  int max_textures, int index, float x, float y, float w,
                  float h, bool flip) {
  if (index < 0 || index >= max_textures || textures[index].getSize().x == 0 ||
      textures[index].getSize().y == 0) {
    return;
  }

  int tex_w = static_cast<int>(textures[index].getSize().x);
  int tex_h = static_cast<int>(textures[index].getSize().y);
  sprite.setTexture(textures[index]);
  sprite.setTextureRect(IntRect(0, 0, tex_w, tex_h));

  float scale_x = w / static_cast<float>(tex_w);
  float scale_y = h / static_cast<float>(tex_h);
  if (flip) {
    sprite.setScale(-scale_x, scale_y);
    sprite.setPosition(x + w, y);
  } else {
    sprite.setScale(scale_x, scale_y);
    sprite.setPosition(x, y);
  }
  window.draw(sprite);
}

int visual_theme_for_stage(int stage) {
  const int STAGE_LEVEL1 = 1, STAGE_LEVEL2 = 2, STAGE_LEVEL3 = 3;
  if (stage <= STAGE_LEVEL1) {
    return 0; // assets/backgrounds/level1.png & assets/tiles/level1.png
  }
  if (stage == STAGE_LEVEL2) {
    return 1; // assets/backgrounds/level2.png & assets/tiles/level2.png
  }
  if (stage == STAGE_LEVEL3) {
    return 2; // assets/backgrounds/level3.png & assets/tiles/level3.png
  }
  return 3; // assets/backgrounds/levelx.png & assets/tiles/levelx.png
}

void draw_background(RenderWindow &window, Sprite &sprite, Texture textures[],
                     int max_textures, int stage, int screen_w, int screen_h) {
  const int TEX_BACKGROUND_BASE = 0;
  int index = TEX_BACKGROUND_BASE + visual_theme_for_stage(stage);
  draw_picture(window, sprite, textures, max_textures, index, 0.0f, 0.0f,
               static_cast<float>(screen_w), static_cast<float>(screen_h),
               false);
}

int tile_atlas_index(char c, int electric_timer) {
  const char TILE_SOLID = '#', TILE_PLATFORM = '=', TILE_LADDER = 'H';
  const char TILE_WATER = 'F', TILE_WATERFALL = 'W', TILE_ELECTRIC = 'Z';
  const char TILE_BELT_RIGHT = '>', TILE_BELT_LEFT = '<';
  const char TILE_CURRENT_RIGHT = '}', TILE_CURRENT_LEFT = '{';
  const char TILE_EXIT = 'X';
  const int ATLAS_NONE = -1, ATLAS_SOLID = 0, ATLAS_PLATFORM = 1;
  const int ATLAS_LADDER = 2, ATLAS_CRUMBLE = 3, ATLAS_VINE = 4;
  const int ATLAS_EXIT = 5, ATLAS_BELT_RIGHT = 6, ATLAS_BELT_LEFT = 7;
  const int ATLAS_CURRENT_RIGHT = 8, ATLAS_CURRENT_LEFT = 9;
  const int ATLAS_WATERFALL = 10, ATLAS_ELECTRIC_ON = 11;
  const int ATLAS_ELECTRIC_OFF = 12, ATLAS_WATER = 13;
  const int ELECTRIC_CYCLE_TICKS = 60, ELECTRIC_CYCLE_STEPS = 5;
  const int ELECTRIC_ON_STEPS = 3;

  if (c == TILE_SOLID) {
    return ATLAS_SOLID;
  }
  if (c == TILE_PLATFORM) {
    return ATLAS_PLATFORM;
  }
  if (c == TILE_LADDER) {
    return ATLAS_LADDER;
  }
  if (is_crumbling_tile(c)) {
    return ATLAS_CRUMBLE;
  }
  if (is_vine_tile(c)) {
    return ATLAS_VINE;
  }
  if (c == TILE_EXIT) {
    return ATLAS_EXIT;
  }
  if (c == TILE_BELT_RIGHT) {
    return ATLAS_BELT_RIGHT;
  }
  if (c == TILE_BELT_LEFT) {
    return ATLAS_BELT_LEFT;
  }
  if (c == TILE_CURRENT_RIGHT) {
    return ATLAS_CURRENT_RIGHT;
  }
  if (c == TILE_CURRENT_LEFT) {
    return ATLAS_CURRENT_LEFT;
  }
  if (c == TILE_WATERFALL) {
    return ATLAS_WATERFALL;
  }
  if (c == TILE_ELECTRIC) {
    bool on = (electric_timer / ELECTRIC_CYCLE_TICKS) % ELECTRIC_CYCLE_STEPS <
              ELECTRIC_ON_STEPS;
    return on ? ATLAS_ELECTRIC_ON : ATLAS_ELECTRIC_OFF;
  }
  if (c == TILE_WATER) {
    return ATLAS_WATER;
  }
  return ATLAS_NONE;
}

void draw_tiles(RenderWindow &window, Sprite &sprite, Texture textures[],
                int max_textures, char **grid, int level_columns,
                int level_rows, int camera_x, int electric_timer, int stage,
                int tile_size, int screen_w) {
  const int TEX_TILE_BASE = 5, TEX_TILE_BLOCK = 23, TILE_ATLAS_COLUMNS = 8;
  const char TILE_EMPTY = '.', TILE_PLAYER_START = 'P', TILE_SOLID = '#';

  int atlas = TEX_TILE_BASE + visual_theme_for_stage(stage);
  int first_col = camera_x / tile_size;
  int last_col = first_col + screen_w / tile_size;
  float tile_size_f = static_cast<float>(tile_size);

  int atlas_w = static_cast<int>(textures[atlas].getSize().x);
  int atlas_h = static_cast<int>(textures[atlas].getSize().y);
  sprite.setTexture(textures[atlas]);
  sprite.setScale(1.0f, 1.0f);

  for (int row = 0; row < level_rows; row++) {
    for (int col = first_col; col <= last_col; col++) {
      if (col < 0 || col >= level_columns) {
        continue;
      }

      char c = grid[row][col];
      if (c == TILE_EMPTY || c == TILE_PLAYER_START) {
        continue;
      }

      float x = static_cast<float>(col * tile_size - camera_x);
      float y = static_cast<float>(row * tile_size);

      int index = tile_atlas_index(c, electric_timer);
      if (index < 0) {
        continue;
      }

      int src_x = (index % TILE_ATLAS_COLUMNS) * tile_size;
      int src_y = (index / TILE_ATLAS_COLUMNS) * tile_size;

      if (atlas_w >= src_x + tile_size && atlas_h >= src_y + tile_size) {
        sprite.setTextureRect(IntRect(src_x, src_y, tile_size, tile_size));
        sprite.setPosition(x, y);
        window.draw(sprite);
      } else if (c == TILE_SOLID || is_crumbling_tile(c)) {
        draw_picture(window, sprite, textures, max_textures, TEX_TILE_BLOCK, x,
                     y, tile_size_f, tile_size_f, false);
        sprite.setTexture(textures[atlas]);
        sprite.setScale(1.0f, 1.0f);
      }
    }
  }
}

void draw_world_entities(
    RenderWindow &window, Sprite &sprite, Texture textures[], int max_textures,
    const float enemy_floats[][7], const int enemy_ints[][9], int max_enemies,
    const float shot_floats[][4], const int shot_ints[][4], int max_shots,
    const float effect_floats[][2], const int effect_ints[][4], int max_effects,
    const float pickup_floats[][3], const int pickup_ints[][2], int max_pickups,
    const float player_motion[8], const int player_stats[21], int camera_x,
    int level_ticks) {
  const int PICKUP_X = 0, PICKUP_Y = 1, PICKUP_ACTIVE = 0, PICKUP_KIND = 1;
  const int PICKUP_KIND_AMMO = 0;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_DIRECTION = 4;
  const int SHOT_X = 0, SHOT_Y = 1, SHOT_VEL_X = 2;
  const int SHOT_ACTIVE = 0, SHOT_KIND = 1;
  const int SHOT_KIND_PLAYER_BULLET = 1, SHOT_KIND_PLAYER_GRENADE = 4;
  const int EFFECT_X = 0, EFFECT_Y = 1;
  const int EFFECT_ACTIVE = 0, EFFECT_LIFE = 2, EFFECT_MAX_LIFE = 3;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2;
  const int STAT_INVULNERABLE_TICKS = 10, STAT_WHIP_FLASH = 17;
  const int TEX_ENEMY_BASE = 9, TEX_PICKUP_AMMO = 16, TEX_PICKUP_HEALTH = 17;
  const int TEX_FX_BULLET = 18, TEX_FX_GRENADE = 19, TEX_FX_EXPLOSION = 20;
  const int TEX_FX_ENEMY_SHOT = 21, TEX_PLAYER = 22, TEX_FX_WHIP = 24;
  const int WHIP_RANGE = 120, INVULN_BLINK_TICKS = 4, INVULN_BLINK_PHASES = 2;
  const float PICKUP_SIZE = 32.0f, PICKUP_BOB_SPEED = 0.08f,
              PICKUP_BOB_HEIGHT = 4.0f;
  const float SHOT_DRAW_ENEMY = 18.0f, SHOT_DRAW_BULLET = 20.0f,
              SHOT_DRAW_GRENADE = 24.0f;
  const float EFFECT_MIN_SIZE = 24.0f, EFFECT_GROWTH = 40.0f;
  const float WHIP_DRAW_HEIGHT = 20.0f, WHIP_DRAW_Y_FACTOR = 0.35f;

  float cam_x = static_cast<float>(camera_x);

  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][PICKUP_ACTIVE]) {
      continue;
    }
    int tex_idx = pickup_ints[i][PICKUP_KIND] == PICKUP_KIND_AMMO
                      ? TEX_PICKUP_AMMO
                      : TEX_PICKUP_HEALTH;
    float bob =
        sin((static_cast<float>(level_ticks) + pickup_floats[i][PICKUP_X]) *
            PICKUP_BOB_SPEED) *
        PICKUP_BOB_HEIGHT;
    draw_picture(window, sprite, textures, max_textures, tex_idx,
                 pickup_floats[i][PICKUP_X] - cam_x,
                 pickup_floats[i][PICKUP_Y] + bob, PICKUP_SIZE, PICKUP_SIZE,
                 false);
  }

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE]) {
      continue;
    }
    int type = enemy_ints[i][ENEMY_KIND];
    bool flip = enemy_floats[i][ENEMY_VEL_X] < 0.0f ||
                (enemy_floats[i][ENEMY_VEL_X] == 0.0f &&
                 enemy_ints[i][ENEMY_DIRECTION] < 0);
    draw_picture(window, sprite, textures, max_textures, TEX_ENEMY_BASE + type,
                 enemy_floats[i][ENEMY_X] - cam_x, enemy_floats[i][ENEMY_Y],
                 enemy_floats[i][ENEMY_WIDTH], enemy_floats[i][ENEMY_HEIGHT],
                 flip);
  }

  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][SHOT_ACTIVE]) {
      continue;
    }
    int kind = shot_ints[i][SHOT_KIND];
    int tex_idx = TEX_FX_ENEMY_SHOT;
    float size = SHOT_DRAW_ENEMY;
    if (kind == SHOT_KIND_PLAYER_BULLET) {
      tex_idx = TEX_FX_BULLET;
      size = SHOT_DRAW_BULLET;
    } else if (kind == SHOT_KIND_PLAYER_GRENADE) {
      tex_idx = TEX_FX_GRENADE;
      size = SHOT_DRAW_GRENADE;
    }
    draw_picture(window, sprite, textures, max_textures, tex_idx,
                 shot_floats[i][SHOT_X] - cam_x - size / 2.0f,
                 shot_floats[i][SHOT_Y] - size / 2.0f, size, size,
                 shot_floats[i][SHOT_VEL_X] < 0.0f);
  }

  for (int i = 0; i < max_effects; i++) {
    if (!effect_ints[i][EFFECT_ACTIVE]) {
      continue;
    }
    int max_life = effect_ints[i][EFFECT_MAX_LIFE] > 0
                       ? effect_ints[i][EFFECT_MAX_LIFE]
                       : 1;
    float progress = 1.0f - static_cast<float>(effect_ints[i][EFFECT_LIFE]) /
                                static_cast<float>(max_life);
    float size = EFFECT_MIN_SIZE + progress * EFFECT_GROWTH;
    draw_picture(window, sprite, textures, max_textures, TEX_FX_EXPLOSION,
                 effect_floats[i][EFFECT_X] - cam_x - size / 2.0f,
                 effect_floats[i][EFFECT_Y] - size / 2.0f, size, size, false);
  }

  if (!(player_stats[STAT_INVULNERABLE_TICKS] > 0 &&
        (player_stats[STAT_INVULNERABLE_TICKS] / INVULN_BLINK_TICKS) %
                INVULN_BLINK_PHASES ==
            0)) {
    draw_picture(window, sprite, textures, max_textures, TEX_PLAYER,
                 player_motion[PLAYER_POS_X] - cam_x,
                 player_motion[PLAYER_POS_Y],
                 static_cast<float>(player_stats[STAT_WIDTH]),
                 static_cast<float>(player_stats[STAT_HEIGHT]),
                 player_stats[STAT_FACING] < 0);
  }

  if (player_stats[STAT_WHIP_FLASH] > 0) {
    float whip_w = static_cast<float>(WHIP_RANGE);
    float whip_h = WHIP_DRAW_HEIGHT;
    float whip_x = player_stats[STAT_FACING] > 0
                       ? player_motion[PLAYER_POS_X] +
                             static_cast<float>(player_stats[STAT_WIDTH]) -
                             cam_x
                       : player_motion[PLAYER_POS_X] - whip_w - cam_x;
    float whip_y =
        player_motion[PLAYER_POS_Y] +
        static_cast<float>(player_stats[STAT_HEIGHT]) * WHIP_DRAW_Y_FACTOR;
    draw_picture(window, sprite, textures, max_textures, TEX_FX_WHIP, whip_x,
                 whip_y, whip_w, whip_h, player_stats[STAT_FACING] < 0);
  }
}

// ===========================================================================
// 9. Stage Metadata, Reset, Asset Loader & Overlays
// ===========================================================================

const char *stage_name(int stage) {
  const int STAGE_TUTORIAL = 0, STAGE_LEVEL1 = 1;
  const int STAGE_LEVEL2 = 2, STAGE_LEVEL3 = 3;
  if (stage == STAGE_TUTORIAL) {
    return "TUTORIAL - TRAINING GROUNDS";
  }
  if (stage == STAGE_LEVEL1) {
    return "LEVEL 1 - THE CONSTRUCTION SITE";
  }
  if (stage == STAGE_LEVEL2) {
    return "LEVEL 2 - THE SEWERS";
  }
  if (stage == STAGE_LEVEL3) {
    return "LEVEL 3 - CLIFFS, WATERFALLS AND JUNGLE";
  }
  return "LEVEL X - GEL CARTEL STRONGHOLD";
}

const char *stage_objective(int stage) {
  const int STAGE_TUTORIAL = 0, STAGE_LEVEL1 = 1;
  const int STAGE_LEVEL2 = 2, STAGE_LEVEL3 = 3;
  if (stage == STAGE_TUTORIAL) {
    return "PRACTICE JUMPING, VINES, AND WEAPONS (J / Q).";
  }
  if (stage == STAGE_LEVEL1) {
    return "CROSS THE GIRDERS AND REACH THE EXIT.";
  }
  if (stage == STAGE_LEVEL2) {
    return "SURVIVE THE SEWERS AND FIND THE EXIT.";
  }
  if (stage == STAGE_LEVEL3) {
    return "SWING THE VINES AND CROSS THE WATERFALLS.";
  }
  return "DEFEAT THE FINAL GAUNTLET AND REACH THE EXIT.";
}

int stage_name_chars(int stage) {
  const int MAX_STAGES = 5;
  const int chars[MAX_STAGES] = {27, 31, 20, 39, 31};
  return chars[clamp_int(stage, 0, MAX_STAGES - 1)];
}

int stage_objective_chars(int stage) {
  const int MAX_STAGES = 5;
  const int chars[MAX_STAGES] = {45, 37, 37, 41, 45};
  return chars[clamp_int(stage, 0, MAX_STAGES - 1)];
}

void reset_entities(int enemy_ints[][9], int max_enemies, int shot_ints[][4],
                    int max_shots, int effect_ints[][4], int max_effects,
                    int pickup_ints[][2], int max_pickups) {
  const int ENEMY_ACTIVE = 0, ENEMY_HEALTH = 2, ENEMY_SCORED = 8;
  const int ENEMY_SCORED_DONE = 2, SHOT_ACTIVE = 0, EFFECT_ACTIVE = 0,
            PICKUP_ACTIVE = 0;

  for (int i = 0; i < max_enemies; i++) {
    enemy_ints[i][ENEMY_ACTIVE] = 0;
    enemy_ints[i][ENEMY_HEALTH] = 0;
    enemy_ints[i][ENEMY_SCORED] = ENEMY_SCORED_DONE;
  }
  for (int i = 0; i < max_shots; i++) {
    shot_ints[i][SHOT_ACTIVE] = 0;
  }
  for (int i = 0; i < max_effects; i++) {
    effect_ints[i][EFFECT_ACTIVE] = 0;
  }
  for (int i = 0; i < max_pickups; i++) {
    pickup_ints[i][PICKUP_ACTIVE] = 0;
  }
}

void reset_kill_history(int kill_tick_history[][32], int kill_history_next[],
                        int enemy_type_count, int history_size) {
  const int KILL_NEVER = -100000;
  for (int i = 0; i < enemy_type_count; i++) {
    kill_history_next[i] = 0;
    for (int j = 0; j < history_size; j++) {
      kill_tick_history[i][j] = KILL_NEVER;
    }
  }
}

bool prepare_stage(int new_stage, int game_info[12], float player_motion[8],
                   int player_stats[21], char **&grid, int &level_columns,
                   int &level_rows, int *&tile_timer, int *&tile_state,
                   float &start_x, float &start_y, int &exit_col, int &exit_row,
                   float enemy_floats[][7], int enemy_ints[][9],
                   int max_enemies, int shot_ints[][4], int max_shots,
                   int effect_ints[][4], int max_effects, int pickup_ints[][2],
                   int max_pickups, const float enemy_type_settings[][14],
                   int enemy_type_count, int tile_size, int &message_kind,
                   unsigned int &rng_state) {
  const int GAME_MODE = 0, GAME_STAGE = 1, GAME_MODE_TIMER = 2;
  const int GAME_LEVEL_TICKS = 6, GAME_CAMERA_X = 7, GAME_ELECTRIC_TIMER = 8;
  const int GAME_HEALTH_TIMER = 9, GAME_MESSAGE_TIMER = 10,
            GAME_DAMAGE_FLASH = 11;
  const int MODE_STAGE_INTRO = 1, MESSAGE_STAGE_NAME = 0;
  const int MESSAGE_TICKS = 120, STAGE_INTRO_TICKS = 120;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, PLAYER_VEL_X = 2,
            PLAYER_VEL_Y = 3;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2,
            STAT_GROUND_TILE = 3;
  const int STAT_ON_GROUND = 4, STAT_CROUCHING = 5, STAT_ON_LADDER = 6;
  const int STAT_ON_VINE = 7, STAT_HEALTH = 8, STAT_MAX_HEALTH = 9;
  const int STAT_INVULNERABLE_TICKS = 10, STAT_WEAPON = 11, STAT_AMMO = 12;
  const int STAT_GRENADES = 13, STAT_WHIP_COOLDOWN = 14,
            STAT_MAGNUM_COOLDOWN = 15;
  const int STAT_GRENADE_COOLDOWN = 16, STAT_WHIP_FLASH = 17,
            STAT_WATERFALL_TICKS = 18;
  const int STAT_VINE_COLUMN = 19, STAT_VINE_LENGTH = 20;
  const int PLAYER_WIDTH = 54, PLAYER_STAND_H = 96;
  const int PLAYER_START_HP = 100, PLAYER_MAX_HP = 100;
  const int WEAPON_WHIP = 0, MAGNUM_AMMO_PER_LEVEL = 10, GRENADES_PER_LEVEL = 3;
  const int VINE_DEFAULT_LEN = 210, STAGE_START_INVULN_TICKS = 90;
  const char TILE_EMPTY = '.';

  reset_entities(enemy_ints, max_enemies, shot_ints, max_shots, effect_ints,
                 max_effects, pickup_ints, max_pickups);
  free_level(grid, level_columns, level_rows, tile_timer, tile_state);

  grid = load_level(new_stage, level_columns, level_rows, start_x, start_y,
                    exit_col, exit_row, tile_timer, tile_state, tile_size,
                    PLAYER_STAND_H);
  if (grid == nullptr) {
    cout << "Error: failed to load stage " << new_stage << " map file.\n";
    return false;
  }

  spawn_map_enemies(grid, level_columns, level_rows, enemy_floats, enemy_ints,
                    max_enemies, enemy_type_settings, enemy_type_count,
                    new_stage, tile_size, rng_state);

  game_info[GAME_STAGE] = new_stage;
  game_info[GAME_LEVEL_TICKS] = 0;
  game_info[GAME_CAMERA_X] = 0;
  game_info[GAME_ELECTRIC_TIMER] = 0;
  game_info[GAME_HEALTH_TIMER] = 0;
  game_info[GAME_DAMAGE_FLASH] = 0;
  game_info[GAME_MESSAGE_TIMER] = MESSAGE_TICKS;

  player_motion[PLAYER_POS_X] = start_x;
  player_motion[PLAYER_POS_Y] = start_y;
  player_motion[PLAYER_VEL_X] = 0.0f;
  player_motion[PLAYER_VEL_Y] = 0.0f;

  player_stats[STAT_WIDTH] = PLAYER_WIDTH;
  player_stats[STAT_HEIGHT] = PLAYER_STAND_H;
  player_stats[STAT_FACING] = 1;
  player_stats[STAT_GROUND_TILE] = TILE_EMPTY;
  player_stats[STAT_ON_GROUND] = 0;
  player_stats[STAT_CROUCHING] = 0;
  player_stats[STAT_ON_LADDER] = 0;
  player_stats[STAT_ON_VINE] = 0;
  player_stats[STAT_HEALTH] = PLAYER_START_HP;
  player_stats[STAT_MAX_HEALTH] = PLAYER_MAX_HP;
  player_stats[STAT_WEAPON] = WEAPON_WHIP;
  player_stats[STAT_AMMO] = MAGNUM_AMMO_PER_LEVEL;
  player_stats[STAT_GRENADES] = GRENADES_PER_LEVEL;
  player_stats[STAT_WHIP_COOLDOWN] = 0;
  player_stats[STAT_MAGNUM_COOLDOWN] = 0;
  player_stats[STAT_GRENADE_COOLDOWN] = 0;
  player_stats[STAT_WHIP_FLASH] = 0;
  player_stats[STAT_WATERFALL_TICKS] = 0;
  player_stats[STAT_VINE_COLUMN] = -1;
  player_stats[STAT_VINE_LENGTH] = VINE_DEFAULT_LEN;
  player_stats[STAT_INVULNERABLE_TICKS] = STAGE_START_INVULN_TICKS;

  game_info[GAME_MODE] = MODE_STAGE_INTRO;
  game_info[GAME_MODE_TIMER] = STAGE_INTRO_TICKS;
  message_kind = MESSAGE_STAGE_NAME;
  return true;
}

bool load_game_assets(Texture textures[], int texture_count, Font &font,
                      bool &font_ready, bool &audio_enabled,
                      SoundBuffer sfx_buffers[], int max_sfx, Music &menu_music,
                      bool &menu_music_ok, Music &level_music,
                      bool &level_music_ok) {
  const int ASSET_TEX_COUNT = 25, ASSET_SFX_COUNT = 12;
  const float MUSIC_MENU_VOLUME = 45.0f, MUSIC_MUTED = 0.0f;

  // Exact mapping to project directory tree under assets/
  const char *primary_tex[ASSET_TEX_COUNT] = {
      "assets/backgrounds/level1.png",             // 0: Stage 0/1 BG
      "assets/backgrounds/level2.png",             // 1: Stage 2 BG
      "assets/backgrounds/level3.png",             // 2: Stage 3 BG
      "assets/backgrounds/levelx.png",             // 3: Stage X BG
      "assets/backgrounds/menu.png",               // 4: Menu BG
      "assets/tiles/level1.png",                   // 5: Stage 0/1 tiles
      "assets/tiles/level2.png",                   // 6: Stage 2 tiles
      "assets/tiles/level3.png",                   // 7: Stage 3 tiles
      "assets/tiles/levelx.png",                   // 8: Stage X tiles
      "assets/sprites/enemies/spiked_crawler.png", // 9: Enemy 0
      "assets/sprites/enemies/blue_jumper.png",    // 10: Enemy 1
      "assets/sprites/enemies/flying_insect.png",  // 11: Enemy 2
      "assets/sprites/enemies/leopard.png",        // 12: Enemy 3
      "assets/sprites/enemies/green_shooter.png",  // 13: Enemy 4
      "assets/sprites/enemies/tribal_warrior.png", // 14: Enemy 5
      "assets/sprites/enemies/leaping_fish.png",   // 15: Enemy 6
      "assets/sprites/items/ammo.png",             // 16: Ammo pickup
      "assets/sprites/items/health.png",           // 17: Health pickup
      "assets/sprites/fx/bullet.png",              // 18: Magnum bullet
      "assets/sprites/ui/weapon_grenade.png",      // 19: Grenade projectile
      "assets/sprites/fx/explosion_0.png",         // 20: Explosion FX
      "assets/sprites/fx/enemy_bolt.png",          // 21: Enemy shot
      "assets/sprites/player/hart_sprite.png",     // 22: Player sprite
      "assets/tiles/block1.png",                   // 23: Solid block fallback
      "assets/sprites/ui/weapon_whip.png"};        // 24: Whip slash FX

  const char *secondary_tex[ASSET_TEX_COUNT] = {
      "assets/backgrounds/starter_city.png", // 0 fallback
      "assets/backgrounds/level1.png",       // 1 fallback
      "assets/backgrounds/level1.png",       // 2 fallback
      "assets/backgrounds/level3.png",       // 3 fallback
      "assets/backgrounds/starter_city.png", // 4 fallback
      "assets/tiles/block1.png",             // 5 fallback
      "assets/tiles/level1.png",             // 6 fallback
      "assets/tiles/level1.png",             // 7 fallback
      "assets/tiles/level3.png",             // 8 fallback
      nullptr,                               // 9
      nullptr,                               // 10
      nullptr,                               // 11
      nullptr,                               // 12
      nullptr,                               // 13
      nullptr,                               // 14
      nullptr,                               // 15
      nullptr,                               // 16
      nullptr,                               // 17
      nullptr,                               // 18
      "assets/sprites/fx/fireball.png",      // 19 fallback
      nullptr,                               // 20
      nullptr,                               // 21
      nullptr,                               // 22
      nullptr,                               // 23
      "assets/sprites/fx/fireball.png"};     // 24 fallback

  int tex_limit =
      texture_count < ASSET_TEX_COUNT ? texture_count : ASSET_TEX_COUNT;
  for (int i = 0; i < tex_limit; i++) {
    if (!load_texture_fallback(textures[i], primary_tex[i], secondary_tex[i])) {
      cout << "Error: failed to load texture " << primary_tex[i] << "\n";
    }
  }

  font_ready =
      font.loadFromFile(
          "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf") ||
      font.loadFromFile(
          "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf") ||
      font.loadFromFile("C:/Windows/Fonts/arialbd.ttf");
  if (!font_ready) {
    cout << "Error: failed to load system font\n";
  }

  const char *sfx_paths[ASSET_SFX_COUNT] = {
      "assets/music/jump.wav",      "assets/music/whip.wav",
      "assets/music/shot.wav",      "assets/music/grenade.wav",
      "assets/music/explosion.wav", "assets/music/hit.wav",
      "assets/music/hurt.wav",      "assets/music/death.wav",
      "assets/music/pickup.wav",    "assets/music/clear.wav",
      "assets/music/menu.wav",      "assets/music/zap.wav"};

  audio_enabled = true;
  int sfx_limit = max_sfx < ASSET_SFX_COUNT ? max_sfx : ASSET_SFX_COUNT;
  for (int i = 0; i < sfx_limit; i++) {
    if (!sfx_buffers[i].loadFromFile(sfx_paths[i])) {
      cout << "Error: failed to load sound " << sfx_paths[i] << "\n";
      audio_enabled = false;
    }
  }

  menu_music_ok = menu_music.openFromFile("assets/music/music_menu.wav");
  level_music_ok = level_music.openFromFile("assets/music/music_level1.ogg");
  if (!menu_music_ok) {
    cout << "Error: failed to load assets/music/music_menu.wav\n";
  }
  if (!level_music_ok) {
    cout << "Error: failed to load assets/music/music_level1.ogg\n";
  }

  if (menu_music_ok) {
    menu_music.setLoop(true);
    menu_music.setVolume(MUSIC_MENU_VOLUME);
    menu_music.play();
  }
  if (level_music_ok) {
    level_music.setLoop(true);
    level_music.setVolume(MUSIC_MUTED);
    level_music.play();
  }
  return true;
}

void update_music(bool in_menu, Music &menu_music, bool menu_music_ok,
                  Music &level_music, bool level_music_ok) {
  const float MUSIC_MENU_VOLUME = 45.0f, MUSIC_LEVEL_VOLUME = 40.0f,
              MUSIC_MUTED = 0.0f;
  if (menu_music_ok) {
    menu_music.setVolume(in_menu ? MUSIC_MENU_VOLUME : MUSIC_MUTED);
  }
  if (level_music_ok) {
    level_music.setVolume(in_menu ? MUSIC_MUTED : MUSIC_LEVEL_VOLUME);
  }
}

void draw_hud_and_overlays(RenderWindow &window, Text &ui_text, bool font_ready,
                           const int game_info[12], const int player_stats[21],
                           int message_kind, int screen_w, int screen_h,
                           int ticks_per_sec) {
  const int GAME_MODE = 0, GAME_STAGE = 1, GAME_SCORE = 3;
  const int GAME_LEVEL_TICKS = 6, GAME_MESSAGE_TIMER = 10;
  const int STAT_HEALTH = 8, STAT_WEAPON = 11, STAT_AMMO = 12,
            STAT_GRENADES = 13;
  const int MODE_STAGE_INTRO = 1, MODE_STAGE_CLEAR = 3, MODE_GAME_OVER = 4,
            MODE_VICTORY = 5;
  const int WEAPON_MAGNUM = 1, WEAPON_GRENADE = 2, MESSAGE_LEVEL_CLEAR = 1;
  const int PLAYER_MAX_HP = 100, MAGNUM_MAX_AMMO = 10, LOW_HP_THRESHOLD = 30;
  const float HUD_MARGIN_X = 24.0f, HUD_ROW1_Y = 20.0f, HUD_ROW2_Y = 52.0f,
              HUD_ROW3_Y = 80.0f;
  const float HUD_FOOT_Y = static_cast<float>(screen_h) - 36.0f;
  const unsigned int HUD_BIG_FONT = 22, HUD_MID_FONT = 20, HUD_SMALL_FONT = 18,
                     HUD_FOOT_FONT = 16;
  const float HUD_HP_VALUE_X = 66.0f, HUD_SLASH_GAP = 6.0f,
              HUD_SLASH_ADVANCE = 22.0f;
  const float HUD_SCORE_X = static_cast<float>(screen_w) - 240.0f,
              HUD_SCORE_VALUE_X = HUD_SCORE_X + 84.0f;
  const float HUD_AMMO_VALUE_X = 80.0f, HUD_GRENADE_LABEL_X = 210.0f,
              HUD_GRENADE_VALUE_X = 310.0f;
  const float HUD_TIME_X = static_cast<float>(screen_w) - 160.0f,
              HUD_TIME_VALUE_X = HUD_TIME_X + 54.0f;
  const float MESSAGE_Y = 150.0f, INTRO_NAME_Y = 270.0f,
              INTRO_OBJECTIVE_Y = 340.0f, INTRO_READY_Y = 410.0f;
  const float CLEAR_TITLE_Y = 300.0f, CLEAR_SCORE_Y = 380.0f,
              CLEAR_LABEL_X = 480.0f, CLEAR_VALUE_X = 582.0f;
  const float DIED_TITLE_Y = 300.0f, DIED_HINT_Y = 390.0f;
  const float VICTORY_TITLE_Y = 250.0f, VICTORY_SCORE_Y = 340.0f,
              VICTORY_LABEL_X = 430.0f, VICTORY_VALUE_X = 632.0f,
              VICTORY_HINT_Y = 420.0f;
  const unsigned int MESSAGE_FONT = 28, INTRO_NAME_FONT = 36,
                     INTRO_OBJECTIVE_FONT = 22, INTRO_READY_FONT = 22;
  const unsigned int CLEAR_TITLE_FONT = 44, CLEAR_SCORE_FONT = 28,
                     DIED_TITLE_FONT = 44, DIED_HINT_FONT = 24;
  const unsigned int VICTORY_TITLE_FONT = 48, VICTORY_SCORE_FONT = 28,
                     VICTORY_HINT_FONT = 22;
  const char TXT_LEVEL_CLEAR[] = "LEVEL CLEAR", TXT_GET_READY[] = "GET READY";
  const char TXT_YOU_DIED[] = "YOU DIED", TXT_RETRY[] = "PRESS SPACE TO RETRY";
  const char TXT_VICTORY[] = "VICTORY",
             TXT_BACK_TO_MENU[] = "PRESS SPACE FOR MENU";
  const int LEN_LEVEL_CLEAR = 11, LEN_GET_READY = 9, LEN_YOU_DIED = 8,
            LEN_RETRY = 20, LEN_VICTORY = 7, LEN_BACK_TO_MENU = 20;

  int hp = player_stats[STAT_HEALTH];
  Color hp_color = hp > LOW_HP_THRESHOLD ? Color::Green : Color::Red;

  draw_text(window, ui_text, font_ready, "HP", HUD_MARGIN_X, HUD_ROW1_Y,
            HUD_BIG_FONT, hp_color);
  float pen_x = draw_number(window, ui_text, font_ready, hp, HUD_HP_VALUE_X,
                            HUD_ROW1_Y, HUD_BIG_FONT, hp_color);
  draw_text(window, ui_text, font_ready, "/", pen_x + HUD_SLASH_GAP, HUD_ROW1_Y,
            HUD_BIG_FONT, hp_color);
  draw_number(window, ui_text, font_ready, PLAYER_MAX_HP,
              pen_x + HUD_SLASH_ADVANCE, HUD_ROW1_Y, HUD_BIG_FONT, hp_color);

  draw_text(window, ui_text, font_ready, "SCORE", HUD_SCORE_X, HUD_ROW1_Y,
            HUD_BIG_FONT, Color::Yellow);
  draw_number(window, ui_text, font_ready, game_info[GAME_SCORE],
              HUD_SCORE_VALUE_X, HUD_ROW1_Y, HUD_BIG_FONT, Color::Yellow);

  const char *weapon_name = "LASER WHIP";
  if (player_stats[STAT_WEAPON] == WEAPON_MAGNUM) {
    weapon_name = ".44 MAGNUM";
  } else if (player_stats[STAT_WEAPON] == WEAPON_GRENADE) {
    weapon_name = "GRENADE";
  }
  draw_text(window, ui_text, font_ready, weapon_name, HUD_MARGIN_X, HUD_ROW2_Y,
            HUD_MID_FONT, Color::Cyan);

  draw_text(window, ui_text, font_ready, "AMMO", HUD_MARGIN_X, HUD_ROW3_Y,
            HUD_SMALL_FONT, Color::White);
  pen_x =
      draw_number(window, ui_text, font_ready, player_stats[STAT_AMMO],
                  HUD_AMMO_VALUE_X, HUD_ROW3_Y, HUD_SMALL_FONT, Color::White);
  draw_text(window, ui_text, font_ready, "/", pen_x + HUD_SLASH_GAP, HUD_ROW3_Y,
            HUD_SMALL_FONT, Color::White);
  draw_number(window, ui_text, font_ready, MAGNUM_MAX_AMMO,
              pen_x + HUD_SLASH_ADVANCE, HUD_ROW3_Y, HUD_SMALL_FONT,
              Color::White);
  draw_text(window, ui_text, font_ready, "GRENADES", HUD_GRENADE_LABEL_X,
            HUD_ROW3_Y, HUD_SMALL_FONT, Color::White);
  draw_number(window, ui_text, font_ready, player_stats[STAT_GRENADES],
              HUD_GRENADE_VALUE_X, HUD_ROW3_Y, HUD_SMALL_FONT, Color::White);

  draw_text(window, ui_text, font_ready, stage_name(game_info[GAME_STAGE]),
            HUD_MARGIN_X, HUD_FOOT_Y, HUD_FOOT_FONT, Color::White);
  draw_text(window, ui_text, font_ready, "TIME", HUD_TIME_X, HUD_FOOT_Y,
            HUD_FOOT_FONT, Color::White);
  draw_number(window, ui_text, font_ready,
              game_info[GAME_LEVEL_TICKS] / ticks_per_sec, HUD_TIME_VALUE_X,
              HUD_FOOT_Y, HUD_FOOT_FONT, Color::White);

  if (game_info[GAME_MESSAGE_TIMER] > 0) {
    if (message_kind == MESSAGE_LEVEL_CLEAR) {
      draw_text_center(window, ui_text, font_ready, TXT_LEVEL_CLEAR,
                       LEN_LEVEL_CLEAR, MESSAGE_Y, MESSAGE_FONT, Color::Yellow,
                       screen_w);
    } else {
      draw_text_center(window, ui_text, font_ready,
                       stage_name(game_info[GAME_STAGE]),
                       stage_name_chars(game_info[GAME_STAGE]), MESSAGE_Y,
                       MESSAGE_FONT, Color::Yellow, screen_w);
    }
  }

  int state = game_info[GAME_MODE];
  if (state == MODE_STAGE_INTRO) {
    draw_text_center(window, ui_text, font_ready,
                     stage_name(game_info[GAME_STAGE]),
                     stage_name_chars(game_info[GAME_STAGE]), INTRO_NAME_Y,
                     INTRO_NAME_FONT, Color::Yellow, screen_w);
    draw_text_center(
        window, ui_text, font_ready, stage_objective(game_info[GAME_STAGE]),
        stage_objective_chars(game_info[GAME_STAGE]), INTRO_OBJECTIVE_Y,
        INTRO_OBJECTIVE_FONT, Color::White, screen_w);
    draw_text_center(window, ui_text, font_ready, TXT_GET_READY, LEN_GET_READY,
                     INTRO_READY_Y, INTRO_READY_FONT, Color::Cyan, screen_w);
  } else if (state == MODE_STAGE_CLEAR) {
    draw_text_center(window, ui_text, font_ready, TXT_LEVEL_CLEAR,
                     LEN_LEVEL_CLEAR, CLEAR_TITLE_Y, CLEAR_TITLE_FONT,
                     Color::Yellow, screen_w);
    draw_text(window, ui_text, font_ready, "SCORE", CLEAR_LABEL_X,
              CLEAR_SCORE_Y, CLEAR_SCORE_FONT, Color::White);
    draw_number(window, ui_text, font_ready, game_info[GAME_SCORE],
                CLEAR_VALUE_X, CLEAR_SCORE_Y, CLEAR_SCORE_FONT, Color::White);
  } else if (state == MODE_GAME_OVER) {
    draw_text_center(window, ui_text, font_ready, TXT_YOU_DIED, LEN_YOU_DIED,
                     DIED_TITLE_Y, DIED_TITLE_FONT, Color::Red, screen_w);
    draw_text_center(window, ui_text, font_ready, TXT_RETRY, LEN_RETRY,
                     DIED_HINT_Y, DIED_HINT_FONT, Color::White, screen_w);
  } else if (state == MODE_VICTORY) {
    draw_text_center(window, ui_text, font_ready, TXT_VICTORY, LEN_VICTORY,
                     VICTORY_TITLE_Y, VICTORY_TITLE_FONT, Color::Yellow,
                     screen_w);
    draw_text(window, ui_text, font_ready, "FINAL SCORE", VICTORY_LABEL_X,
              VICTORY_SCORE_Y, VICTORY_SCORE_FONT, Color::White);
    draw_number(window, ui_text, font_ready, game_info[GAME_SCORE],
                VICTORY_VALUE_X, VICTORY_SCORE_Y, VICTORY_SCORE_FONT,
                Color::White);
    draw_text_center(window, ui_text, font_ready, TXT_BACK_TO_MENU,
                     LEN_BACK_TO_MENU, VICTORY_HINT_Y, VICTORY_HINT_FONT,
                     Color::Cyan, screen_w);
  }
}

void draw_menu_screen(RenderWindow &window, Sprite &sprite, Texture textures[],
                      int max_textures, Text &ui_text, bool font_ready,
                      int screen_w, int screen_h) {
  const int TEX_BACKGROUND_MENU = 4;
  const float MENU_TITLE_Y = 90.0f, MENU_SUBTITLE_Y = 160.0f;
  const float MENU_MOVE_Y = 250.0f, MENU_JUMP_Y = 285.0f,
              MENU_ATTACK_Y = 320.0f, MENU_SWITCH_Y = 355.0f;
  const float MENU_SELECT_Y = 425.0f, MENU_START_Y = 620.0f;
  const unsigned int MENU_TITLE_FONT = 48, MENU_SUBTITLE_FONT = 22,
                     MENU_HELP_FONT = 20;
  const unsigned int MENU_SELECT_FONT = 18, MENU_START_FONT = 24;
  const char TXT_MENU_TITLE[] = "VICE: PROJECT DOOM";
  const char TXT_MENU_SUBTITLE[] = "DETECTIVE QUINN HART VS THE GEL CARTEL";
  const char TXT_MENU_MOVE[] = "ARROWS / WASD  -  MOVE, CLIMB, CROUCH";
  const char TXT_MENU_JUMP[] = "SPACE  -  JUMP";
  const char TXT_MENU_ATTACK[] =
      "J / Z / K / F  -  ATTACK (WHIP / MAGNUM / GRENADE)";
  const char TXT_MENU_SWITCH[] = "Q / X / TAB  -  SWITCH WEAPON";
  const char TXT_MENU_SELECT[] =
      "STAGE SELECT: [T] TUTORIAL  [1] LVL1  [2] LVL2  [3] LVL3  [X] LVL X";
  const char TXT_MENU_START[] =
      "PRESS SPACE TO START (TUTORIAL -> LEVEL 1-3 -> LEVEL X)";
  const int LEN_MENU_TITLE = 18, LEN_MENU_SUBTITLE = 38, LEN_MENU_MOVE = 37,
            LEN_MENU_JUMP = 14;
  const int LEN_MENU_ATTACK = 50, LEN_MENU_SWITCH = 29, LEN_MENU_SELECT = 67,
            LEN_MENU_START = 55;

  draw_picture(window, sprite, textures, max_textures, TEX_BACKGROUND_MENU,
               0.0f, 0.0f, static_cast<float>(screen_w),
               static_cast<float>(screen_h), false);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_TITLE, LEN_MENU_TITLE,
                   MENU_TITLE_Y, MENU_TITLE_FONT, Color::Yellow, screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_SUBTITLE,
                   LEN_MENU_SUBTITLE, MENU_SUBTITLE_Y, MENU_SUBTITLE_FONT,
                   Color::Cyan, screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_MOVE, LEN_MENU_MOVE,
                   MENU_MOVE_Y, MENU_HELP_FONT, Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_JUMP, LEN_MENU_JUMP,
                   MENU_JUMP_Y, MENU_HELP_FONT, Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_ATTACK,
                   LEN_MENU_ATTACK, MENU_ATTACK_Y, MENU_HELP_FONT, Color::White,
                   screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_SWITCH,
                   LEN_MENU_SWITCH, MENU_SWITCH_Y, MENU_HELP_FONT, Color::White,
                   screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_SELECT,
                   LEN_MENU_SELECT, MENU_SELECT_Y, MENU_SELECT_FONT,
                   Color::Green, screen_w);
  draw_text_center(window, ui_text, font_ready, TXT_MENU_START, LEN_MENU_START,
                   MENU_START_Y, MENU_START_FONT, Color::Yellow, screen_w);
}
