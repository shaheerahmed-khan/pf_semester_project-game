// ===========================================================================
// VICE: Project Doom - Streamlined Single-File Build (main.cpp)
// Procedural C++17 / SFML 2.6 implementation (zero globals, zero
// structs/classes, zero std::vector; relies on transitive headers from
// <SFML/Audio.hpp> & <SFML/Graphics.hpp>).
// ===========================================================================

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iostream>

using namespace sf;
using namespace std;

// ===========================================================================
// Function Prototypes
// ===========================================================================

// 1. Utilities, Randomness, Audio & Text
float clamp_float(float value, float low, float high);
int clamp_int(int value, int low, int high);
int max_int(int a, int b);
float min_float(float a, float b);
float max_float(float a, float b);
bool boxes_overlap(float ax, float ay, float aw, float ah, float bx, float by,
                   float bw, float bh);
unsigned int next_random(unsigned int &rng_state);
int random_int(unsigned int &rng_state, int low, int high);
void play_sfx(bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor, int id, float vol);
void draw_text(RenderWindow &window, Text &ui_text, bool font_ready,
               const char *str, float x, float y, unsigned int char_size,
               Color color);
void draw_text_center(RenderWindow &window, Text &ui_text, bool font_ready,
                      const char *str, int char_count, float y,
                      unsigned int char_size, Color color, int screen_w);
float draw_number(RenderWindow &window, Text &ui_text, bool font_ready,
                  int value, float x, float y, unsigned int char_size,
                  Color color);

// 2. Tile Grid, Level Loading & Cleanup
char tile_at(char **grid, int level_columns, int level_rows, int row, int col);
bool is_crumbling_tile(char c);
bool is_vine_tile(char c);
bool is_floor_support(char c);
bool is_electric_on(int electric_timer);
bool tile_solid(char **grid, int level_columns, int level_rows, int row,
                int col, int electric_timer);
bool is_floor_tile(char **grid, int level_columns, int level_rows, int row,
                   int col, int electric_timer);
bool box_solid(char **grid, int level_columns, int level_rows, float x, float y,
               float w, float h, int electric_timer, int tile_size);
void free_level(char **&grid, int &level_columns, int &level_rows,
                int *&tile_timer, int *&tile_state);
const char *level_path_for(int stage);
bool open_level_file(ifstream &file, int stage);
bool measure_level(int stage, int &rows, int &columns);
char **load_level(int stage, int &level_columns, int &level_rows,
                  float &start_x, float &start_y, int &exit_col, int &exit_row,
                  int *&tile_timer, int *&tile_state, int tile_size,
                  int player_stand_h);

// 3. Spawning & Scoring
void spawn_enemy(float enemy_floats[][7], int enemy_ints[][10], int max_enemies,
                 const float enemy_type_settings[][14], int enemy_type_count,
                 int type, float x, float y, unsigned int &rng_state);
int parse_enemy_token(char c);
void spawn_map_enemies(char **grid, int level_columns, int level_rows,
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int tile_size,
                       unsigned int &rng_state);
void reset_level_spawning(int stage, int quota[], int &spawn_cooldown,
                          int &spawn_cycle, int &spawn_surge,
                          int enemy_type_count);
void fill_stage_quota(int stage, int quota[], int enemy_type_count);
void update_level_spawning(int stage, int quota[], int &spawn_cooldown,
                           int &spawn_cycle, int &spawn_surge,
                           float enemy_floats[][7], int enemy_ints[][10],
                           int max_enemies,
                           const float enemy_type_settings[][14],
                           int enemy_type_count, char **grid, int level_columns,
                           int level_rows, int tile_size,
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

// 4. Player Physics, Vines & Health
void move_player_x(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount);
void move_player_y(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount, bool drop_through);
void detach_vine(float player_motion[8], int player_stats[28], bool left,
                 bool right, bool jump_away, bool jump_pressed,
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor);
void update_vine(float player_motion[8], int player_stats[28], char **grid,
                 int level_columns, int level_rows, int electric_timer,
                 int tile_size, bool left, bool right, bool down,
                 bool jump_pressed, bool audio_enabled,
                 SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                 int pool_size, int &sfx_cursor);
int player_center_col(const float player_motion[8], const int player_stats[28],
                      int level_columns, float tile_size_f);
int player_center_row(const float player_motion[8], const int player_stats[28],
                      int level_rows, float tile_size_f);
void grab_vine(float player_motion[8], int player_stats[28], char **grid,
               int level_columns, int level_rows, int electric_timer,
               int tile_size, bool up);
void update_player(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, bool left, bool right, bool up, bool down,
                   bool jump_pressed, bool audio_enabled,
                   SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                   int pool_size, int &sfx_cursor);
bool hurt_player(int player_stats[28], int amount, int game_info[],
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
                    int player_stats[28], int game_info[18], bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor);
void damage_enemy(float enemy_floats[][7], int enemy_ints[][10],
                  int max_enemies, int index, int amount,
                  const float enemy_type_settings[][14], int enemy_type_count,
                  int player_stats[28], int game_info[],
                  int kill_tick_history[][32], int kill_history_next[],
                  int history_size, int ticks_per_sec, float effect_floats[][2],
                  int effect_ints[][4], int max_effects,
                  float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, bool audio_enabled,
                  SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                  int pool_size, int &sfx_cursor, unsigned int &rng_state);

// 6. Enemy AI & Projectiles
void enemy_shoot(const float enemy_floats[][7], int i,
                 const float player_motion[8], const int player_stats[28],
                 float shot_floats[][4], int shot_ints[][4], int max_shots,
                 int kind, float speed, int damage);
void enemy_gravity(float enemy_floats[][7], int enemy_ints[][10], int i,
                   char **grid, int level_columns, int level_rows,
                   int electric_timer, int tile_size);
void enemy_move_x(float enemy_floats[][7], int enemy_ints[][10], int i,
                  char **grid, int level_columns, int level_rows,
                  int electric_timer, int tile_size);
int face_target(float center_x, float target_x);
void update_single_enemy(float enemy_floats[][7], int enemy_ints[][10], int i,
                         const float enemy_type_settings[][14],
                         int enemy_type_count, char **grid, int level_columns,
                         int level_rows, const float player_motion[8],
                         const int player_stats[28], float shot_floats[][4],
                         int shot_ints[][4], int max_shots, int electric_timer,
                         int tile_size, int max_enemies,
                         unsigned int &rng_state);
void update_enemies(float enemy_floats[][7], int enemy_ints[][10],
                    int max_enemies, const float enemy_type_settings[][14],
                    int enemy_type_count, char **grid, int level_columns,
                    int level_rows, const float player_motion[8],
                    int player_stats[28], float shot_floats[][4],
                    int shot_ints[][4], int max_shots, int game_info[],
                    int tile_size, bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor, unsigned int &rng_state);
void spawn_shot(float shot_floats[][4], int shot_ints[][4], int max_shots,
                int kind, float x, float y, float vx, float vy, int damage,
                int life);
void explode_grenade(float ex, float ey, float enemy_floats[][7],
                     int enemy_ints[][10], int max_enemies, int damage,
                     const float enemy_type_settings[][14],
                     int enemy_type_count, int player_stats[28],
                     int game_info[], int kill_tick_history[][32],
                     int kill_history_next[], int history_size,
                     int ticks_per_sec, float effect_floats[][2],
                     int effect_ints[][4], int max_effects,
                     float pickup_floats[][3], int pickup_ints[][2],
                     int max_pickups, bool audio_enabled,
                     SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                     int pool_size, int &sfx_cursor, unsigned int &rng_state);
void update_shots(float shot_floats[][4], int shot_ints[][4], int max_shots,
                  char **grid, int level_columns, int level_rows,
                  const float player_motion[8], int player_stats[28],
                  float enemy_floats[][7], int enemy_ints[][10],
                  int max_enemies, const float enemy_type_settings[][14],
                  int enemy_type_count, float effect_floats[][2],
                  int effect_ints[][4], int max_effects,
                  float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, int game_info[], int kill_tick_history[][32],
                  int kill_history_next[], int history_size, int ticks_per_sec,
                  int tile_size, bool slow, bool audio_enabled,
                  SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                  int pool_size, int &sfx_cursor, unsigned int &rng_state);

// 7. Weapons & Dynamic Stage Hazards
void cut_vines(const float player_motion[8], int player_stats[28], char **grid,
               int level_columns, int level_rows, int *tile_timer,
               int *tile_state, int tile_size, int ticks_per_sec);
void try_whip(const float player_motion[8], int player_stats[28], char **grid,
              int level_columns, int level_rows, int *tile_timer,
              int *tile_state, float enemy_floats[][7], int enemy_ints[][10],
              int max_enemies, const float enemy_type_settings[][14],
              int enemy_type_count, int game_info[],
              int kill_tick_history[][32], int kill_history_next[],
              int history_size, int ticks_per_sec, float effect_floats[][2],
              int effect_ints[][4], int max_effects, float pickup_floats[][3],
              int pickup_ints[][2], int max_pickups, int tile_size,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor,
              unsigned int &rng_state);
void fire_gun(const float player_motion[8], int player_stats[28],
              float shot_floats[][4], int shot_ints[][4], int max_shots,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor);
void throw_grenade(const float player_motion[8], int player_stats[28],
                   float shot_floats[][4], int shot_ints[][4], int max_shots,
                   bool audio_enabled, SoundBuffer sfx_buffers[],
                   Sound sfx_pool[], int sfx_count, int pool_size,
                   int &sfx_cursor);
void handle_weapons(
    const float player_motion[8], int player_stats[28], char **grid,
    int level_columns, int level_rows, int *tile_timer, int *tile_state,
    float enemy_floats[][7], int enemy_ints[][10], int max_enemies,
    const float enemy_type_settings[][14], int enemy_type_count,
    float shot_floats[][4], int shot_ints[][4], int max_shots, int game_info[],
    int kill_tick_history[][32], int kill_history_next[], int history_size,
    int ticks_per_sec, float effect_floats[][2], int effect_ints[][4],
    int max_effects, float pickup_floats[][3], int pickup_ints[][2],
    int max_pickups, int tile_size, bool attack_pressed, bool switch_pressed,
    bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
    int sfx_count, int pool_size, int &sfx_cursor, unsigned int &rng_state);
void update_stage_tiles(char **grid, int level_columns, int level_rows,
                        int *tile_timer, int *tile_state,
                        const float player_motion[8], int player_stats[28],
                        int game_info[], int tile_size, int ticks_per_sec,
                        bool audio_enabled, SoundBuffer sfx_buffers[],
                        Sound sfx_pool[], int sfx_count, int pool_size,
                        int &sfx_cursor);
void update_trap_tiles(char **grid, int level_columns, int level_rows,
                       float player_motion[8], int player_stats[28],
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int *tile_state, int tile_size,
                       unsigned int &rng_state);

// 8. Rendering Pipeline
void draw_entity_tex(RenderWindow &window, Sprite &sprite, Texture &tex,
                     float dest_x, float dest_y, float dest_w, float dest_h,
                     bool flip);
void draw_entity_subrect(RenderWindow &window, Sprite &sprite, Texture &tex,
                         int src_x, int src_y, int src_w, int src_h,
                         float dest_x, float dest_y, float dest_w, float dest_h,
                         bool flip);
void draw_sheet_cell(RenderWindow &window, Sprite &sprite, Texture &tex,
                     int src_x, int src_y, int src_w, int src_h, float box_x,
                     float box_y, float box_w, float box_h, bool flip);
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
    const float enemy_floats[][7], const int enemy_ints[][10], int max_enemies,
    const float shot_floats[][4], const int shot_ints[][4], int max_shots,
    const float effect_floats[][2], const int effect_ints[][4], int max_effects,
    const float pickup_floats[][3], const int pickup_ints[][2], int max_pickups,
    const float player_motion[8], int player_stats[28], int camera_x,
    int level_ticks, const int enemy_tex_slot[], const int enemy_sheet_group[],
    const int pickup_tex_slot[], const int asset_cell_w[],
    const int asset_cell_h[], const int asset_sheet_cols[],
    const int asset_anim_row[], const int asset_anim_frames[]);

// 9. Stage State, Persistence & UI Overlays
const char *stage_name(int stage);
const char *stage_objective(int stage);
int stage_name_chars(int stage);
int stage_objective_chars(int stage);
void reset_entities(int enemy_ints[][10], int max_enemies, int shot_ints[][4],
                    int max_shots, int effect_ints[][4], int max_effects,
                    int pickup_ints[][2], int max_pickups);
void reset_kill_history(int kill_tick_history[][32], int kill_history_next[],
                        int enemy_type_count, int history_size);
bool prepare_stage(int new_stage, int game_info[], float player_motion[8],
                   int player_stats[28], char **&grid, int &level_columns,
                   int &level_rows, int *&tile_timer, int *&tile_state,
                   float &start_x, float &start_y, int &exit_col, int &exit_row,
                   float enemy_floats[][7], int enemy_ints[][10],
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
void save_game_state(int slot, int stage, int score, int lives,
                     const float player_motion[8], int player_stats[28],
                     char **grid, int level_columns, int level_rows,
                     const float enemy_floats[][7], const int enemy_ints[][10],
                     int max_enemies);
bool load_game_state(int slot, int &stage, int &score, int &lives,
                     float player_motion[8], int player_stats[28], char **grid,
                     int level_columns, int level_rows, float enemy_floats[][7],
                     int enemy_ints[][10], int max_enemies);
void add_leaderboard_entry(const char *name, int score);
int read_leaderboard(int scores[], int max_entries);
void draw_hud_and_overlays(RenderWindow &window, Text &ui_text, bool font_ready,
                           const int game_info[], const int player_stats[28],
                           int message_kind, int screen_w, int screen_h,
                           int ticks_per_sec);
void draw_menu_screen(RenderWindow &window, Sprite &sprite, Texture textures[],
                      int max_textures, Text &ui_text, bool font_ready,
                      int screen_w, int screen_h);

// ===========================================================================
// Main Entry Point
// ===========================================================================

int main() {
  const int SCREEN_W = 1152;
  const int SCREEN_H = 896;
  const int TILE_SIZE = 64;
  const int TICKS_PER_SEC = 60;
  const float FIXED_DT = 1.0f / 60.0f;
  const float MAX_FRAME_SECONDS = 0.25f;
  const int MAX_CATCHUP_STEPS = 4;
  const char WINDOW_TITLE[] = "VICE: Project Doom";

  const int MAX_STAGES = 5;
  const int ENEMY_MINION = 15;
  const int ENEMY_TYPE_COUNT = 16;
  const int ENEMY_CFG_COLS = 14;
  const int MAX_ENEMIES = 64;
  const int MAX_SHOTS = 128;
  const int MAX_EFFECTS = 128;
  const int MAX_PICKUPS = 16;
  const int MAX_TEXTURES = 48;
  const int MAX_SFX = 12;
  const int SFX_POOL_SIZE = 24;
  const int KILL_HISTORY_SIZE = 32;
  const int LEVEL_BONUS_TIERS = 3;

  const int ENEMY_FLOAT_FIELDS = 7, ENEMY_INT_FIELDS = 10;
  const int SHOT_FLOAT_FIELDS = 4, SHOT_INT_FIELDS = 4;
  const int EFFECT_FLOAT_FIELDS = 2, EFFECT_INT_FIELDS = 4;
  const int PICKUP_FLOAT_FIELDS = 3, PICKUP_INT_FIELDS = 2;
  const int PLAYER_FLOAT_FIELDS = 8, PLAYER_INT_FIELDS = 28;
  const int GAME_FIELDS = 18;

  // Sprite sheet definitions: 6x6 uniform frame grids sharing 6 animation rows
  const int SHEET_GROUP_COUNT = 3;
  const int SHEET_ENEMY = 0, SHEET_BOSS = 1;
  const int SHEET_NO_SHEET = -1;
  const int SHEET_COLS = 6;

  const int ANIM_COUNT = 6;
  const int ANIM_IDLE = 0, ANIM_WALK = 1, ANIM_JUMP = 2;
  const int ANIM_ATTACK = 3, ANIM_HURT = 4, ANIM_DEATH = 5;

  const int asset_cell_w[SHEET_GROUP_COUNT] = {
      1536 / SHEET_COLS, 2304 / SHEET_COLS, 768 / SHEET_COLS};
  const int asset_cell_h[SHEET_GROUP_COUNT] = {
      1536 / SHEET_COLS, 2304 / SHEET_COLS, 1152 / SHEET_COLS};
  const int asset_sheet_cols[SHEET_GROUP_COUNT] = {SHEET_COLS, SHEET_COLS,
                                                   SHEET_COLS};
  const int asset_anim_row[ANIM_COUNT] = {ANIM_IDLE,   ANIM_WALK, ANIM_JUMP,
                                          ANIM_ATTACK, ANIM_HURT, ANIM_DEATH};
  const int asset_anim_frames[ANIM_COUNT] = {2, 6, 2, 2, 1, 1};

  // Contiguous texture slots 10..25 for enemies
  const int enemy_tex_slot[ENEMY_TYPE_COUNT] = {10, 11, 12, 13, 14, 15, 16, 17,
                                                18, 19, 20, 21, 22, 23, 24, 25};

  const int enemy_sheet_group[ENEMY_TYPE_COUNT] = {
      SHEET_ENEMY,    SHEET_ENEMY, SHEET_ENEMY,    SHEET_ENEMY,
      SHEET_ENEMY,    SHEET_ENEMY, SHEET_ENEMY,    SHEET_NO_SHEET,
      SHEET_NO_SHEET, SHEET_ENEMY, SHEET_NO_SHEET, SHEET_ENEMY,
      SHEET_BOSS,     SHEET_BOSS,  SHEET_BOSS,     SHEET_ENEMY};

  const int PICKUP_KIND_HEALTH = 1, PICKUP_KIND_COUNT = 5;
  const int pickup_tex_slot[PICKUP_KIND_COUNT] = {39, 40, 41, 42, 43};

  const int GAME_MODE = 0, GAME_STAGE = 1, GAME_MODE_TIMER = 2, GAME_SCORE = 3;
  const int GAME_DEATHS = 4, GAME_DAMAGED = 5, GAME_LEVEL_TICKS = 6;
  const int GAME_CAMERA_X = 7, GAME_ELECTRIC_TIMER = 8, GAME_HEALTH_TIMER = 9;
  const int GAME_MESSAGE_TIMER = 10, GAME_DAMAGE_FLASH = 11;
  const int GAME_LIVES = 12, GAME_TIME_DILATION_TICKS = 13;
  const int GAME_DAMAGE_REDUCTION_TICKS = 14, GAME_REWIND_READY = 15;
  const int GAME_REWIND_ACTIVE = 16, GAME_PAUSED = 17;

  const int MODE_MENU = 0, MODE_STAGE_INTRO = 1, MODE_PLAYING = 2;
  const int MODE_STAGE_CLEAR = 3, MODE_GAME_OVER = 4, MODE_VICTORY = 5;

  const int STAGE_TUTORIAL = 0, STAGE_LEVEL1 = 1, STAGE_LEVEL2 = 2;
  const int STAGE_LEVEL3 = 3, STAGE_LEVELX = 4;

  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int PLAYER_VEL_X = 2, PLAYER_VEL_Y = 3;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_ON_LADDER = 6,
            STAT_ON_VINE = 7;
  const int STAT_HEALTH = 8, STAT_MAX_HEALTH = 9, STAT_INVULNERABLE_TICKS = 10;
  const int STAT_NO_GRAVITY = 23, STAT_INVINCIBLE = 24;
  const int STAT_UNLIMITED_AMMO = 25, STAT_HELPER = 26;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2;
  const int ENEMY_MAX_HEALTH = 3, ENEMY_HELPER = 9;
  const int SHOT_ACTIVE = 0;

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

  // Enemy Configuration Table:
  // {width, height, hp, contact_dmg, walk_spd, score_pts, param1..param8}
  const float enemy_type_settings[ENEMY_TYPE_COUNT][ENEMY_CFG_COLS] = {
      {56.0f, 40.0f, 20.0f, 10.0f, 2.0f, 50.0f, 0, 0, 0, 0, 0, 0, 0, 0},
      {48.0f, 64.0f, 30.0f, 10.0f, 0.0f, 75.0f, 4.0f, 16.0f, 60.0f, 500.0f, 0,
       0, 0, 0},
      {40.0f, 32.0f, 10.0f, 5.0f, 0.0f, 75.0f, 2.5f, 1.5f, 0.1f, 3.0f, 0, 0, 0,
       0},
      {80.0f, 48.0f, 40.0f, 20.0f, 1.5f, 100.0f, 7.0f, 420.0f, 100.0f, 45.0f,
       60.0f, 0, 0, 0},
      {48.0f, 80.0f, 20.0f, 10.0f, 0.0f, 100.0f, 520.0f, 120.0f, 90.0f, 0, 0, 0,
       0, 0},
      {56.0f, 96.0f, 50.0f, 20.0f, 1.2f, 125.0f, 1.5f, 6.0f, 360.0f, 110.0f,
       90.0f, 30.0f, 15.0f, 60.0f},
      {32.0f, 40.0f, 20.0f, 15.0f, 0.0f, 100.0f, 18.0f, 90.0f, 0, 0, 0, 0, 0,
       0},
      {60.0f, 104.0f, 90.0f, 20.0f, 1.3f, 100.0f, 34.0f, 5.5f, 44.0f, 50.0f, 0,
       0, 0, 0},
      {44.0f, 92.0f, 40.0f, 15.0f, 3.0f, 125.0f, 13.0f, 42.0f, 440.0f, 0, 0, 0,
       0, 0},
      {52.0f, 34.0f, 20.0f, 10.0f, 3.6f, 80.0f, 70.0f, 200.0f, 0, 0, 0, 0, 0,
       0},
      {56.0f, 44.0f, 55.0f, 18.0f, 0.0f, 150.0f, 17.0f, 5.0f, 95.0f, 560.0f, 0,
       0, 0, 0},
      {64.0f, 64.0f, 120.0f, 15.0f, 1.6f, 175.0f, 420.0f, 0, 0, 0, 0, 0, 0, 0},
      {300.0f, 190.0f, 600.0f, 25.0f, 1.1f, 0.0f, 90.0f, 3.0f, 0, 0, 0, 0, 0,
       0},
      {232.0f, 296.0f, 380.0f, 25.0f, 2.0f, 0.0f, 70.0f, 0, 0, 0, 0, 0, 0, 0},
      {210.0f, 250.0f, 240.0f, 20.0f, 2.6f, 5000.0f, 0.20f, 0, 0, 0, 0, 0, 0,
       0},
      {48.0f, 56.0f, 15.0f, 10.0f, 2.4f, 60.0f, 0, 0, 0, 0, 0, 0, 0, 0}};

  const int level_points[MAX_STAGES] = {250, 1000, 1500, 2000, 2500};
  const int l1_limit[LEVEL_BONUS_TIERS] = {60, 45, 30};
  const int l1_bonus[LEVEL_BONUS_TIERS] = {500, 1000, 1200};
  const int lx_limit[LEVEL_BONUS_TIERS] = {120, 90, 75};
  const int lx_bonus[LEVEL_BONUS_TIERS] = {1500, 2000, 2500};
  const int NO_DAMAGE_BONUS = 10000;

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

  Music menu_music, level_music;
  bool menu_music_ok = false, level_music_ok = false;

  load_game_assets(textures, MAX_TEXTURES, font, font_ready, audio_enabled,
                   sfx_buffers, MAX_SFX, menu_music, menu_music_ok, level_music,
                   level_music_ok);
  if (font_ready) {
    ui_text.setFont(font);
  }

  int game_info[GAME_FIELDS] = {};
  const int INITIAL_LIVES = 3;
  game_info[GAME_LIVES] = INITIAL_LIVES;

  float player_motion[PLAYER_FLOAT_FIELDS] = {};
  int player_stats[PLAYER_INT_FIELDS] = {};
  char **grid = nullptr;
  int level_columns = 0, level_rows = 0;
  int *tile_timer = nullptr, *tile_state = nullptr;
  float start_x = 0.0f, start_y = 0.0f;
  int exit_col = -1, exit_row = -1;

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
  int stage_quota[ENEMY_TYPE_COUNT] = {};
  int spawn_cooldown = 0, spawn_cycle = 0, spawn_surge = 1;
  int saved_overheal = 0;

  // Ring buffer storing the last 600 ticks (10 seconds) for time rewind
  const int REWIND_TICKS = 600, REWIND_RATE = 4, REWIND_FIELDS = 8;
  float rewind_ring[REWIND_TICKS][REWIND_FIELDS] = {};
  int rewind_next = 0, rewind_len = 0, rewind_step = 0;
  bool rewind_held = false;

  RenderWindow window(VideoMode(static_cast<unsigned int>(SCREEN_W),
                                static_cast<unsigned int>(SCREEN_H)),
                      WINDOW_TITLE);

  Clock clock;
  float accumulator = 0.0f;
  bool jump_held = false, attack_held = false, switch_held = false;
  bool pause_was_down = false;
  int cheat_prev = 0, save_slot = 0;
  bool leaderboard_added = false;
  bool save_held = false, load_held = false;

  while (window.isOpen()) {
    // Manual fixed-step spinlock using sf::Clock
    while (clock.getElapsedTime().asSeconds() < FIXED_DT) {
    }
    float elapsed = min_float(clock.restart().asSeconds(), MAX_FRAME_SECONDS);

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

    // Toggleable debug cheats (F1: Godmode, F2: Infinite Ammo, F3: No Gravity,
    // F4: Companion)
    int cheat_now = (Keyboard::isKeyPressed(Keyboard::F1) ? 1 : 0) |
                    (Keyboard::isKeyPressed(Keyboard::F2) ? 2 : 0) |
                    (Keyboard::isKeyPressed(Keyboard::F3) ? 4 : 0) |
                    (Keyboard::isKeyPressed(Keyboard::F4) ? 8 : 0);
    int cheat_edge = cheat_now & ~cheat_prev;
    cheat_prev = cheat_now;

    if (game_info[GAME_MODE] == MODE_PLAYING) {
      if (cheat_edge & 1)
        player_stats[STAT_INVINCIBLE] ^= 1;
      if (cheat_edge & 2)
        player_stats[STAT_UNLIMITED_AMMO] ^= 1;
      if (cheat_edge & 4)
        player_stats[STAT_NO_GRAVITY] ^= 1;
      if (cheat_edge & 8) {
        int existing = -1;
        for (int i = 0; i < MAX_ENEMIES; i++) {
          if (enemy_ints[i][ENEMY_ACTIVE] && enemy_ints[i][ENEMY_HELPER]) {
            existing = i;
            break;
          }
        }
        if (existing >= 0) {
          enemy_ints[existing][ENEMY_ACTIVE] = 0;
          enemy_ints[existing][ENEMY_HELPER] = 0;
          player_stats[STAT_HELPER] = 0;
        } else {
          int slot = -1;
          for (int i = 0; i < MAX_ENEMIES; i++) {
            if (!enemy_ints[i][ENEMY_ACTIVE]) {
              slot = i;
              break;
            }
          }
          if (slot >= 0) {
            spawn_enemy(enemy_floats, enemy_ints, MAX_ENEMIES,
                        enemy_type_settings, ENEMY_TYPE_COUNT, ENEMY_MINION,
                        player_motion[PLAYER_POS_X],
                        player_motion[PLAYER_POS_Y], rng_state);
            int s = slot;
            if (!enemy_ints[s][ENEMY_ACTIVE]) {
              for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemy_ints[i][ENEMY_ACTIVE] &&
                    enemy_ints[i][ENEMY_KIND] == ENEMY_MINION &&
                    !enemy_ints[i][ENEMY_HELPER]) {
                  s = i;
                  break;
                }
              }
            }
            enemy_ints[s][ENEMY_HELPER] = 1;
            enemy_ints[s][ENEMY_HEALTH] = 9999;
            enemy_ints[s][ENEMY_MAX_HEALTH] = 9999;
            player_stats[STAT_HELPER] = 1;
          }
        }
      }
    }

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

    // Quick-Save (F5) & Quick-Load (F9) across 3 rotating slots
    if (game_info[GAME_MODE] == MODE_PLAYING && grid != nullptr) {
      bool save_down = Keyboard::isKeyPressed(Keyboard::F5);
      bool load_down = Keyboard::isKeyPressed(Keyboard::F9);
      if (save_down && !save_held) {
        save_game_state(save_slot, game_info[GAME_STAGE], game_info[GAME_SCORE],
                        game_info[GAME_LIVES], player_motion, player_stats,
                        grid, level_columns, level_rows, enemy_floats,
                        enemy_ints, MAX_ENEMIES);
        save_slot = (save_slot + 1) % 3;
      }
      if (load_down && !load_held) {
        int st = 0, sc = 0, lv = 0;
        if (load_game_state((save_slot + 2) % 3, st, sc, lv, player_motion,
                            player_stats, grid, level_columns, level_rows,
                            enemy_floats, enemy_ints, MAX_ENEMIES)) {
          game_info[GAME_STAGE] = st;
          game_info[GAME_SCORE] = sc;
          game_info[GAME_LIVES] = lv;
        }
      }
      save_held = save_down;
      load_held = load_down;
    }

    // Pause toggle via Escape
    bool pause_down = Keyboard::isKeyPressed(Keyboard::Escape);
    if (pause_down && !pause_was_down && game_info[GAME_MODE] == MODE_PLAYING) {
      game_info[GAME_PAUSED] ^= 1;
    }
    pause_was_down = pause_down;
    accumulator = game_info[GAME_PAUSED] ? 0.0f : (accumulator + elapsed);

    int guard = 0;
    while (accumulator >= FIXED_DT && guard < MAX_CATCHUP_STEPS) {
      accumulator -= FIXED_DT;
      guard++;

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
          game_info[GAME_LIVES] = INITIAL_LIVES;
          game_info[GAME_PAUSED] = 0;
          reset_kill_history(kill_tick_history, kill_history_next,
                             ENEMY_TYPE_COUNT, KILL_HISTORY_SIZE);

          bool loaded = prepare_stage(
              chosen, game_info, player_motion, player_stats, grid,
              level_columns, level_rows, tile_timer, tile_state, start_x,
              start_y, exit_col, exit_row, enemy_floats, enemy_ints,
              MAX_ENEMIES, shot_ints, MAX_SHOTS, effect_ints, MAX_EFFECTS,
              pickup_ints, MAX_PICKUPS, enemy_type_settings, ENEMY_TYPE_COUNT,
              TILE_SIZE, message_kind, rng_state);
          if (!loaded && chosen == STAGE_TUTORIAL) {
            prepare_stage(STAGE_LEVEL1, game_info, player_motion, player_stats,
                          grid, level_columns, level_rows, tile_timer,
                          tile_state, start_x, start_y, exit_col, exit_row,
                          enemy_floats, enemy_ints, MAX_ENEMIES, shot_ints,
                          MAX_SHOTS, effect_ints, MAX_EFFECTS, pickup_ints,
                          MAX_PICKUPS, enemy_type_settings, ENEMY_TYPE_COUNT,
                          TILE_SIZE, message_kind, rng_state);
          }
          reset_level_spawning(game_info[GAME_STAGE], stage_quota,
                               spawn_cooldown, spawn_cycle, spawn_surge,
                               ENEMY_TYPE_COUNT);
        }
        continue;
      }

      if (state == MODE_STAGE_INTRO) {
        if (--game_info[GAME_MODE_TIMER] <= 0) {
          state = MODE_PLAYING;
        }
        continue;
      }

      if (state == MODE_STAGE_CLEAR) {
        if (--game_info[GAME_MODE_TIMER] <= 0) {
          if (game_info[GAME_STAGE] + 1 < MAX_STAGES) {
            prepare_stage(game_info[GAME_STAGE] + 1, game_info, player_motion,
                          player_stats, grid, level_columns, level_rows,
                          tile_timer, tile_state, start_x, start_y, exit_col,
                          exit_row, enemy_floats, enemy_ints, MAX_ENEMIES,
                          shot_ints, MAX_SHOTS, effect_ints, MAX_EFFECTS,
                          pickup_ints, MAX_PICKUPS, enemy_type_settings,
                          ENEMY_TYPE_COUNT, TILE_SIZE, message_kind, rng_state);
            reset_level_spawning(game_info[GAME_STAGE], stage_quota,
                                 spawn_cooldown, spawn_cycle, spawn_surge,
                                 ENEMY_TYPE_COUNT);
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
          reset_level_spawning(game_info[GAME_STAGE], stage_quota,
                               spawn_cooldown, spawn_cycle, spawn_surge,
                               ENEMY_TYPE_COUNT);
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

      // Time Rewind (Backspace): pops recorded snapshots in reverse
      bool rewind_down = Keyboard::isKeyPressed(Keyboard::Backspace);
      if (rewind_down && !rewind_held && state == MODE_PLAYING &&
          game_info[GAME_REWIND_READY] > 0 &&
          game_info[GAME_REWIND_ACTIVE] == 0 && rewind_len > 0) {
        game_info[GAME_REWIND_READY] = 0;
        game_info[GAME_REWIND_ACTIVE] = 1;
        rewind_step = 0;
      }
      rewind_held = rewind_down;

      if (game_info[GAME_REWIND_ACTIVE]) {
        if (++rewind_step % REWIND_RATE == 0) {
          if (rewind_len > 0) {
            int slot = (rewind_next - 1 + REWIND_TICKS) % REWIND_TICKS;
            player_motion[PLAYER_POS_X] = rewind_ring[slot][0];
            player_motion[PLAYER_POS_Y] = rewind_ring[slot][1];
            player_motion[PLAYER_VEL_X] = rewind_ring[slot][2];
            player_motion[PLAYER_VEL_Y] = rewind_ring[slot][3];
            player_stats[STAT_HEALTH] = static_cast<int>(rewind_ring[slot][4]);
            game_info[GAME_SCORE] = static_cast<int>(rewind_ring[slot][5]);
            game_info[GAME_CAMERA_X] = static_cast<int>(rewind_ring[slot][6]);
            player_stats[STAT_INVULNERABLE_TICKS] =
                static_cast<int>(rewind_ring[slot][7]);
            rewind_next = slot;
            rewind_len--;
          } else {
            game_info[GAME_REWIND_ACTIVE] = 0;
          }
        }
        continue;
      }

      game_info[GAME_LEVEL_TICKS]++;
      game_info[GAME_ELECTRIC_TIMER]++;
      if (player_stats[STAT_INVULNERABLE_TICKS] > 0)
        player_stats[STAT_INVULNERABLE_TICKS]--;
      if (game_info[GAME_MESSAGE_TIMER] > 0)
        game_info[GAME_MESSAGE_TIMER]--;
      if (game_info[GAME_DAMAGE_FLASH] > 0)
        game_info[GAME_DAMAGE_FLASH]--;
      if (game_info[GAME_TIME_DILATION_TICKS] > 0)
        game_info[GAME_TIME_DILATION_TICKS]--;
      if (game_info[GAME_DAMAGE_REDUCTION_TICKS] > 0)
        game_info[GAME_DAMAGE_REDUCTION_TICKS]--;

      bool dilated = game_info[GAME_TIME_DILATION_TICKS] > 0;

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

      update_level_spawning(game_info[GAME_STAGE], stage_quota, spawn_cooldown,
                            spawn_cycle, spawn_surge, enemy_floats, enemy_ints,
                            MAX_ENEMIES, enemy_type_settings, ENEMY_TYPE_COUNT,
                            grid, level_columns, level_rows, TILE_SIZE,
                            rng_state);

      if (!dilated || (game_info[GAME_LEVEL_TICKS] % 2 == 0)) {
        update_enemies(enemy_floats, enemy_ints, MAX_ENEMIES,
                       enemy_type_settings, ENEMY_TYPE_COUNT, grid,
                       level_columns, level_rows, player_motion, player_stats,
                       shot_floats, shot_ints, MAX_SHOTS, game_info, TILE_SIZE,
                       audio_enabled, sfx_buffers, sfx_pool, MAX_SFX,
                       SFX_POOL_SIZE, sfx_cursor, rng_state);
      }

      update_shots(
          shot_floats, shot_ints, MAX_SHOTS, grid, level_columns, level_rows,
          player_motion, player_stats, enemy_floats, enemy_ints, MAX_ENEMIES,
          enemy_type_settings, ENEMY_TYPE_COUNT, effect_floats, effect_ints,
          MAX_EFFECTS, pickup_floats, pickup_ints, MAX_PICKUPS, game_info,
          kill_tick_history, kill_history_next, KILL_HISTORY_SIZE,
          TICKS_PER_SEC, TILE_SIZE, dilated, audio_enabled, sfx_buffers,
          sfx_pool, MAX_SFX, SFX_POOL_SIZE, sfx_cursor, rng_state);

      update_effects(effect_ints, MAX_EFFECTS);
      update_pickups(pickup_floats, pickup_ints, MAX_PICKUPS, player_motion,
                     player_stats, game_info, audio_enabled, sfx_buffers,
                     sfx_pool, MAX_SFX, SFX_POOL_SIZE, sfx_cursor);

      update_stage_tiles(grid, level_columns, level_rows, tile_timer,
                         tile_state, player_motion, player_stats, game_info,
                         TILE_SIZE, TICKS_PER_SEC, audio_enabled, sfx_buffers,
                         sfx_pool, MAX_SFX, SFX_POOL_SIZE, sfx_cursor);

      update_trap_tiles(grid, level_columns, level_rows, player_motion,
                        player_stats, enemy_floats, enemy_ints, MAX_ENEMIES,
                        enemy_type_settings, ENEMY_TYPE_COUNT, tile_state,
                        TILE_SIZE, rng_state);

      // Track excess overheal so it persists across death respawns
      int max_hp_now = player_stats[STAT_MAX_HEALTH] > 0
                           ? player_stats[STAT_MAX_HEALTH]
                           : 100;
      saved_overheal = max_int(0, player_stats[STAT_HEALTH] - max_hp_now);

      if (player_stats[STAT_HEALTH] <= 0 && state == MODE_PLAYING) {
        player_stats[STAT_HEALTH] = 0;
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE,
                 sfx_cursor, SFX_DEATH, VOL_DEATH);
        game_info[GAME_DEATHS]++;
        game_info[GAME_SCORE] = death_penalty(game_info[GAME_SCORE]);

        if (game_info[GAME_LIVES] > 0) {
          game_info[GAME_LIVES]--;
          player_stats[STAT_HEALTH] = max_hp_now + saved_overheal;
          player_stats[STAT_INVULNERABLE_TICKS] = RETRY_INVULN_TICKS;
          player_stats[STAT_ON_VINE] = 0;
          player_stats[STAT_ON_LADDER] = 0;
          player_motion[PLAYER_POS_X] = start_x;
          player_motion[PLAYER_POS_Y] = start_y;
          player_motion[PLAYER_VEL_X] = 0.0f;
          player_motion[PLAYER_VEL_Y] = 0.0f;
          game_info[GAME_CAMERA_X] = 0;
        } else {
          state = MODE_GAME_OVER;
        }
      }

      // Record state snapshot into rewind ring buffer
      rewind_ring[rewind_next][0] = player_motion[PLAYER_POS_X];
      rewind_ring[rewind_next][1] = player_motion[PLAYER_POS_Y];
      rewind_ring[rewind_next][2] = player_motion[PLAYER_VEL_X];
      rewind_ring[rewind_next][3] = player_motion[PLAYER_VEL_Y];
      rewind_ring[rewind_next][4] =
          static_cast<float>(player_stats[STAT_HEALTH]);
      rewind_ring[rewind_next][5] = static_cast<float>(game_info[GAME_SCORE]);
      rewind_ring[rewind_next][6] =
          static_cast<float>(game_info[GAME_CAMERA_X]);
      rewind_ring[rewind_next][7] =
          static_cast<float>(player_stats[STAT_INVULNERABLE_TICKS]);
      rewind_next = (rewind_next + 1) % REWIND_TICKS;
      if (rewind_len < REWIND_TICKS)
        rewind_len++;

      if (state == MODE_GAME_OVER || state == MODE_VICTORY) {
        if (!leaderboard_added) {
          add_leaderboard_entry("HART", game_info[GAME_SCORE]);
          leaderboard_added = true;
        }
      } else {
        leaderboard_added = false;
      }

      if (state == MODE_GAME_OVER) {
        for (int i = 0; i < MAX_SHOTS; i++)
          shot_ints[i][SHOT_ACTIVE] = 0;
        player_stats[STAT_ON_VINE] = 0;
        player_stats[STAT_ON_LADDER] = 0;
        continue;
      }

      // Periodic health drop near current camera screen
      float world_w_f = static_cast<float>(level_columns * TILE_SIZE);
      if (++game_info[GAME_HEALTH_TIMER] >= HEALTH_SPAWN_INTERVAL) {
        game_info[GAME_HEALTH_TIMER] = 0;
        float hx = clamp_float(
            static_cast<float>(game_info[GAME_CAMERA_X] +
                               random_int(rng_state, HEALTH_SPAWN_MIN_X,
                                          SCREEN_W - HEALTH_SPAWN_RIGHT_GAP)),
            PICKUP_EDGE_LEFT, world_w_f - PICKUP_EDGE_RIGHT);
        spawn_pickup(pickup_floats, pickup_ints, MAX_PICKUPS,
                     PICKUP_KIND_HEALTH, hx, player_motion[PLAYER_POS_Y],
                     HEALTH_LIFETIME);
      }

      // Screen-paged camera locking
      float player_center_x =
          player_motion[PLAYER_POS_X] +
          static_cast<float>(player_stats[STAT_WIDTH]) * 0.5f;
      int screen_page =
          max_int(0, static_cast<int>(player_center_x) / SCREEN_W);
      int max_cam = max_int(0, level_columns * TILE_SIZE - SCREEN_W);
      game_info[GAME_CAMERA_X] = clamp_int(screen_page * SCREEN_W, 0, max_cam);

      // Exit portal check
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
      for (int row = top_row; row <= bottom_row && !found_exit; row++) {
        for (int col = left_col; col <= right_col; col++) {
          if (grid[row][col] == TILE_EXIT) {
            found_exit = true;
            break;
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
        if (game_info[GAME_DAMAGED] == 0) {
          game_info[GAME_SCORE] += NO_DAMAGE_BONUS;
        }
        state = MODE_STAGE_CLEAR;
        game_info[GAME_MODE_TIMER] = STAGE_CLEAR_TICKS;
        message_kind = MESSAGE_LEVEL_CLEAR;
        game_info[GAME_MESSAGE_TIMER] = MESSAGE_CLEAR_TICKS;
      }
    }

    update_music(game_info[GAME_MODE] == MODE_MENU, menu_music, menu_music_ok,
                 level_music, level_music_ok);

    window.clear(Color::Black);

    if (game_info[GAME_MODE] == MODE_MENU || grid == nullptr) {
      draw_menu_screen(window, sprite, textures, MAX_TEXTURES, ui_text,
                       font_ready, SCREEN_W, SCREEN_H);
    } else {
      draw_background(window, sprite, textures, MAX_TEXTURES,
                      game_info[GAME_STAGE], SCREEN_W, SCREEN_H);
      draw_tiles(window, sprite, textures, MAX_TEXTURES, grid, level_columns,
                 level_rows, game_info[GAME_CAMERA_X],
                 game_info[GAME_ELECTRIC_TIMER], game_info[GAME_STAGE],
                 TILE_SIZE, SCREEN_W);
      draw_world_entities(
          window, sprite, textures, MAX_TEXTURES, enemy_floats, enemy_ints,
          MAX_ENEMIES, shot_floats, shot_ints, MAX_SHOTS, effect_floats,
          effect_ints, MAX_EFFECTS, pickup_floats, pickup_ints, MAX_PICKUPS,
          player_motion, player_stats, game_info[GAME_CAMERA_X],
          game_info[GAME_LEVEL_TICKS], enemy_tex_slot, enemy_sheet_group,
          pickup_tex_slot, asset_cell_w, asset_cell_h, asset_sheet_cols,
          asset_anim_row, asset_anim_frames);
      draw_hud_and_overlays(window, ui_text, font_ready, game_info,
                            player_stats, message_kind, SCREEN_W, SCREEN_H,
                            TICKS_PER_SEC);
    }

    window.display();
  }

  free_level(grid, level_columns, level_rows, tile_timer, tile_state);
  return 0;
}

// ===========================================================================
// 1. Utilities, Randomness, Audio & Text
// ===========================================================================

float clamp_float(float value, float low, float high) {
  if (high < low || value < low)
    return low;
  return value > high ? high : value;
}

int clamp_int(int value, int low, int high) {
  if (high < low || value < low)
    return low;
  return value > high ? high : value;
}

int max_int(int a, int b) { return a > b ? a : b; }
float min_float(float a, float b) { return a < b ? a : b; }
float max_float(float a, float b) { return a > b ? a : b; }

bool boxes_overlap(float ax, float ay, float aw, float ah, float bx, float by,
                   float bw, float bh) {
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

unsigned int next_random(unsigned int &rng_state) {
  rng_state = rng_state * 1664525u + 1013904223u;
  return rng_state;
}

int random_int(unsigned int &rng_state, int low, int high) {
  if (high <= low)
    return low;
  unsigned int span = static_cast<unsigned int>(high - low + 1);
  return low + static_cast<int>((next_random(rng_state) >> 8) % span);
}

void play_sfx(bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor, int id,
              float vol) {
  if (!audio_enabled || id < 0 || id >= sfx_count)
    return;
  sfx_pool[sfx_cursor].setBuffer(sfx_buffers[id]);
  sfx_pool[sfx_cursor].setVolume(vol);
  sfx_pool[sfx_cursor].play();
  sfx_cursor = (sfx_cursor + 1) % pool_size;
}

void draw_text(RenderWindow &window, Text &ui_text, bool font_ready,
               const char *str, float x, float y, unsigned int char_size,
               Color color) {
  if (!font_ready || str == nullptr)
    return;
  ui_text.setString(str);
  ui_text.setCharacterSize(char_size);
  ui_text.setFillColor(color);
  ui_text.setPosition(x, y);
  window.draw(ui_text);
}

void draw_text_center(RenderWindow &window, Text &ui_text, bool font_ready,
                      const char *str, int char_count, float y,
                      unsigned int char_size, Color color, int screen_w) {
  float text_width = static_cast<float>(char_count * char_size);
  float sw = static_cast<float>(screen_w);
  float centered_x = clamp_float((sw - text_width) * 0.5f, 0.0f,
                                 max_float(0.0f, sw - text_width));
  draw_text(window, ui_text, font_ready, str, centered_x, y, char_size, color);
}

float draw_number(RenderWindow &window, Text &ui_text, bool font_ready,
                  int value, float x, float y, unsigned int char_size,
                  Color color) {
  const char *digits[10] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
  if (value < 0)
    value = 0;

  int divisor = 1;
  while (value / divisor >= 10)
    divisor *= 10;

  float pen_x = x;
  float advance = static_cast<float>(char_size);
  while (divisor > 0) {
    draw_text(window, ui_text, font_ready, digits[(value / divisor) % 10],
              pen_x, y, char_size, color);
    pen_x += advance;
    divisor /= 10;
  }
  return pen_x;
}

// ===========================================================================
// 2. Tile Grid, Level Loading & Cleanup
// ===========================================================================

char tile_at(char **grid, int level_columns, int level_rows, int row, int col) {
  if (grid == nullptr || row < 0 || row >= level_rows || col < 0 ||
      col >= level_columns) {
    return '.';
  }
  return grid[row][col];
}

bool is_crumbling_tile(char c) { return c == 'c' || c == 'C'; }
bool is_vine_tile(char c) { return c == 'v' || c == 'V'; }

bool is_floor_support(char c) {
  return c == '#' || c == '=' || c == '>' || c == '<' || is_crumbling_tile(c);
}

bool is_electric_on(int electric_timer) {
  return (electric_timer / 60) % 5 < 3;
}

bool tile_solid(char **grid, int level_columns, int level_rows, int row,
                int col, int electric_timer) {
  if (col < 0 || col >= level_columns)
    return true;
  if (row < 0 || row >= level_rows)
    return false;

  char c = grid[row][col];
  if (c == '#' || is_crumbling_tile(c) || c == '>' || c == '<' || c == 'T')
    return true;
  if (c == 'Z')
    return is_electric_on(electric_timer);
  return false;
}

bool is_floor_tile(char **grid, int level_columns, int level_rows, int row,
                   int col, int electric_timer) {
  return tile_solid(grid, level_columns, level_rows, row, col,
                    electric_timer) ||
         tile_at(grid, level_columns, level_rows, row, col) == '=';
}

bool box_solid(char **grid, int level_columns, int level_rows, float x, float y,
               float w, float h, int electric_timer, int tile_size) {
  const float EPS = 0.01f;
  float ts = static_cast<float>(tile_size);
  int left = static_cast<int>(floor(x / ts));
  int right = static_cast<int>(floor((x + w - EPS) / ts));
  int top = static_cast<int>(floor(y / ts));
  int bottom = static_cast<int>(floor((y + h - EPS) / ts));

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

void free_level(char **&grid, int &level_columns, int &level_rows,
                int *&tile_timer, int *&tile_state) {
  delete[] tile_state;
  tile_state = nullptr;
  delete[] tile_timer;
  tile_timer = nullptr;

  if (grid != nullptr) {
    for (int i = 0; i < level_rows; i++)
      delete[] grid[i];
    delete[] grid;
    grid = nullptr;
  }
  level_columns = 0;
  level_rows = 0;
}

const char *level_path_for(int stage) {
  const char *paths[5] = {"levels/tutorial.txt", "levels/level1.txt",
                          "levels/level2.txt", "levels/level3.txt",
                          "levels/levelx.txt"};
  return paths[clamp_int(stage, 0, 4)];
}

bool open_level_file(ifstream &file, int stage) {
  const char *path = level_path_for(stage);
  file.clear();
  file.open(path);
  if (!file.is_open()) {
    cout << "Error: could not open level file: " << path << "\n";
    return false;
  }
  return true;
}

bool measure_level(int stage, int &rows, int &columns) {
  ifstream file;
  if (!open_level_file(file, stage))
    return false;

  rows = 0;
  columns = 0;
  int line_len = 0;
  char ch = '\0';
  while (file.get(ch)) {
    if (ch == '\n') {
      rows++;
      columns = max_int(columns, line_len);
      line_len = 0;
    } else if (ch != '\r') {
      line_len++;
    }
  }
  if (line_len > 0) {
    rows++;
    columns = max_int(columns, line_len);
  }
  return rows > 0 && columns > 0;
}

char **load_level(int stage, int &level_columns, int &level_rows,
                  float &start_x, float &start_y, int &exit_col, int &exit_row,
                  int *&tile_timer, int *&tile_state, int tile_size,
                  int player_stand_h) {
  int rows = 0, columns = 0;
  if (!measure_level(stage, rows, columns))
    return nullptr;

  ifstream file;
  if (!open_level_file(file, stage))
    return nullptr;

  char **grid = new char *[rows];
  for (int i = 0; i < rows; i++) {
    grid[i] = new char[columns];
    for (int j = 0; j < columns; j++)
      grid[i][j] = '.';
  }

  start_x = static_cast<float>(tile_size);
  start_y = static_cast<float>((rows - 1) * tile_size - player_stand_h);
  exit_col = -1;
  exit_row = -1;

  int row = 0, col = 0;
  char ch = '\0';
  while (row < rows && file.get(ch)) {
    if (ch == '\n') {
      row++;
      col = 0;
    } else if (ch != '\r') {
      if (col < columns) {
        grid[row][col] = ch;
        if (ch == 'P') {
          start_x = static_cast<float>(col * tile_size);
          start_y = static_cast<float>((row + 1) * tile_size - player_stand_h);
          grid[row][col] = '.';
        } else if (ch == 'X') {
          exit_col = col;
          exit_row = row;
        }
      }
      col++;
    }
  }

  if (exit_col < 0 && columns >= 2 && rows >= 2) {
    int fb_col = columns - 2;
    int fb_row = rows - 2;
    for (int r = rows - 1; r >= 1; r--) {
      if (is_floor_support(grid[r][fb_col]) && grid[r - 1][fb_col] == '.') {
        fb_row = r - 1;
        break;
      }
    }
    grid[fb_row][fb_col] = 'X';
    exit_col = fb_col;
    exit_row = fb_row;
  }

  level_columns = columns;
  level_rows = rows;
  tile_timer = new int[rows * columns]();
  tile_state = new int[rows * columns]();
  return grid;
}

// ===========================================================================
// 3. Spawning & Scoring
// ===========================================================================

void spawn_enemy(float enemy_floats[][7], int enemy_ints[][10], int max_enemies,
                 const float enemy_type_settings[][14], int enemy_type_count,
                 int type, float x, float y, unsigned int &rng_state) {
  if (type < 0 || type >= enemy_type_count)
    return;

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][0]) {
      enemy_ints[i][0] = 1;
      enemy_ints[i][1] = type;
      enemy_floats[i][0] = x;
      enemy_floats[i][1] = y;
      enemy_floats[i][2] = 0.0f;
      enemy_floats[i][3] = 0.0f;
      enemy_floats[i][4] = enemy_type_settings[type][0];
      enemy_floats[i][5] = enemy_type_settings[type][1];
      enemy_floats[i][6] = y + enemy_floats[i][5];
      enemy_ints[i][2] = static_cast<int>(enemy_type_settings[type][2]);
      enemy_ints[i][3] = enemy_ints[i][2];
      enemy_ints[i][4] = (random_int(rng_state, 0, 1) == 0) ? -1 : 1;
      enemy_ints[i][5] = 0;
      enemy_ints[i][6] = random_int(rng_state, 20, 80);
      enemy_ints[i][7] = 0;
      enemy_ints[i][8] = 0;
      enemy_ints[i][9] = 0;
      return;
    }
  }
}

int parse_enemy_token(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  switch (c) {
  case 'e':
  case 'E':
    return 0;
  case 'j':
  case 'J':
    return 1;
  case 'i':
  case 'I':
    return 2;
  case 'l':
  case 'L':
    return 3;
  case 's':
  case 'S':
  case 'g':
  case 'G':
    return 4;
  case 'B':
    return 5;
  case 'f':
    return 6;
  case 'b':
  case 'x':
    return 7;
  case 'k':
  case 'K':
    return 8;
  case 'r':
  case 'R':
    return 9;
  case 'q':
  case 'Q':
    return 10;
  case 'o':
  case 'O':
  case 'w':
  case 'W':
    return 11;
  default:
    return -1;
  }
}

void spawn_map_enemies(char **grid, int level_columns, int level_rows,
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int tile_size,
                       unsigned int &rng_state) {
  float ts = static_cast<float>(tile_size);
  for (int row = 0; row < level_rows; row++) {
    for (int col = 0; col < level_columns; col++) {
      int type = parse_enemy_token(grid[row][col]);
      if (type >= 0) {
        float x = static_cast<float>(col) * ts;
        float y =
            static_cast<float>(row + 1) * ts - enemy_type_settings[type][1];
        spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                    enemy_type_count, type, x, y, rng_state);
        grid[row][col] = '.';
      }
    }
  }
}

void reset_level_spawning(int stage, int quota[], int &spawn_cooldown,
                          int &spawn_cycle, int &spawn_surge,
                          int enemy_type_count) {
  spawn_cooldown = 0;
  spawn_cycle = 0;
  spawn_surge = 1;
  fill_stage_quota(stage, quota, enemy_type_count);
}

void fill_stage_quota(int stage, int quota[], int enemy_type_count) {
  for (int i = 0; i < enemy_type_count; i++)
    quota[i] = 0;

  int s = clamp_int(stage, 0, 4);
  if (s == 0) {
    quota[0] = 3;
    quota[1] = 2;
    quota[4] = 1;
  } else if (s == 1) {
    quota[0] = 4;
    quota[1] = 5;
    quota[2] = 6;
  } else if (s == 2) {
    quota[3] = 10;
    quota[4] = 4;
    quota[5] = 8;
  } else if (s == 3) {
    quota[6] = 10;
    quota[5] = 8;
    quota[3] = 10;
    quota[2] = 7;
    quota[1] = 5;
  } else if (s == 4) {
    quota[7] = 2;
    quota[8] = 3;
    quota[9] = 3;
    quota[11] = 4;
    quota[10] = 2;
  }
}

void update_level_spawning(int stage, int quota[], int &spawn_cooldown,
                           int &spawn_cycle, int &spawn_surge,
                           float enemy_floats[][7], int enemy_ints[][10],
                           int max_enemies,
                           const float enemy_type_settings[][14],
                           int enemy_type_count, char **grid, int level_columns,
                           int level_rows, int tile_size,
                           unsigned int &rng_state) {
  int remaining = 0;
  for (int t = 0; t < enemy_type_count; t++)
    remaining += quota[t];

  if (remaining == 0) {
    if (stage != 4)
      return;
    spawn_cycle++;
    if (spawn_cycle % 3 == 0 && spawn_surge < 8)
      spawn_surge *= 2;
    fill_stage_quota(stage, quota, enemy_type_count);
    for (int t = 0; t < enemy_type_count; t++) {
      quota[t] *= spawn_surge;
      remaining += quota[t];
    }
    if (remaining == 0)
      return;
  }

  if (spawn_cooldown > 0) {
    spawn_cooldown--;
    return;
  }

  int pick = random_int(rng_state, 0, remaining - 1);
  int type = 0;
  for (int t = 0; t < enemy_type_count; t++) {
    if (pick < quota[t]) {
      type = t;
      break;
    }
    pick -= quota[t];
  }

  int spawn_col = -1, spawn_row = -1;
  int max_col = level_columns - 2;
  for (int attempt = 0; attempt < 24 && spawn_col < 0; attempt++) {
    int col = random_int(rng_state, 2, max_col);
    for (int row = 1; row < level_rows - 1; row++) {
      if (is_floor_support(
              tile_at(grid, level_columns, level_rows, row + 1, col)) &&
          tile_at(grid, level_columns, level_rows, row, col) == '.') {
        spawn_col = col;
        spawn_row = row;
        break;
      }
    }
  }

  if (spawn_col >= 0) {
    float ts = static_cast<float>(tile_size);
    float x = static_cast<float>(spawn_col) * ts;
    float y =
        static_cast<float>(spawn_row + 1) * ts - enemy_type_settings[type][1];
    spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                enemy_type_count, type, x, y, rng_state);
    quota[type]--;
  }
  spawn_cooldown = 90;
}

void record_kill(int type, int level_ticks, int kill_tick_history[][32],
                 int kill_history_next[], int enemy_type_count,
                 int history_size) {
  if (type < 0 || type >= enemy_type_count)
    return;
  kill_tick_history[type][kill_history_next[type] % history_size] = level_ticks;
  kill_history_next[type]++;
}

int recent_kills_all(int level_ticks, int window,
                     const int kill_tick_history[][32], int enemy_type_count,
                     int history_size) {
  int total = 0;
  for (int t = 0; t < enemy_type_count; t++) {
    for (int i = 0; i < history_size; i++) {
      if (kill_tick_history[t][i] >= level_ticks - window)
        total++;
    }
  }
  return total;
}

int award_kill(int type, int base_points, int level_ticks,
               int kill_tick_history[][32], int kill_history_next[],
               int enemy_type_count, int history_size, int ticks_per_sec,
               bool mid_air) {
  record_kill(type, level_ticks, kill_tick_history, kill_history_next,
              enemy_type_count, history_size);
  int points = base_points;
  int streak = recent_kills_all(level_ticks, ticks_per_sec, kill_tick_history,
                                enemy_type_count, history_size);
  if (streak == 2)
    points += 200;
  else if (streak >= 3)
    points += 500;
  if (mid_air)
    points += 350;
  return points;
}

int death_penalty(int score) { return max_int(0, score - 200); }

// ===========================================================================
// 4. Player Physics, Vines & Health
// ===========================================================================

void move_player_x(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount) {
  if (amount == 0.0f)
    return;

  float ts = static_cast<float>(tile_size);
  float w = static_cast<float>(player_stats[0]);
  float h = static_cast<float>(player_stats[1]);

  player_motion[0] += amount;
  if (box_solid(grid, level_columns, level_rows, player_motion[0],
                player_motion[1], w, h, electric_timer, tile_size)) {
    if (amount > 0.0f) {
      int col = static_cast<int>((player_motion[0] + w) / ts);
      player_motion[0] = static_cast<float>(col * tile_size) - w - 0.01f;
    } else {
      int col = static_cast<int>(player_motion[0] / ts);
      player_motion[0] = static_cast<float>((col + 1) * tile_size) + 0.01f;
    }
  }
  player_motion[0] = clamp_float(
      player_motion[0], 0.0f,
      static_cast<float>(level_columns * tile_size - player_stats[0]));
}

void move_player_y(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount, bool drop_through) {
  float ts = static_cast<float>(tile_size);
  float w = static_cast<float>(player_stats[0]);
  float h = static_cast<float>(player_stats[1]);

  float old_bottom = player_motion[1] + h;
  player_motion[1] += amount;
  bool landed = false;

  if (box_solid(grid, level_columns, level_rows, player_motion[0],
                player_motion[1], w, h, electric_timer, tile_size)) {
    if (amount > 0.0f) {
      int row = static_cast<int>((player_motion[1] + h) / ts);
      player_motion[1] = static_cast<float>(row * tile_size) - h - 0.01f;
      landed = true;
    } else if (amount < 0.0f) {
      int row = static_cast<int>(player_motion[1] / ts);
      player_motion[1] = static_cast<float>((row + 1) * tile_size) + 0.01f;
    }
    player_motion[3] = 0.0f;
  } else if (amount > 0.0f && !drop_through) {
    int row = static_cast<int>((player_motion[1] + h) / ts);
    int left = static_cast<int>((player_motion[0] + 2.0f) / ts);
    int right = static_cast<int>((player_motion[0] + w - 2.0f) / ts);
    for (int col = left; col <= right; col++) {
      if (tile_at(grid, level_columns, level_rows, row, col) == '=' &&
          old_bottom <= static_cast<float>(row * tile_size) + 0.01f) {
        player_motion[1] = static_cast<float>(row * tile_size) - h - 0.01f;
        player_motion[3] = 0.0f;
        landed = true;
        break;
      }
    }
  }

  player_stats[4] = landed ? 1 : 0;
  int ground_row = static_cast<int>((player_motion[1] + h + 2.0f) / ts);
  int ground_col =
      clamp_int(static_cast<int>((player_motion[0] + w * 0.5f) / ts), 0,
                level_columns - 1);
  player_stats[3] =
      tile_at(grid, level_columns, level_rows, ground_row, ground_col);
}

void detach_vine(float player_motion[8], int player_stats[28], bool left,
                 bool right, bool jump_away, bool jump_pressed,
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor) {
  float vine_len =
      player_stats[20] > 0 ? static_cast<float>(player_stats[20]) : 210.0f;
  player_stats[7] = 0;

  if (!jump_away) {
    player_motion[2] = 0.0f;
    player_motion[3] = 0.0f;
    return;
  }

  player_motion[2] = cos(player_motion[6]) * vine_len * player_motion[7] +
                     (right ? 3.5f : 0.0f) - (left ? 3.5f : 0.0f);
  player_motion[3] = jump_pressed ? -20.0f : -14.0f;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, 0, 70.0f);
}

void update_vine(float player_motion[8], int player_stats[28], char **grid,
                 int level_columns, int level_rows, int electric_timer,
                 int tile_size, bool left, bool right, bool down,
                 bool jump_pressed, bool audio_enabled,
                 SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                 int pool_size, int &sfx_cursor) {
  float ts = static_cast<float>(tile_size);
  float vine_len =
      player_stats[20] > 0 ? static_cast<float>(player_stats[20]) : 210.0f;
  int anchor_row = static_cast<int>(player_motion[5] / ts);

  if (player_stats[19] < 0 || player_stats[19] >= level_columns ||
      !is_vine_tile(tile_at(grid, level_columns, level_rows, anchor_row,
                            player_stats[19]))) {
    player_stats[7] = 0;
    return;
  }

  player_motion[7] += (right ? 0.003f : 0.0f) - (left ? 0.003f : 0.0f) -
                      sin(player_motion[6]) * 0.0018f;
  player_motion[7] = clamp_float(player_motion[7] * 0.995f, -0.08f, 0.08f);
  float next_angle =
      clamp_float(player_motion[6] + player_motion[7], -1.2f, 1.2f);

  float next_x = clamp_float(
      player_motion[4] + sin(next_angle) * vine_len -
          static_cast<float>(player_stats[0]) * 0.5f,
      0.0f, static_cast<float>(level_columns * tile_size - player_stats[0]));
  float next_y =
      clamp_float(player_motion[5] + cos(next_angle) * vine_len, 0.0f,
                  static_cast<float>(level_rows * tile_size - player_stats[1]));

  if (!box_solid(grid, level_columns, level_rows, next_x, next_y,
                 static_cast<float>(player_stats[0]),
                 static_cast<float>(player_stats[1]), electric_timer,
                 tile_size)) {
    player_motion[6] = next_angle;
    player_motion[0] = next_x;
    player_motion[1] = next_y;
  } else {
    player_motion[7] = -player_motion[7] * 0.5f;
  }

  player_stats[4] = 0;
  player_motion[2] = 0.0f;
  player_motion[3] = 0.0f;
  if (right)
    player_stats[2] = 1;
  if (left)
    player_stats[2] = -1;

  if (jump_pressed || down) {
    detach_vine(player_motion, player_stats, left, right, jump_pressed,
                jump_pressed, audio_enabled, sfx_buffers, sfx_pool, sfx_count,
                pool_size, sfx_cursor);
  }
}

int player_center_col(const float player_motion[8], const int player_stats[28],
                      int level_columns, float tile_size_f) {
  return clamp_int(
      static_cast<int>(
          (player_motion[0] + static_cast<float>(player_stats[0]) * 0.5f) /
          tile_size_f),
      0, level_columns - 1);
}

int player_center_row(const float player_motion[8], const int player_stats[28],
                      int level_rows, float tile_size_f) {
  return clamp_int(
      static_cast<int>(
          (player_motion[1] + static_cast<float>(player_stats[1]) * 0.5f) /
          tile_size_f),
      0, level_rows - 1);
}

void grab_vine(float player_motion[8], int player_stats[28], char **grid,
               int level_columns, int level_rows, int electric_timer,
               int tile_size, bool up) {
  if (!up || player_stats[7])
    return;

  float ts = static_cast<float>(tile_size);
  int col = player_center_col(player_motion, player_stats, level_columns, ts);
  int row = player_center_row(player_motion, player_stats, level_rows, ts);

  bool found = false;
  int top_row = row, bottom_row = row;
  for (int r = row; r >= 0; r--) {
    if (is_vine_tile(tile_at(grid, level_columns, level_rows, r, col))) {
      found = true;
      top_row = r;
    } else if (found) {
      break;
    }
  }
  if (!found)
    return;

  for (int r = row + 1; r < level_rows; r++) {
    if (is_vine_tile(tile_at(grid, level_columns, level_rows, r, col)))
      bottom_row = r;
    else
      break;
  }

  float vine_len =
      static_cast<float>(max_int(3, bottom_row - top_row) * tile_size);
  float anchor_x = static_cast<float>(col * tile_size + tile_size / 2);
  float anchor_y = static_cast<float>(top_row * tile_size);
  float target_x = anchor_x - static_cast<float>(player_stats[0]) * 0.5f;
  float target_y = anchor_y + vine_len;

  if (box_solid(grid, level_columns, level_rows, target_x, target_y,
                static_cast<float>(player_stats[0]),
                static_cast<float>(player_stats[1]), electric_timer,
                tile_size)) {
    return;
  }

  player_stats[7] = 1;
  player_stats[19] = col;
  player_stats[20] = static_cast<int>(vine_len);
  player_motion[4] = anchor_x;
  player_motion[5] = anchor_y;
  player_motion[6] = 0.0f;
  player_motion[7] = 0.0f;
  player_motion[0] = target_x;
  player_motion[1] = target_y;
  player_motion[2] = 0.0f;
  player_motion[3] = 0.0f;
}

void update_player(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, bool left, bool right, bool up, bool down,
                   bool jump_pressed, bool audio_enabled,
                   SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                   int pool_size, int &sfx_cursor) {
  if (player_stats[7]) {
    update_vine(player_motion, player_stats, grid, level_columns, level_rows,
                electric_timer, tile_size, left, right, down, jump_pressed,
                audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                sfx_cursor);
    return;
  }

  float ts = static_cast<float>(tile_size);
  int center_col =
      player_center_col(player_motion, player_stats, level_columns, ts);
  int center_row =
      player_center_row(player_motion, player_stats, level_rows, ts);
  int lower_row = clamp_int(
      static_cast<int>(
          (player_motion[1] + static_cast<float>(player_stats[1]) - 4.0f) / ts),
      0, level_rows - 1);

  char middle =
      tile_at(grid, level_columns, level_rows, center_row, center_col);
  char lower_tile =
      tile_at(grid, level_columns, level_rows, lower_row, center_col);
  bool in_water = (middle == 'F' || lower_tile == 'F');

  float feet = player_motion[1] + static_cast<float>(player_stats[1]);
  bool want_crouch = down && (player_stats[4] != 0) && !in_water;

  if (want_crouch && !player_stats[5]) {
    player_stats[5] = 1;
    player_stats[1] = 56;
    player_motion[1] = feet - 56.0f;
  } else if (!want_crouch && player_stats[5] && player_stats[18] <= 120) {
    float stand_y = feet - 96.0f;
    if (!box_solid(grid, level_columns, level_rows, player_motion[0], stand_y,
                   static_cast<float>(player_stats[0]), 96.0f, electric_timer,
                   tile_size)) {
      player_stats[5] = 0;
      player_stats[1] = 96;
      player_motion[1] = stand_y;
    }
  }

  grab_vine(player_motion, player_stats, grid, level_columns, level_rows,
            electric_timer, tile_size, up);
  if (player_stats[7])
    return;

  bool ladder_here = (middle == 'H' || lower_tile == 'H');
  if (!ladder_here)
    player_stats[6] = 0;
  else if (up || down)
    player_stats[6] = 1;

  float speed = (player_stats[5] ? 6.5f : 5.5f) * (in_water ? 0.72f : 1.0f);
  player_motion[2] = 0.0f;
  if (left) {
    player_motion[2] = -speed;
    player_stats[2] = -1;
  }
  if (right) {
    player_motion[2] = speed;
    player_stats[2] = 1;
  }

  bool drop_through = false;
  if (player_stats[6]) {
    player_motion[3] = up ? -5.0f : (down ? 5.0f : 0.0f);
    player_stats[4] = 0;
  } else if (in_water) {
    if (jump_pressed || up) {
      player_motion[3] = -11.0f;
      player_stats[4] = 0;
      if (jump_pressed)
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                 sfx_cursor, 0, 60.0f);
    } else if (down) {
      player_motion[3] = min_float(player_motion[3] + 0.8f, 9.0f);
      drop_through = true;
    } else {
      player_motion[3] = min_float(player_motion[3] + 0.35f, 6.0f);
    }
  } else {
    if (down && jump_pressed && player_stats[4] && player_stats[3] == '=') {
      drop_through = true;
      player_stats[4] = 0;
      player_motion[3] = 2.0f;
    } else if (jump_pressed && player_stats[4]) {
      player_motion[3] = -20.0f;
      player_stats[4] = 0;
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, 0, 70.0f);
    } else if (jump_pressed && !player_stats[4] && player_stats[21] > 0 &&
               player_stats[22] > 0) {
      player_motion[3] = -20.0f;
      player_stats[22]--;
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, 0, 70.0f);
    }
    if (player_stats[23] <= 0) {
      player_motion[3] = min_float(player_motion[3] + 1.0f, 20.0f);
    }
  }

  move_player_x(player_motion, player_stats, grid, level_columns, level_rows,
                electric_timer, tile_size, player_motion[2]);
  move_player_y(player_motion, player_stats, grid, level_columns, level_rows,
                electric_timer, tile_size, player_motion[3], drop_through);

  center_col =
      player_center_col(player_motion, player_stats, level_columns, ts);
  center_row = player_center_row(player_motion, player_stats, level_rows, ts);
  middle = tile_at(grid, level_columns, level_rows, center_row, center_col);

  float push = 0.0f;
  if (player_stats[4] && player_stats[3] == '>')
    push = 1.6f;
  else if (player_stats[4] && player_stats[3] == '<')
    push = -1.6f;
  if (middle == '}')
    push += 1.2f;
  else if (middle == '{')
    push -= 1.2f;

  if (push != 0.0f) {
    float old_x = player_motion[0];
    player_motion[0] += push;
    if (box_solid(grid, level_columns, level_rows, player_motion[0],
                  player_motion[1], static_cast<float>(player_stats[0]),
                  static_cast<float>(player_stats[1]), electric_timer,
                  tile_size)) {
      player_motion[0] = old_x;
    }
    player_motion[0] = clamp_float(
        player_motion[0], 0.0f,
        static_cast<float>(level_columns * tile_size - player_stats[0]));
  }

  if (middle == 'W' && player_stats[4] && fabs(player_motion[2]) < 0.1f) {
    player_stats[18]++;
  } else {
    player_stats[18] = 0;
  }

  if (player_stats[18] > 120 && !player_stats[5]) {
    float old_feet = player_motion[1] + static_cast<float>(player_stats[1]);
    player_stats[5] = 1;
    player_stats[1] = 56;
    player_motion[1] = old_feet - 56.0f;
  }

  if (player_motion[1] > static_cast<float>(level_rows * tile_size) + 120.0f) {
    player_stats[8] = 0;
  }

  if (player_stats[4] || player_stats[6]) {
    player_stats[22] = player_stats[21] > 0 ? 1 : 0;
  }
}

bool hurt_player(int player_stats[28], int amount, int game_info[],
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor, int sfx_id) {
  if (player_stats[10] > 0 || player_stats[24] > 0 || game_info[0] != 2)
    return false;

  int applied = game_info[14] > 0 ? max_int(1, amount / 4) : max_int(1, amount);
  player_stats[8] -= applied;
  player_stats[10] = 60;
  game_info[11] = 8;
  game_info[5] = 1;

  if (player_stats[8] <= 0) {
    player_stats[8] = 0;
    play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor, 7, 90.0f);
    return true;
  }
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, sfx_id, 85.0f);
  return false;
}

// ===========================================================================
// 5. Effects, Pickups & Enemy Damage
// ===========================================================================

void spawn_effect(float effect_floats[][2], int effect_ints[][4],
                  int max_effects, int kind, float x, float y, int life) {
  for (int i = 0; i < max_effects; i++) {
    if (!effect_ints[i][0]) {
      effect_ints[i][0] = 1;
      effect_ints[i][1] = kind;
      effect_ints[i][2] = life;
      effect_ints[i][3] = life;
      effect_floats[i][0] = x;
      effect_floats[i][1] = y;
      return;
    }
  }
}

void spawn_pickup(float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, int kind, float x, float y, int life) {
  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][0]) {
      pickup_ints[i][0] = 1;
      pickup_ints[i][1] = kind;
      pickup_floats[i][0] = x;
      pickup_floats[i][1] = y;
      pickup_floats[i][2] = static_cast<float>(life);
      return;
    }
  }
}

void update_effects(int effect_ints[][4], int max_effects) {
  for (int i = 0; i < max_effects; i++) {
    if (effect_ints[i][0] && --effect_ints[i][2] <= 0) {
      effect_ints[i][0] = 0;
    }
  }
}

void update_pickups(float pickup_floats[][3], int pickup_ints[][2],
                    int max_pickups, const float player_motion[8],
                    int player_stats[28], int game_info[18], bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor) {
  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][0])
      continue;

    pickup_floats[i][2] -= 1.0f;
    bool taken = boxes_overlap(
        player_motion[0], player_motion[1], static_cast<float>(player_stats[0]),
        static_cast<float>(player_stats[1]), pickup_floats[i][0],
        pickup_floats[i][1], 32.0f, 32.0f);
    if (taken) {
      int kind = pickup_ints[i][1];
      if (kind == 0) {
        player_stats[12] = clamp_int(player_stats[12] + 3, 0, 10);
      } else if (kind == 1) {
        player_stats[8] += 100;
        game_info[14] = 240;
      } else if (kind == 2) {
        player_stats[21] = 1;
      } else if (kind == 3) {
        game_info[15] = 1;
      } else if (kind == 4) {
        game_info[13] = 420;
      }
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, 8, 80.0f);
    }
    if (taken || pickup_floats[i][2] <= 0.0f) {
      pickup_ints[i][0] = 0;
    }
  }
}

void damage_enemy(float enemy_floats[][7], int enemy_ints[][10],
                  int max_enemies, int index, int amount,
                  const float enemy_type_settings[][14], int enemy_type_count,
                  int player_stats[28], int game_info[],
                  int kill_tick_history[][32], int kill_history_next[],
                  int history_size, int ticks_per_sec, float effect_floats[][2],
                  int effect_ints[][4], int max_effects,
                  float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, bool audio_enabled,
                  SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                  int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  if (index < 0 || index >= max_enemies || !enemy_ints[index][0])
    return;

  enemy_ints[index][2] -= amount;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, 5, 65.0f);

  if (enemy_ints[index][2] > 0)
    return;

  int type = enemy_ints[index][1];
  // Multi-phase boss transformation (Metal Tank -> Boss Humanoid -> Skeleton)
  if ((type == 12 || type == 13) && type + 1 < enemy_type_count) {
    int next = type + 1;
    enemy_ints[index][1] = next;
    enemy_ints[index][2] = static_cast<int>(enemy_type_settings[next][2]);
    enemy_ints[index][3] = enemy_ints[index][2];
    enemy_ints[index][5] = 0;
    enemy_ints[index][6] = 30;
    enemy_floats[index][4] = enemy_type_settings[next][0];
    enemy_floats[index][5] = enemy_type_settings[next][1];
    spawn_effect(effect_floats, effect_ints, max_effects, 0,
                 enemy_floats[index][0] + enemy_floats[index][4] * 0.5f,
                 enemy_floats[index][1] + enemy_floats[index][5] * 0.5f, 18);
    return;
  }

  enemy_ints[index][2] = 0;
  enemy_ints[index][0] = 0;
  enemy_ints[index][5] = 4;
  enemy_ints[index][6] = 0;
  enemy_ints[index][8] = 2;

  if (type >= 0 && type < enemy_type_count) {
    game_info[3] += award_kill(
        type, static_cast<int>(enemy_type_settings[type][5]), game_info[6],
        kill_tick_history, kill_history_next, enemy_type_count, history_size,
        ticks_per_sec, player_stats[4] == 0);
    float drop_x = enemy_floats[index][0];
    float drop_y = enemy_floats[index][1];
    spawn_effect(effect_floats, effect_ints, max_effects, 0,
                 drop_x + enemy_floats[index][4] * 0.5f,
                 drop_y + enemy_floats[index][5] * 0.5f, 18);

    if (type == 0 && random_int(rng_state, 0, 99) < 35) {
      spawn_pickup(pickup_floats, pickup_ints, max_pickups, 0, drop_x, drop_y,
                   10 * ticks_per_sec);
    }
    if (random_int(rng_state, 0, 99) < 10) {
      spawn_pickup(pickup_floats, pickup_ints, max_pickups, 3, drop_x, drop_y,
                   12 * ticks_per_sec);
    } else if (random_int(rng_state, 0, 99) < 4) {
      spawn_pickup(pickup_floats, pickup_ints, max_pickups, 2, drop_x, drop_y,
                   12 * ticks_per_sec);
    } else if (random_int(rng_state, 0, 99) < 4) {
      spawn_pickup(pickup_floats, pickup_ints, max_pickups, 4, drop_x, drop_y,
                   12 * ticks_per_sec);
    }
  }
}

// ===========================================================================
// 6. Enemy AI & Projectiles
// ===========================================================================

void enemy_shoot(const float enemy_floats[][7], int i,
                 const float player_motion[8], const int player_stats[28],
                 float shot_floats[][4], int shot_ints[][4], int max_shots,
                 int kind, float speed, int damage) {
  float sx = enemy_floats[i][0] + enemy_floats[i][4] * 0.5f;
  float sy = enemy_floats[i][1] + enemy_floats[i][5] * 0.5f;
  float dx = player_motion[0] + static_cast<float>(player_stats[0]) * 0.5f - sx;
  float dy = player_motion[1] + static_cast<float>(player_stats[1]) * 0.5f - sy;
  float len = max_float(1.0f, sqrtf(dx * dx + dy * dy));
  spawn_shot(shot_floats, shot_ints, max_shots, kind, sx, sy, dx / len * speed,
             dy / len * speed, damage, 180);
}

void enemy_gravity(float enemy_floats[][7], int enemy_ints[][10], int i,
                   char **grid, int level_columns, int level_rows,
                   int electric_timer, int tile_size) {
  float ts = static_cast<float>(tile_size);
  float old_bottom = enemy_floats[i][1] + enemy_floats[i][5];

  enemy_floats[i][3] = min_float(enemy_floats[i][3] + 1.0f, 20.0f);
  enemy_floats[i][1] += enemy_floats[i][3];
  enemy_ints[i][7] = 0;

  if (enemy_floats[i][3] >= 0.0f) {
    int row = static_cast<int>((enemy_floats[i][1] + enemy_floats[i][5]) / ts);
    int left = static_cast<int>((enemy_floats[i][0] + 3.0f) / ts);
    int right =
        static_cast<int>((enemy_floats[i][0] + enemy_floats[i][4] - 3.0f) / ts);
    for (int col = left; col <= right; col++) {
      if (is_floor_tile(grid, level_columns, level_rows, row, col,
                        electric_timer) &&
          old_bottom <= static_cast<float>(row * tile_size) + 0.01f) {
        enemy_floats[i][1] =
            static_cast<float>(row * tile_size) - enemy_floats[i][5];
        enemy_floats[i][3] = 0.0f;
        enemy_ints[i][7] = 1;
        break;
      }
    }
  }
}

void enemy_move_x(float enemy_floats[][7], int enemy_ints[][10], int i,
                  char **grid, int level_columns, int level_rows,
                  int electric_timer, int tile_size) {
  float ts = static_cast<float>(tile_size);
  float next_x = enemy_floats[i][0] + enemy_floats[i][2];
  int row =
      static_cast<int>((enemy_floats[i][1] + enemy_floats[i][5] - 2.0f) / ts);
  int col = enemy_floats[i][2] > 0.0f
                ? static_cast<int>((next_x + enemy_floats[i][4] - 1.0f) / ts)
                : static_cast<int>(next_x / ts);

  if (tile_solid(grid, level_columns, level_rows, row, col, electric_timer)) {
    enemy_ints[i][4] = -enemy_ints[i][4];
    enemy_floats[i][2] = -enemy_floats[i][2];
    return;
  }

  enemy_floats[i][0] = next_x;
  int type = enemy_ints[i][1];
  if (enemy_ints[i][7] && (type == 0 || type == 3)) {
    int below_col =
        enemy_floats[i][2] > 0.0f
            ? static_cast<int>((enemy_floats[i][0] + enemy_floats[i][4]) / ts)
            : static_cast<int>(enemy_floats[i][0] / ts);
    int below_row =
        static_cast<int>((enemy_floats[i][1] + enemy_floats[i][5] + 2.0f) / ts);
    if (!is_floor_tile(grid, level_columns, level_rows, below_row, below_col,
                       electric_timer)) {
      enemy_ints[i][4] = -enemy_ints[i][4];
      enemy_floats[i][2] = -enemy_floats[i][2];
    }
  }

  enemy_floats[i][0] = clamp_float(
      enemy_floats[i][0], 0.0f,
      static_cast<float>(level_columns * tile_size) - enemy_floats[i][4]);
}

int face_target(float center_x, float target_x) {
  return target_x < center_x ? -1 : 1;
}

void update_single_enemy(float enemy_floats[][7], int enemy_ints[][10], int i,
                         const float enemy_type_settings[][14],
                         int enemy_type_count, char **grid, int level_columns,
                         int level_rows, const float player_motion[8],
                         const int player_stats[28], float shot_floats[][4],
                         int shot_ints[][4], int max_shots, int electric_timer,
                         int tile_size, int max_enemies,
                         unsigned int &rng_state) {
  int type = enemy_ints[i][1];
  if (type < 0 || type >= enemy_type_count)
    return;

  const float *cfg = enemy_type_settings[type];
  float target_x =
      player_motion[0] + static_cast<float>(player_stats[0]) * 0.5f;
  float target_y =
      player_motion[1] + static_cast<float>(player_stats[1]) * 0.5f;
  float center_x = enemy_floats[i][0] + enemy_floats[i][4] * 0.5f;
  float center_y = enemy_floats[i][1] + enemy_floats[i][5] * 0.5f;

  if (type == 0) {
    enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 1) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    if (enemy_ints[i][7]) {
      enemy_floats[i][2] = 0.0f;
      if (--enemy_ints[i][6] <= 0 && fabs(target_x - center_x) < cfg[9]) {
        enemy_ints[i][4] = face_target(center_x, target_x);
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[6];
        enemy_floats[i][3] = -cfg[7];
        enemy_ints[i][6] = static_cast<int>(cfg[8]);
      }
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 2) {
    enemy_ints[i][6]++;
    enemy_ints[i][4] = face_target(center_x, target_x);
    enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[6];
    float drift = target_y > center_y + cfg[7]
                      ? cfg[7]
                      : (target_y < center_y - cfg[7] ? -cfg[7] : 0.0f);
    enemy_floats[i][0] = clamp_float(
        enemy_floats[i][0] + enemy_floats[i][2], 0.0f,
        static_cast<float>(level_columns * tile_size) - enemy_floats[i][4]);
    enemy_floats[i][1] = clamp_float(
        enemy_floats[i][1] + drift +
            sin(static_cast<float>(enemy_ints[i][6]) * cfg[8]) * cfg[9],
        0.0f, static_cast<float>(level_rows * tile_size) - enemy_floats[i][5]);
  } else if (type == 3) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    if (enemy_ints[i][5] == 0) {
      enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (fabs(target_x - center_x) < cfg[7] &&
          fabs(target_y - center_y) < cfg[8]) {
        enemy_ints[i][4] = face_target(center_x, target_x);
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[6];
        enemy_ints[i][5] = 1;
        enemy_ints[i][6] = static_cast<int>(cfg[9]);
      }
    } else if (enemy_ints[i][5] == 1) {
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (--enemy_ints[i][6] <= 0) {
        enemy_floats[i][2] = 0.0f;
        enemy_ints[i][5] = 2;
        enemy_ints[i][6] = static_cast<int>(cfg[10]);
      }
    } else if (--enemy_ints[i][6] <= 0) {
      enemy_ints[i][5] = 0;
    }
  } else if (type == 4) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][4] = face_target(center_x, target_x);
    if (enemy_ints[i][6] > 0)
      enemy_ints[i][6]--;
    if (enemy_ints[i][6] <= 0 && fabs(target_x - center_x) < cfg[6] &&
        fabs(target_y - center_y) < cfg[7]) {
      enemy_shoot(enemy_floats, i, player_motion, player_stats, shot_floats,
                  shot_ints, max_shots, 0, 6.0f, 10);
      enemy_ints[i][6] = static_cast<int>(cfg[8]);
    }
  } else if (type == 5) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    float dist = fabs(target_x - center_x);
    if (enemy_ints[i][5] == 0) {
      if (dist < cfg[8] && fabs(target_y - center_y) < cfg[9]) {
        enemy_ints[i][4] = face_target(center_x, target_x);
        if (dist < cfg[10]) {
          enemy_floats[i][2] = 0.0f;
          enemy_ints[i][5] = 1;
          enemy_ints[i][6] = static_cast<int>(cfg[11]);
        } else {
          enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[6];
          enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns,
                       level_rows, electric_timer, tile_size);
        }
      } else {
        enemy_floats[i][2] = 0.0f;
      }
    } else if (enemy_ints[i][5] == 1) {
      enemy_floats[i][2] = 0.0f;
      if (--enemy_ints[i][6] <= 0) {
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[7];
        enemy_ints[i][5] = 2;
        enemy_ints[i][6] = static_cast<int>(cfg[12]);
      }
    } else if (enemy_ints[i][5] == 2) {
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (--enemy_ints[i][6] <= 0) {
        enemy_floats[i][2] = 0.0f;
        enemy_ints[i][5] = 3;
        enemy_ints[i][6] = static_cast<int>(cfg[13]);
      }
    } else if (--enemy_ints[i][6] <= 0) {
      enemy_ints[i][5] = 0;
    }
  } else if (type == 6) {
    if (enemy_ints[i][5] == 0) {
      if (--enemy_ints[i][6] <= 0) {
        enemy_ints[i][4] = face_target(center_x, target_x);
        enemy_floats[i][3] = -cfg[6];
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * 2.0f;
        enemy_ints[i][5] = 1;
        enemy_shoot(enemy_floats, i, player_motion, player_stats, shot_floats,
                    shot_ints, max_shots, 5, 5.0f, 15);
      }
    } else {
      enemy_floats[i][3] += 1.0f;
      enemy_floats[i][1] += enemy_floats[i][3];
      enemy_floats[i][0] += enemy_floats[i][2];
      if (enemy_floats[i][1] + enemy_floats[i][5] >= enemy_floats[i][6]) {
        enemy_floats[i][1] = enemy_floats[i][6] - enemy_floats[i][5];
        enemy_floats[i][3] = 0.0f;
        enemy_ints[i][5] = 0;
        enemy_ints[i][6] = static_cast<int>(cfg[7]);
      }
    }
  } else if (type == 7) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    float gap = fabs(target_x - center_x);
    if (enemy_ints[i][5] == 0) {
      enemy_ints[i][4] = face_target(center_x, target_x);
      enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (gap < 300.0f && enemy_ints[i][7]) {
        enemy_floats[i][2] = 0.0f;
        enemy_ints[i][5] = 1;
        enemy_ints[i][6] = static_cast<int>(cfg[6]);
      }
    } else if (enemy_ints[i][5] == 1) {
      enemy_floats[i][2] = 0.0f;
      if (--enemy_ints[i][6] <= 0) {
        enemy_ints[i][4] = face_target(center_x, target_x);
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[7];
        enemy_ints[i][5] = 2;
        enemy_ints[i][6] = static_cast<int>(cfg[8]);
      }
    } else if (enemy_ints[i][5] == 2) {
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (--enemy_ints[i][6] <= 0) {
        enemy_floats[i][2] = 0.0f;
        enemy_ints[i][5] = 3;
        enemy_ints[i][6] = static_cast<int>(cfg[9]);
      }
    } else {
      enemy_floats[i][2] = 0.0f;
      if (--enemy_ints[i][6] <= 0)
        enemy_ints[i][5] = 0;
    }
  } else if (type == 8) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    if (enemy_ints[i][7]) {
      enemy_floats[i][2] = 0.0f;
      if (--enemy_ints[i][6] <= 0 && fabs(target_x - center_x) < cfg[8]) {
        enemy_ints[i][4] = face_target(center_x, target_x);
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
        enemy_floats[i][3] = -cfg[6];
        enemy_ints[i][6] = static_cast<int>(cfg[7]);
      }
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 9) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    bool fleeing = fabs(target_x - center_x) < cfg[7];
    if (--enemy_ints[i][6] <= 0) {
      enemy_ints[i][4] = (random_int(rng_state, 0, 1) == 0) ? -1 : 1;
      enemy_ints[i][6] = static_cast<int>(cfg[6]);
    }
    if (fleeing)
      enemy_ints[i][4] = target_x < center_x ? 1 : -1;
    enemy_floats[i][2] =
        static_cast<float>(enemy_ints[i][4]) * cfg[4] * (fleeing ? 1.6f : 1.0f);
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 10) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][4] = face_target(center_x, target_x);
    if (enemy_ints[i][7]) {
      enemy_floats[i][2] = 0.0f;
      if (--enemy_ints[i][6] <= 0 && fabs(target_x - center_x) < cfg[9]) {
        enemy_floats[i][3] = -cfg[6];
        enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[7];
        enemy_ints[i][6] = static_cast<int>(cfg[8]);

        float dx = target_x - center_x, dy = target_y - center_y;
        float len = max_float(1.0f, sqrtf(dx * dx + dy * dy));
        spawn_shot(shot_floats, shot_ints, max_shots, 0, center_x, center_y,
                   dx / len * 6.0f, dy / len * 6.0f, 18, 300);
      }
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 11) {
    float dx = target_x - center_x, dy = target_y - center_y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist > 1.0f) {
      float step = dist < 160.0f ? -cfg[4] : cfg[4];
      enemy_floats[i][2] = dx / dist * step;
      enemy_floats[i][3] = dy / dist * step;
    }
    enemy_floats[i][0] = clamp_float(
        enemy_floats[i][0] + enemy_floats[i][2], 0.0f,
        static_cast<float>(level_columns * tile_size) - enemy_floats[i][4]);
    enemy_floats[i][1] = clamp_float(
        enemy_floats[i][1] + enemy_floats[i][3], 0.0f,
        static_cast<float>(level_rows * tile_size) - enemy_floats[i][5]);
    enemy_ints[i][4] = face_target(center_x, target_x);

    if (enemy_ints[i][6] <= 0) {
      enemy_ints[i][5] = 1;
      enemy_ints[i][6] = static_cast<int>(cfg[6]);
      float len = max_float(1.0f, dist);
      spawn_shot(shot_floats, shot_ints, max_shots, 7, center_x, center_y,
                 dx / len * 5.0f, dy / len * 5.0f, 15, 300);
    } else {
      enemy_ints[i][6]--;
      if (enemy_ints[i][5] == 1 &&
          enemy_ints[i][6] < static_cast<int>(cfg[6]) - 12) {
        enemy_ints[i][5] = 0;
      }
    }
  } else if (type == 12) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][4] = face_target(center_x, target_x);
    float ramp = 1.0f + 0.15f * static_cast<float>(enemy_ints[i][5]);
    enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4] * ramp;
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);

    if (--enemy_ints[i][6] <= 0) {
      enemy_ints[i][5]++;
      enemy_ints[i][6] = static_cast<int>(cfg[6]);
      spawn_shot(shot_floats, shot_ints, max_shots, 6, center_x, center_y,
                 static_cast<float>(enemy_ints[i][4]) * 3.0f, cfg[7], 25, 300);
    }
  } else if (type == 13) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][4] = face_target(center_x, target_x);
    if (enemy_ints[i][7]) {
      enemy_ints[i][5] = 0;
      enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (--enemy_ints[i][6] <= 0 && fabs(target_x - center_x) < 420.0f) {
        enemy_floats[i][3] = -cfg[6];
        enemy_ints[i][5] = 1;
        enemy_ints[i][6] = 70;
      }
    }
  } else if (type == 14) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][4] = face_target(center_x, target_x);
    enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);

    if (enemy_ints[i][5] == 0 && enemy_ints[i][2] * 5 <= enemy_ints[i][3]) {
      enemy_ints[i][5] = 1;
      enemy_floats[i][2] = 0.0f;
      for (int m = 0; m < 4; m++) {
        spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                    enemy_type_count, 15,
                    enemy_floats[i][0] + static_cast<float>(m - 2) * 56.0f,
                    enemy_floats[i][1] - 40.0f, rng_state);
      }
    }
  } else if (type == 15) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][4] = face_target(center_x, target_x);
    enemy_floats[i][2] = static_cast<float>(enemy_ints[i][4]) * cfg[4];
    if (enemy_ints[i][7] && --enemy_ints[i][6] <= 0) {
      enemy_floats[i][3] = -11.0f;
      enemy_ints[i][6] = 70;
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  }
}

void update_enemies(float enemy_floats[][7], int enemy_ints[][10],
                    int max_enemies, const float enemy_type_settings[][14],
                    int enemy_type_count, char **grid, int level_columns,
                    int level_rows, const float player_motion[8],
                    int player_stats[28], float shot_floats[][4],
                    int shot_ints[][4], int max_shots, int game_info[],
                    int tile_size, bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  float world_w = static_cast<float>(level_columns * tile_size);
  float world_h = static_cast<float>(level_rows * tile_size);
  int electric_timer = game_info[8];

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][0])
      continue;

    update_single_enemy(enemy_floats, enemy_ints, i, enemy_type_settings,
                        enemy_type_count, grid, level_columns, level_rows,
                        player_motion, player_stats, shot_floats, shot_ints,
                        max_shots, electric_timer, tile_size, max_enemies,
                        rng_state);

    if (enemy_floats[i][1] > world_h + 300.0f || enemy_floats[i][0] < -800.0f ||
        enemy_floats[i][0] > world_w + 800.0f) {
      enemy_ints[i][0] = 0;
      enemy_ints[i][2] = 0;
      enemy_ints[i][8] = 2;
      continue;
    }

    if (!enemy_ints[i][9] &&
        boxes_overlap(player_motion[0], player_motion[1],
                      static_cast<float>(player_stats[0]),
                      static_cast<float>(player_stats[1]), enemy_floats[i][0],
                      enemy_floats[i][1], enemy_floats[i][4],
                      enemy_floats[i][5])) {
      hurt_player(player_stats,
                  static_cast<int>(enemy_type_settings[enemy_ints[i][1]][3]),
                  game_info, audio_enabled, sfx_buffers, sfx_pool, sfx_count,
                  pool_size, sfx_cursor, 6);
    }
  }
}

void spawn_shot(float shot_floats[][4], int shot_ints[][4], int max_shots,
                int kind, float x, float y, float vx, float vy, int damage,
                int life) {
  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][0]) {
      shot_ints[i][0] = 1;
      shot_ints[i][1] = kind;
      shot_ints[i][2] = damage;
      shot_ints[i][3] = life;
      shot_floats[i][0] = x;
      shot_floats[i][1] = y;
      shot_floats[i][2] = vx;
      shot_floats[i][3] = vy;
      return;
    }
  }
}

void explode_grenade(float ex, float ey, float enemy_floats[][7],
                     int enemy_ints[][10], int max_enemies, int damage,
                     const float enemy_type_settings[][14],
                     int enemy_type_count, int player_stats[28],
                     int game_info[], int kill_tick_history[][32],
                     int kill_history_next[], int history_size,
                     int ticks_per_sec, float effect_floats[][2],
                     int effect_ints[][4], int max_effects,
                     float pickup_floats[][3], int pickup_ints[][2],
                     int max_pickups, bool audio_enabled,
                     SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                     int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  spawn_effect(effect_floats, effect_ints, max_effects, 0, ex, ey, 24);
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, 4, 85.0f);

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][0])
      continue;
    float dx = (enemy_floats[i][0] + enemy_floats[i][4] * 0.5f) - ex;
    float dy = (enemy_floats[i][1] + enemy_floats[i][5] * 0.5f) - ey;
    if (sqrtf(dx * dx + dy * dy) < 130.0f) {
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
                  const float player_motion[8], int player_stats[28],
                  float enemy_floats[][7], int enemy_ints[][10],
                  int max_enemies, const float enemy_type_settings[][14],
                  int enemy_type_count, float effect_floats[][2],
                  int effect_ints[][4], int max_effects,
                  float pickup_floats[][3], int pickup_ints[][2],
                  int max_pickups, int game_info[], int kill_tick_history[][32],
                  int kill_history_next[], int history_size, int ticks_per_sec,
                  int tile_size, bool slow, bool audio_enabled,
                  SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                  int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  float ts = static_cast<float>(tile_size);
  int electric_timer = game_info[8];

  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][0])
      continue;

    int kind = shot_ints[i][1];
    bool player_owned = (kind == 1 || kind == 4 || kind == 9);
    if (slow && !player_owned)
      continue;

    if (kind == 4)
      shot_floats[i][3] += 0.5f;

    shot_floats[i][0] += shot_floats[i][2];
    shot_floats[i][1] += shot_floats[i][3];
    shot_ints[i][3]--;
    bool dead = false;

    // Homing rocket steering
    if (kind == 6) {
      float aim_x = player_motion[0] +
                    static_cast<float>(player_stats[0]) * 0.5f -
                    shot_floats[i][0];
      float aim_y = player_motion[1] +
                    static_cast<float>(player_stats[1]) * 0.5f -
                    shot_floats[i][1];
      float aim_len = sqrtf(aim_x * aim_x + aim_y * aim_y);
      if (aim_len > 1.0f) {
        shot_floats[i][2] +=
            ((aim_x / aim_len * 5.0f) - shot_floats[i][2]) * 0.12f;
        shot_floats[i][3] +=
            ((aim_y / aim_len * 5.0f) - shot_floats[i][3]) * 0.12f;
      }
    }

    // Laser whip projectile deflection
    if (player_stats[17] > 0 &&
        (kind == 0 || kind == 5 || kind == 6 || kind == 7)) {
      float whip_x =
          player_stats[2] > 0
              ? player_motion[0] + static_cast<float>(player_stats[0])
              : player_motion[0] - 120.0f;
      if (boxes_overlap(shot_floats[i][0] - 8.0f, shot_floats[i][1] - 8.0f,
                        16.0f, 16.0f, whip_x, player_motion[1] + 10.0f, 120.0f,
                        static_cast<float>(player_stats[1]) - 20.0f)) {
        kind = 9;
        shot_ints[i][1] = 9;
        shot_ints[i][2] += 5;
        shot_floats[i][2] = -shot_floats[i][2];
        shot_floats[i][3] = -shot_floats[i][3];
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                 sfx_cursor, 5, 80.0f);
      }
    }

    if (kind == 4) {
      bool hit_enemy = false;
      for (int e = 0; e < max_enemies; e++) {
        if (enemy_ints[e][0] &&
            boxes_overlap(shot_floats[i][0] - 10.0f, shot_floats[i][1] - 10.0f,
                          20.0f, 20.0f, enemy_floats[e][0], enemy_floats[e][1],
                          enemy_floats[e][4], enemy_floats[e][5])) {
          hit_enemy = true;
          break;
        }
      }

      int row = static_cast<int>((shot_floats[i][1] + 12.0f) / ts);
      int col = static_cast<int>(shot_floats[i][0] / ts);
      if (tile_solid(grid, level_columns, level_rows, row, col,
                     electric_timer) ||
          tile_at(grid, level_columns, level_rows, row, col) == '=') {
        shot_floats[i][1] = static_cast<float>(row * tile_size) - 12.0f;
        shot_floats[i][3] = -fabs(shot_floats[i][3]) * 0.35f;
        shot_floats[i][2] *= 0.8f;
      }

      if (hit_enemy || shot_ints[i][3] <= 0) {
        explode_grenade(
            shot_floats[i][0], shot_floats[i][1], enemy_floats, enemy_ints,
            max_enemies, shot_ints[i][2], enemy_type_settings, enemy_type_count,
            player_stats, game_info, kill_tick_history, kill_history_next,
            history_size, ticks_per_sec, effect_floats, effect_ints,
            max_effects, pickup_floats, pickup_ints, max_pickups, audio_enabled,
            sfx_buffers, sfx_pool, sfx_count, pool_size, sfx_cursor, rng_state);
        dead = true;
      }
    } else {
      int row = static_cast<int>(shot_floats[i][1] / ts);
      int col = static_cast<int>(shot_floats[i][0] / ts);
      if (tile_solid(grid, level_columns, level_rows, row, col, electric_timer))
        dead = true;
    }

    if (!dead && (kind == 1 || kind == 9)) {
      for (int e = 0; e < max_enemies; e++) {
        if (enemy_ints[e][0] &&
            boxes_overlap(shot_floats[i][0] - 6.0f, shot_floats[i][1] - 6.0f,
                          12.0f, 12.0f, enemy_floats[e][0], enemy_floats[e][1],
                          enemy_floats[e][4], enemy_floats[e][5])) {
          damage_enemy(enemy_floats, enemy_ints, max_enemies, e,
                       shot_ints[i][2], enemy_type_settings, enemy_type_count,
                       player_stats, game_info, kill_tick_history,
                       kill_history_next, history_size, ticks_per_sec,
                       effect_floats, effect_ints, max_effects, pickup_floats,
                       pickup_ints, max_pickups, audio_enabled, sfx_buffers,
                       sfx_pool, sfx_count, pool_size, sfx_cursor, rng_state);
          dead = true;
          break;
        }
      }
    } else if (!dead && kind != 4 && kind != 9) {
      if (boxes_overlap(shot_floats[i][0] - 8.0f, shot_floats[i][1] - 8.0f,
                        16.0f, 16.0f, player_motion[0], player_motion[1],
                        static_cast<float>(player_stats[0]),
                        static_cast<float>(player_stats[1]))) {
        hurt_player(player_stats, shot_ints[i][2], game_info, audio_enabled,
                    sfx_buffers, sfx_pool, sfx_count, pool_size, sfx_cursor, 6);
        dead = true;
      }
    }

    if (dead || shot_floats[i][0] < -200.0f ||
        shot_floats[i][0] > ts * static_cast<float>(level_columns) + 200.0f ||
        shot_floats[i][1] < -400.0f ||
        shot_floats[i][1] > ts * static_cast<float>(level_rows) + 400.0f) {
      shot_ints[i][0] = 0;
    }
  }
}

// ===========================================================================
// 7. Weapons & Dynamic Stage Hazards
// ===========================================================================

void cut_vines(const float player_motion[8], int player_stats[28], char **grid,
               int level_columns, int level_rows, int *tile_timer,
               int *tile_state, int tile_size, int ticks_per_sec) {
  float ts = static_cast<float>(tile_size);
  float start_x = player_stats[2] > 0
                      ? player_motion[0] + static_cast<float>(player_stats[0])
                      : player_motion[0] - 120.0f;
  int first_col = static_cast<int>(start_x / ts);
  int last_col = static_cast<int>((start_x + 120.0f) / ts);
  int top_row =
      clamp_int(static_cast<int>(player_motion[1] / ts) - 1, 0, level_rows - 1);
  int bottom_row = clamp_int(
      static_cast<int>(
          (player_motion[1] + static_cast<float>(player_stats[1])) / ts) +
          1,
      0, level_rows - 1);

  for (int row = top_row; row <= bottom_row; row++) {
    for (int col = first_col; col <= last_col; col++) {
      if (is_vine_tile(tile_at(grid, level_columns, level_rows, row, col))) {
        if (player_stats[7] && player_stats[19] == col)
          continue;
        grid[row][col] = '.';
        int idx = row * level_columns + col;
        tile_timer[idx] = 8 * ticks_per_sec;
        tile_state[idx] = 1;
      }
    }
  }
}

void try_whip(const float player_motion[8], int player_stats[28], char **grid,
              int level_columns, int level_rows, int *tile_timer,
              int *tile_state, float enemy_floats[][7], int enemy_ints[][10],
              int max_enemies, const float enemy_type_settings[][14],
              int enemy_type_count, int game_info[],
              int kill_tick_history[][32], int kill_history_next[],
              int history_size, int ticks_per_sec, float effect_floats[][2],
              int effect_ints[][4], int max_effects, float pickup_floats[][3],
              int pickup_ints[][2], int max_pickups, int tile_size,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor,
              unsigned int &rng_state) {
  if (player_stats[14] > 0)
    return;

  player_stats[14] = 18;
  player_stats[17] = 10;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, 1, 75.0f);

  float x = player_stats[2] > 0
                ? player_motion[0] + static_cast<float>(player_stats[0])
                : player_motion[0] - 120.0f;
  float y = player_motion[1] + 10.0f;
  float h = static_cast<float>(player_stats[1]) - 20.0f;

  for (int i = 0; i < max_enemies; i++) {
    if (enemy_ints[i][0] &&
        boxes_overlap(x, y, 120.0f, h, enemy_floats[i][0], enemy_floats[i][1],
                      enemy_floats[i][4], enemy_floats[i][5])) {
      damage_enemy(enemy_floats, enemy_ints, max_enemies, i, 30,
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

void fire_gun(const float player_motion[8], int player_stats[28],
              float shot_floats[][4], int shot_ints[][4], int max_shots,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor) {
  bool infinite = player_stats[25] > 0;
  if (player_stats[15] > 0 || (!infinite && player_stats[12] <= 0))
    return;

  player_stats[15] = 24;
  if (!infinite)
    player_stats[12]--;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, 2, 75.0f);

  float x = player_stats[2] > 0
                ? player_motion[0] + static_cast<float>(player_stats[0])
                : player_motion[0] - 18.0f;
  float y = player_motion[1] + static_cast<float>(player_stats[1]) * 0.5f;
  spawn_shot(shot_floats, shot_ints, max_shots, 1, x, y,
             static_cast<float>(player_stats[2]) * 18.0f, 0.0f, 10, 180);
}

void throw_grenade(const float player_motion[8], int player_stats[28],
                   float shot_floats[][4], int shot_ints[][4], int max_shots,
                   bool audio_enabled, SoundBuffer sfx_buffers[],
                   Sound sfx_pool[], int sfx_count, int pool_size,
                   int &sfx_cursor) {
  if (player_stats[16] > 0 || player_stats[13] <= 0)
    return;

  player_stats[16] = 60;
  player_stats[13]--;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, 3, 80.0f);

  float x = player_stats[2] > 0
                ? player_motion[0] + static_cast<float>(player_stats[0])
                : player_motion[0] - 24.0f;
  spawn_shot(shot_floats, shot_ints, max_shots, 4, x, player_motion[1] + 20.0f,
             static_cast<float>(player_stats[2]) * 8.0f, -9.0f, 40, 90);
}

void handle_weapons(
    const float player_motion[8], int player_stats[28], char **grid,
    int level_columns, int level_rows, int *tile_timer, int *tile_state,
    float enemy_floats[][7], int enemy_ints[][10], int max_enemies,
    const float enemy_type_settings[][14], int enemy_type_count,
    float shot_floats[][4], int shot_ints[][4], int max_shots, int game_info[],
    int kill_tick_history[][32], int kill_history_next[], int history_size,
    int ticks_per_sec, float effect_floats[][2], int effect_ints[][4],
    int max_effects, float pickup_floats[][3], int pickup_ints[][2],
    int max_pickups, int tile_size, bool attack_pressed, bool switch_pressed,
    bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
    int sfx_count, int pool_size, int &sfx_cursor, unsigned int &rng_state) {
  if (player_stats[14] > 0)
    player_stats[14]--;
  if (player_stats[15] > 0)
    player_stats[15]--;
  if (player_stats[16] > 0)
    player_stats[16]--;
  if (player_stats[17] > 0)
    player_stats[17]--;

  if (switch_pressed) {
    player_stats[11] = (player_stats[11] + 1) % 3;
    play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor, 10, 60.0f);
  }
  if (!attack_pressed)
    return;

  if (player_stats[11] == 0) {
    try_whip(player_motion, player_stats, grid, level_columns, level_rows,
             tile_timer, tile_state, enemy_floats, enemy_ints, max_enemies,
             enemy_type_settings, enemy_type_count, game_info,
             kill_tick_history, kill_history_next, history_size, ticks_per_sec,
             effect_floats, effect_ints, max_effects, pickup_floats,
             pickup_ints, max_pickups, tile_size, audio_enabled, sfx_buffers,
             sfx_pool, sfx_count, pool_size, sfx_cursor, rng_state);
  } else if (player_stats[11] == 1) {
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
                        const float player_motion[8], int player_stats[28],
                        int game_info[], int tile_size, int ticks_per_sec,
                        bool audio_enabled, SoundBuffer sfx_buffers[],
                        Sound sfx_pool[], int sfx_count, int pool_size,
                        int &sfx_cursor) {
  float ts = static_cast<float>(tile_size);
  int p_left = static_cast<int>(player_motion[0] / ts);
  int p_right = static_cast<int>(
      (player_motion[0] + static_cast<float>(player_stats[0])) / ts);
  int p_top = static_cast<int>(player_motion[1] / ts);
  int p_bottom = static_cast<int>(
      (player_motion[1] + static_cast<float>(player_stats[1])) / ts);

  for (int row = p_top; row <= p_bottom; row++) {
    for (int col = p_left; col <= p_right; col++) {
      if (tile_at(grid, level_columns, level_rows, row, col) == 'Z' &&
          tile_solid(grid, level_columns, level_rows, row, col, game_info[8])) {
        hurt_player(player_stats, 12, game_info, audio_enabled, sfx_buffers,
                    sfx_pool, sfx_count, pool_size, sfx_cursor, 11);
      }
    }
  }

  for (int row = 0; row < level_rows; row++) {
    for (int col = 0; col < level_columns; col++) {
      int idx = row * level_columns + col;
      char c = tile_at(grid, level_columns, level_rows, row, col);
      if (is_crumbling_tile(c) || tile_state[idx] == 2) {
        if (tile_state[idx] == 1 && --tile_timer[idx] <= 0) {
          grid[row][col] = '.';
          tile_state[idx] = 2;
          tile_timer[idx] = 6 * ticks_per_sec;
        } else if (tile_state[idx] == 2 && --tile_timer[idx] <= 0) {
          grid[row][col] = 'c';
          tile_state[idx] = 0;
        }
      } else if (c == '.' && tile_state[idx] == 1 && --tile_timer[idx] <= 0) {
        grid[row][col] = 'v';
        tile_state[idx] = 0;
      }
    }
  }

  if (player_stats[4]) {
    int row = static_cast<int>(
        (player_motion[1] + static_cast<float>(player_stats[1]) + 2.0f) / ts);
    int left_foot = clamp_int(static_cast<int>((player_motion[0] + 2.0f) / ts),
                              0, level_columns - 1);
    int right_foot = clamp_int(
        static_cast<int>(
            (player_motion[0] + static_cast<float>(player_stats[0]) - 2.0f) /
            ts),
        0, level_columns - 1);
    if (row >= 0 && row < level_rows) {
      for (int col = left_foot; col <= right_foot; col++) {
        int idx = row * level_columns + col;
        if (is_crumbling_tile(grid[row][col]) && tile_state[idx] == 0) {
          tile_state[idx] = 1;
          tile_timer[idx] = 45;
        }
      }
    }
  }
}

void update_trap_tiles(char **grid, int level_columns, int level_rows,
                       float player_motion[8], int player_stats[28],
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int *tile_state, int tile_size,
                       unsigned int &rng_state) {
  if (grid == nullptr || tile_state == nullptr)
    return;

  float ts = static_cast<float>(tile_size);
  float px = player_motion[0], py = player_motion[1];
  float pw = static_cast<float>(player_stats[0]),
        ph = static_cast<float>(player_stats[1]);

  for (int row = 0; row < level_rows; row++) {
    for (int col = 0; col < level_columns; col++) {
      int idx = row * level_columns + col;
      if (tile_at(grid, level_columns, level_rows, row, col) != 'T' ||
          tile_state[idx] != 0) {
        continue;
      }

      float tx = static_cast<float>(col) * ts;
      float ty = static_cast<float>(row) * ts;
      if (px < tx + ts + 1.0f && px + pw > tx - 1.0f && py < ty + ts + 1.0f &&
          py + ph > ty - 1.0f) {
        tile_state[idx] = 1;
        spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                    enemy_type_count, 7, tx, ty - enemy_type_settings[7][1],
                    rng_state);
      }
    }
  }
}

// ===========================================================================
// 8. Rendering Pipeline
// ===========================================================================

void draw_entity_tex(RenderWindow &window, Sprite &sprite, Texture &tex,
                     float dest_x, float dest_y, float dest_w, float dest_h,
                     bool flip) {
  Vector2u sz = tex.getSize();
  if (sz.x == 0 || sz.y == 0)
    return;
  draw_entity_subrect(window, sprite, tex, 0, 0, static_cast<int>(sz.x),
                      static_cast<int>(sz.y), dest_x, dest_y, dest_w, dest_h,
                      flip);
}

void draw_entity_subrect(RenderWindow &window, Sprite &sprite, Texture &tex,
                         int src_x, int src_y, int src_w, int src_h,
                         float dest_x, float dest_y, float dest_w, float dest_h,
                         bool flip) {
  Vector2u sz = tex.getSize();
  if (sz.x == 0 || sz.y == 0 || src_w <= 0 || src_h <= 0)
    return;

  src_x = clamp_int(src_x, 0, static_cast<int>(sz.x));
  src_y = clamp_int(src_y, 0, static_cast<int>(sz.y));
  src_w = min_float(static_cast<float>(src_w),
                    static_cast<float>(static_cast<int>(sz.x) - src_x));
  src_h = min_float(static_cast<float>(src_h),
                    static_cast<float>(static_cast<int>(sz.y) - src_y));
  if (src_w <= 0 || src_h <= 0)
    return;

  sprite.setTexture(tex);
  sprite.setTextureRect(IntRect(src_x, src_y, src_w, src_h));

  float sx = dest_w / static_cast<float>(src_w);
  float sy = dest_h / static_cast<float>(src_h);
  sprite.setScale(flip ? -sx : sx, sy);
  sprite.setPosition(flip ? dest_x + dest_w : dest_x, dest_y);
  window.draw(sprite);
}

void draw_sheet_cell(RenderWindow &window, Sprite &sprite, Texture &tex,
                     int src_x, int src_y, int src_w, int src_h, float box_x,
                     float box_y, float box_w, float box_h, bool flip) {
  if (src_w <= 0 || src_h <= 0 || box_w <= 0.0f || box_h <= 0.0f)
    return;

  float scale = max_float(box_w / static_cast<float>(src_w),
                          box_h / static_cast<float>(src_h));
  float draw_w = static_cast<float>(src_w) * scale;
  float draw_h = static_cast<float>(src_h) * scale;
  draw_entity_subrect(window, sprite, tex, src_x, src_y, src_w, src_h,
                      box_x + (box_w - draw_w) * 0.5f, box_y + box_h - draw_h,
                      draw_w, draw_h, flip);
}

int visual_theme_for_stage(int stage) {
  if (stage <= 1)
    return 0;
  if (stage == 2)
    return 1;
  if (stage == 3)
    return 2;
  return 3;
}

void draw_background(RenderWindow &window, Sprite &sprite, Texture textures[],
                     int max_textures, int stage, int screen_w, int screen_h) {
  int idx = visual_theme_for_stage(stage);
  if (idx >= 0 && idx < max_textures && textures[idx].getSize().x != 0) {
    draw_entity_tex(window, sprite, textures[idx], 0.0f, 0.0f,
                    static_cast<float>(screen_w), static_cast<float>(screen_h),
                    false);
  }
}

int tile_atlas_index(char c, int electric_timer) {
  switch (c) {
  case '#':
    return 0;
  case '=':
    return 1;
  case 'H':
    return 2;
  case 'C':
  case 'c':
    return 3;
  case 'V':
    return 4;
  case 'v':
    return 5;
  case '>':
    return 6;
  case '<':
    return 7;
  case '}':
    return 8;
  case '{':
    return 9;
  case 'W':
    return 10;
  case 'Z':
    return is_electric_on(electric_timer) ? 11 : 15;
  case 'T':
    return 12;
  case 'F':
    return 13;
  case 'X':
    return 14;
  default:
    return -1;
  }
}

void draw_tiles(RenderWindow &window, Sprite &sprite, Texture textures[],
                int max_textures, char **grid, int level_columns,
                int level_rows, int camera_x, int electric_timer, int stage,
                int tile_size, int screen_w) {
  int atlas = 5 + visual_theme_for_stage(stage);
  if (atlas >= max_textures || textures[atlas].getSize().x == 0)
    return;

  int first_col = camera_x / tile_size;
  int last_col = first_col + screen_w / tile_size;
  float ts = static_cast<float>(tile_size);

  int atlas_w = static_cast<int>(textures[atlas].getSize().x);
  int atlas_h = static_cast<int>(textures[atlas].getSize().y);
  sprite.setTexture(textures[atlas]);
  sprite.setScale(1.0f, 1.0f);

  for (int row = 0; row < level_rows; row++) {
    for (int col = first_col; col <= last_col; col++) {
      if (col < 0 || col >= level_columns)
        continue;
      char c = tile_at(grid, level_columns, level_rows, row, col);
      int idx = tile_atlas_index(c, electric_timer);
      if (idx < 0)
        continue;

      float x = static_cast<float>(col * tile_size - camera_x);
      float y = static_cast<float>(row * tile_size);
      int src_x = (idx % 8) * tile_size;
      int src_y = (idx / 8) * tile_size;

      if (atlas_w >= src_x + tile_size && atlas_h >= src_y + tile_size) {
        sprite.setTextureRect(IntRect(src_x, src_y, tile_size, tile_size));
        sprite.setPosition(x, y);
        window.draw(sprite);
      } else if ((c == '#' || is_crumbling_tile(c)) &&
                 textures[9].getSize().x != 0) {
        draw_entity_tex(window, sprite, textures[9], x, y, ts, ts, false);
        sprite.setTexture(textures[atlas]);
        sprite.setScale(1.0f, 1.0f);
      }
    }
  }
}

void draw_world_entities(
    RenderWindow &window, Sprite &sprite, Texture textures[], int max_textures,
    const float enemy_floats[][7], const int enemy_ints[][10], int max_enemies,
    const float shot_floats[][4], const int shot_ints[][4], int max_shots,
    const float effect_floats[][2], const int effect_ints[][4], int max_effects,
    const float pickup_floats[][3], const int pickup_ints[][2], int max_pickups,
    const float player_motion[8], int player_stats[28], int camera_x,
    int level_ticks, const int enemy_tex_slot[], const int enemy_sheet_group[],
    const int pickup_tex_slot[], const int asset_cell_w[],
    const int asset_cell_h[], const int asset_sheet_cols[],
    const int asset_anim_row[], const int asset_anim_frames[]) {
  float cam_x = static_cast<float>(camera_x);

  // 1. Pickups
  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][0])
      continue;
    int kind = pickup_ints[i][1];
    if (kind < 0 || kind >= 5)
      continue;
    float bob =
        sin((static_cast<float>(level_ticks) + pickup_floats[i][0]) * 0.08f) *
        4.0f;
    draw_entity_tex(window, sprite, textures[pickup_tex_slot[kind]],
                    pickup_floats[i][0] - cam_x, pickup_floats[i][1] + bob,
                    32.0f, 32.0f, false);
  }

  // 2. Enemies
  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][0])
      continue;
    int type = enemy_ints[i][1];
    if (type < 0 || type >= 16)
      continue;

    int tex_idx = enemy_tex_slot[type];
    if (tex_idx >= max_textures || textures[tex_idx].getSize().x == 0)
      continue;

    bool flip = enemy_floats[i][2] < 0.0f ||
                (enemy_floats[i][2] == 0.0f && enemy_ints[i][4] < 0);
    int anim = 0;
    if (enemy_ints[i][5] != 0)
      anim = 3;
    else if (enemy_ints[i][7] == 0)
      anim = 2;
    else if (fabs(enemy_floats[i][2]) > 0.05f ||
             fabs(enemy_floats[i][3]) > 0.05f)
      anim = 1;
    if (enemy_ints[i][2] * 2 <= enemy_ints[i][3] && anim == 0)
      anim = 4;

    int sheet = enemy_sheet_group[type];
    if (sheet == -1) {
      Vector2u sz = textures[tex_idx].getSize();
      draw_sheet_cell(window, sprite, textures[tex_idx], 0, 0,
                      static_cast<int>(sz.x), static_cast<int>(sz.y),
                      enemy_floats[i][0] - cam_x, enemy_floats[i][1],
                      enemy_floats[i][4], enemy_floats[i][5], flip);
    } else {
      int frames = max_int(1, asset_anim_frames[anim]);
      int frame = ((level_ticks + i * 3) / 6) % frames;
      int row = asset_anim_row[anim];
      if (row >= 0 && frame >= 0 && frame < asset_sheet_cols[sheet]) {
        int cw = asset_cell_w[sheet], ch = asset_cell_h[sheet];
        draw_sheet_cell(window, sprite, textures[tex_idx], frame * cw, row * ch,
                        cw, ch, enemy_floats[i][0] - cam_x, enemy_floats[i][1],
                        enemy_floats[i][4], enemy_floats[i][5], flip);
      }
    }
  }

  // 3. Projectiles
  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][0])
      continue;
    int kind = shot_ints[i][1];
    int tex_idx = 28;
    float w = 22.0f, h = 14.0f;

    if (kind == 4) {
      tex_idx = 46;
      w = 24.0f;
      h = 24.0f;
    } else if (kind == 0 || kind == 9) {
      tex_idx = 29;
      w = 20.0f;
      h = 16.0f;
    } else if (kind == 5) {
      tex_idx = 31;
      w = 20.0f;
      h = 20.0f;
    } else if (kind == 6) {
      tex_idx = 33;
      w = 34.0f;
      h = 17.0f;
    } else if (kind == 7) {
      tex_idx = 30;
      w = 26.0f;
      h = 26.0f;
    } else if (kind == 8) {
      tex_idx = 32;
      w = 28.0f;
      h = 28.0f;
    }

    draw_entity_tex(
        window, sprite, textures[tex_idx], shot_floats[i][0] - cam_x - w * 0.5f,
        shot_floats[i][1] - h * 0.5f, w, h, shot_floats[i][2] < 0.0f);
  }

  // 4. Explosions
  for (int i = 0; i < max_effects; i++) {
    if (!effect_ints[i][0])
      continue;
    int max_life = max_int(1, effect_ints[i][3]);
    float progress = 1.0f - static_cast<float>(effect_ints[i][2]) /
                                static_cast<float>(max_life);
    int frame = clamp_int(static_cast<int>(progress * 4.0f), 0, 3);
    float size = 36.0f + 36.0f * progress;
    draw_entity_tex(window, sprite, textures[35 + frame],
                    effect_floats[i][0] - cam_x - size * 0.5f,
                    effect_floats[i][1] - size * 0.5f, size, size, false);
  }

  // 5. Player
  if (!(player_stats[10] > 0 && (player_stats[10] / 4) % 2 == 0)) {
    bool flip = player_stats[2] < 0;
    float dest_x = player_motion[0] - cam_x, dest_y = player_motion[1];
    float dest_w = static_cast<float>(player_stats[0]),
          dest_h = static_cast<float>(player_stats[1]);

    int anim = 0;
    if (!player_stats[4] && !player_stats[6] && !player_stats[7])
      anim = 2;
    else if (player_stats[17] > 0 || player_stats[15] > 0 ||
             player_stats[16] > 0)
      anim = 3;
    else if (!player_stats[5] && fabs(player_motion[2]) > 0.1f)
      anim = 1;
    if (player_stats[10] > 0)
      anim = 4;

    int frames = max_int(1, asset_anim_frames[anim]);
    int frame = (level_ticks / (anim == 1 ? 6 : 5)) % frames;
    int cw = asset_cell_w[2], ch = asset_cell_h[2];
    draw_sheet_cell(window, sprite, textures[26], frame * cw,
                    asset_anim_row[anim] * ch, cw, ch, dest_x, dest_y, dest_w,
                    dest_h, flip);

    if (player_stats[11] == 1 && player_stats[15] > 18) {
      float muz_x =
          player_stats[2] > 0 ? dest_x + dest_w - 4.0f : dest_x - 24.0f;
      draw_entity_tex(window, sprite, textures[34], muz_x,
                      dest_y + dest_h * 0.36f, 28.0f, 20.0f, flip);
    }
  }

  // 6. Laser Whip Overlay
  if (player_stats[17] > 0) {
    float whip_x =
        player_stats[2] > 0
            ? player_motion[0] + static_cast<float>(player_stats[0]) - cam_x
            : player_motion[0] - 120.0f - cam_x;
    draw_entity_tex(
        window, sprite, textures[44], whip_x, player_motion[1] + 10.0f, 120.0f,
        static_cast<float>(player_stats[1]) - 20.0f, player_stats[2] < 0);
  }
}

// ===========================================================================
// 9. Stage State, Persistence & UI Overlays
// ===========================================================================

const char *stage_name(int stage) {
  const char *names[5] = {"TUTORIAL - TRAINING GROUNDS",
                          "LEVEL 1 - THE CONSTRUCTION SITE",
                          "LEVEL 2 - THE SEWERS", "LEVEL 3 - CLIFFS AND JUNGLE",
                          "LEVEL X - GEL CARTEL STRONGHOLD"};
  return names[clamp_int(stage, 0, 4)];
}

const char *stage_objective(int stage) {
  const char *objs[5] = {"PRACTICE JUMPING, VINES, AND WEAPONS (J / Q).",
                         "CROSS THE GIRDERS AND REACH THE EXIT.",
                         "SURVIVE THE SEWERS AND FIND THE EXIT.",
                         "SWING THE VINES AND CROSS THE WATERFALLS.",
                         "DEFEAT THE FINAL GAUNTLET AND REACH THE EXIT."};
  return objs[clamp_int(stage, 0, 4)];
}

int stage_name_chars(int stage) {
  const int chars[5] = {27, 31, 20, 27, 31};
  return chars[clamp_int(stage, 0, 4)];
}

int stage_objective_chars(int stage) {
  const int chars[5] = {45, 37, 37, 41, 45};
  return chars[clamp_int(stage, 0, 4)];
}

void reset_entities(int enemy_ints[][10], int max_enemies, int shot_ints[][4],
                    int max_shots, int effect_ints[][4], int max_effects,
                    int pickup_ints[][2], int max_pickups) {
  for (int i = 0; i < max_enemies; i++) {
    enemy_ints[i][0] = 0;
    enemy_ints[i][2] = 0;
    enemy_ints[i][8] = 2;
  }
  for (int i = 0; i < max_shots; i++)
    shot_ints[i][0] = 0;
  for (int i = 0; i < max_effects; i++)
    effect_ints[i][0] = 0;
  for (int i = 0; i < max_pickups; i++)
    pickup_ints[i][0] = 0;
}

void reset_kill_history(int kill_tick_history[][32], int kill_history_next[],
                        int enemy_type_count, int history_size) {
  for (int i = 0; i < enemy_type_count; i++) {
    kill_history_next[i] = 0;
    for (int j = 0; j < history_size; j++)
      kill_tick_history[i][j] = -100000;
  }
}

bool prepare_stage(int new_stage, int game_info[], float player_motion[8],
                   int player_stats[28], char **&grid, int &level_columns,
                   int &level_rows, int *&tile_timer, int *&tile_state,
                   float &start_x, float &start_y, int &exit_col, int &exit_row,
                   float enemy_floats[][7], int enemy_ints[][10],
                   int max_enemies, int shot_ints[][4], int max_shots,
                   int effect_ints[][4], int max_effects, int pickup_ints[][2],
                   int max_pickups, const float enemy_type_settings[][14],
                   int enemy_type_count, int tile_size, int &message_kind,
                   unsigned int &rng_state) {
  reset_entities(enemy_ints, max_enemies, shot_ints, max_shots, effect_ints,
                 max_effects, pickup_ints, max_pickups);
  free_level(grid, level_columns, level_rows, tile_timer, tile_state);

  grid = load_level(new_stage, level_columns, level_rows, start_x, start_y,
                    exit_col, exit_row, tile_timer, tile_state, tile_size, 96);
  if (grid == nullptr)
    return false;

  spawn_map_enemies(grid, level_columns, level_rows, enemy_floats, enemy_ints,
                    max_enemies, enemy_type_settings, enemy_type_count,
                    tile_size, rng_state);

  // Level X final boss placement
  if (new_stage == 4 && enemy_type_count > 12) {
    float ts = static_cast<float>(tile_size);
    spawn_enemy(
        enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
        enemy_type_count, 12, static_cast<float>(level_columns - 4) * ts,
        static_cast<float>(level_rows - 2) * ts - enemy_type_settings[12][1],
        rng_state);
  }

  game_info[0] = 1;
  game_info[1] = new_stage;
  game_info[2] = 120;
  game_info[6] = 0;
  game_info[7] = 0;
  game_info[8] = 0;
  game_info[9] = 0;
  game_info[10] = 120;
  game_info[11] = 0;

  player_motion[0] = start_x;
  player_motion[1] = start_y;
  player_motion[2] = 0.0f;
  player_motion[3] = 0.0f;

  player_stats[0] = 54;
  player_stats[1] = 96;
  player_stats[2] = 1;
  player_stats[3] = '.';
  player_stats[4] = 0;
  player_stats[5] = 0;
  player_stats[6] = 0;
  player_stats[7] = 0;
  player_stats[8] = 100;
  player_stats[9] = 100;
  player_stats[10] = 90;
  player_stats[11] = 0;
  player_stats[12] = 10;
  player_stats[13] = 3;
  player_stats[14] = 0;
  player_stats[15] = 0;
  player_stats[16] = 0;
  player_stats[17] = 0;
  player_stats[18] = 0;
  player_stats[19] = -1;
  player_stats[20] = 210;

  message_kind = 0;
  return true;
}

bool load_game_assets(Texture textures[], int texture_count, Font &font,
                      bool &font_ready, bool &audio_enabled,
                      SoundBuffer sfx_buffers[], int max_sfx, Music &menu_music,
                      bool &menu_music_ok, Music &level_music,
                      bool &level_music_ok) {
  const char *primary_tex[47] = {"assets/backgrounds/level1.png",
                                 "assets/backgrounds/level2.png",
                                 "assets/backgrounds/level3.png",
                                 "assets/backgrounds/levelx.png",
                                 "assets/backgrounds/menu.png",
                                 "assets/tiles/level1.png",
                                 "assets/tiles/level2.png",
                                 "assets/tiles/level3.png",
                                 "assets/tiles/levelx.png",
                                 "assets/tiles/block1.png",
                                 "assets/sprites/enemies/spiked_crawler.png",
                                 "assets/sprites/enemies/blue_jumper.png",
                                 "assets/sprites/enemies/flying_insect.png",
                                 "assets/sprites/enemies/leopard.png",
                                 "assets/sprites/enemies/green_shooter.png",
                                 "assets/sprites/enemies/tribal_warrior.png",
                                 "assets/sprites/enemies/leaping_fish.png",
                                 "assets/sprites/enemies/brute.png",
                                 "assets/sprites/enemies/jack.png",
                                 "assets/sprites/enemies/sewer_rat.png",
                                 "assets/sprites/enemies/projectile_leaper.png",
                                 "assets/sprites/enemies/orb_boss.png",
                                 "assets/sprites/bosses/metal_tank.png",
                                 "assets/sprites/bosses/boss_humanoid.png",
                                 "assets/sprites/bosses/skeleton.png",
                                 "assets/sprites/bosses/minion.png",
                                 "assets/sprites/player/hart_sprite.png",
                                 "assets/sprites/player/hart_portrait.png",
                                 "assets/sprites/fx/bullet.png",
                                 "assets/sprites/fx/enemy_bolt.png",
                                 "assets/sprites/fx/fireball.png",
                                 "assets/sprites/fx/slime.png",
                                 "assets/sprites/fx/orb.png",
                                 "assets/sprites/fx/rocket.png",
                                 "assets/sprites/fx/muzzle.png",
                                 "assets/sprites/fx/explosion_0.png",
                                 "assets/sprites/fx/explosion_1.png",
                                 "assets/sprites/fx/explosion_2.png",
                                 "assets/sprites/fx/explosion_3.png",
                                 "assets/sprites/items/ammo.png",
                                 "assets/sprites/items/health.png",
                                 "assets/sprites/items/double_jump.png",
                                 "assets/sprites/items/rewind_token.png",
                                 "assets/sprites/items/time_dilation.png",
                                 "assets/sprites/ui/weapon_whip.png",
                                 "assets/sprites/ui/weapon_magnum.png",
                                 "assets/sprites/ui/weapon_grenade.png"};

  for (int i = 0; i < (texture_count < 47 ? texture_count : 47); i++) {
    if (!textures[i].loadFromFile(primary_tex[i])) {
      cout << "Could not load texture: " << primary_tex[i] << "\n";
    }
  }

  font_ready = font.loadFromFile("assets/fonts/PressStart2P-Regular.ttf");

  const char *sfx_paths[12] = {
      "assets/music/jump.wav",      "assets/music/whip.wav",
      "assets/music/shot.wav",      "assets/music/grenade.wav",
      "assets/music/explosion.wav", "assets/music/hit.wav",
      "assets/music/hurt.wav",      "assets/music/death.wav",
      "assets/music/pickup.wav",    "assets/music/clear.wav",
      "assets/music/menu.wav",      "assets/music/zap.wav"};

  audio_enabled = true;
  for (int i = 0; i < (max_sfx < 12 ? max_sfx : 12); i++) {
    if (!sfx_buffers[i].loadFromFile(sfx_paths[i]))
      audio_enabled = false;
  }

  menu_music_ok = menu_music.openFromFile("assets/music/music_menu.wav");
  if (menu_music_ok) {
    menu_music.setLoop(true);
    menu_music.setVolume(45.0f);
    menu_music.play();
  }
  level_music_ok = level_music.openFromFile("assets/music/music_level1.ogg");
  if (level_music_ok) {
    level_music.setLoop(true);
    level_music.setVolume(0.0f);
    level_music.play();
  }
  return true;
}

void update_music(bool in_menu, Music &menu_music, bool menu_music_ok,
                  Music &level_music, bool level_music_ok) {
  if (menu_music_ok)
    menu_music.setVolume(in_menu ? 45.0f : 0.0f);
  if (level_music_ok)
    level_music.setVolume(in_menu ? 0.0f : 40.0f);
}

void save_game_state(int slot, int stage, int score, int lives,
                     const float player_motion[8], int player_stats[28],
                     char **grid, int level_columns, int level_rows,
                     const float enemy_floats[][7], const int enemy_ints[][10],
                     int max_enemies) {
  if (slot < 0 || slot >= 3 || grid == nullptr)
    return;
  const char *SAVE_PATHS[3] = {"saves/save0.txt", "saves/save1.txt",
                               "saves/save2.txt"};
  ofstream out(SAVE_PATHS[slot]);
  if (!out.is_open())
    return;

  out << stage << " " << score << " " << lives << "\n";
  for (int i = 0; i < 8; i++)
    out << player_motion[i] << " ";
  out << "\n";
  for (int i = 0; i < 28; i++)
    out << player_stats[i] << " ";
  out << "\n" << level_columns << " " << level_rows << "\n";
  for (int r = 0; r < level_rows; r++) {
    for (int c = 0; c < level_columns; c++)
      out << grid[r][c];
    out << "\n";
  }
  out << max_enemies << "\n";
  for (int i = 0; i < max_enemies; i++) {
    for (int f = 0; f < 7; f++)
      out << enemy_floats[i][f] << " ";
    for (int f = 0; f < 10; f++)
      out << enemy_ints[i][f] << " ";
    out << "\n";
  }
}

bool load_game_state(int slot, int &stage, int &score, int &lives,
                     float player_motion[8], int player_stats[28], char **grid,
                     int level_columns, int level_rows, float enemy_floats[][7],
                     int enemy_ints[][10], int max_enemies) {
  if (slot < 0 || slot >= 3 || grid == nullptr)
    return false;
  const char *SAVE_PATHS[3] = {"saves/save0.txt", "saves/save1.txt",
                               "saves/save2.txt"};
  ifstream in(SAVE_PATHS[slot]);
  if (!in.is_open())
    return false;

  in >> stage >> score >> lives;
  for (int i = 0; i < 8; i++)
    in >> player_motion[i];
  for (int i = 0; i < 28; i++)
    in >> player_stats[i];

  int saved_cols = 0, saved_rows = 0;
  in >> saved_cols >> saved_rows;
  if (saved_cols != level_columns || saved_rows != level_rows)
    return false;

  for (int r = 0; r < level_rows; r++)
    for (int c = 0; c < level_columns; c++)
      in >> grid[r][c];

  int saved_max = 0;
  in >> saved_max;
  int limit = saved_max < max_enemies ? saved_max : max_enemies;
  for (int i = 0; i < limit; i++) {
    for (int f = 0; f < 7; f++)
      in >> enemy_floats[i][f];
    for (int f = 0; f < 10; f++)
      in >> enemy_ints[i][f];
  }
  return static_cast<bool>(in);
}

void add_leaderboard_entry(const char *name, int score) {
  const int MAX_ENTRIES = 7;
  int scores[MAX_ENTRIES];
  int count = read_leaderboard(scores, MAX_ENTRIES);
  int insert_at = count;
  for (int i = 0; i < count; i++) {
    if (score > scores[i]) {
      insert_at = i;
      break;
    }
  }
  if (insert_at >= MAX_ENTRIES)
    return;

  int new_count = count < MAX_ENTRIES ? count + 1 : MAX_ENTRIES;
  int merged[MAX_ENTRIES + 1] = {};
  for (int i = 0; i < count; i++)
    merged[i] = scores[i];
  for (int i = new_count; i >= insert_at + 1; i--)
    merged[i] = merged[i - 1];
  merged[insert_at] = score;

  ofstream out("saves/leaderboard.txt");
  if (!out.is_open())
    return;
  for (int i = 0; i < new_count; i++) {
    out << ((merged[i] == score && i == insert_at) ? name : "HART") << " "
        << merged[i] << "\n";
  }
}

int read_leaderboard(int scores[], int max_entries) {
  ifstream in("saves/leaderboard.txt");
  if (!in.is_open())
    return 0;
  int count = 0, value = 0;
  char name[64];
  while (count < max_entries && in >> name >> value) {
    scores[count++] = value;
  }
  return count;
}

void draw_hud_and_overlays(RenderWindow &window, Text &ui_text, bool font_ready,
                           const int game_info[], const int player_stats[28],
                           int message_kind, int screen_w, int screen_h,
                           int ticks_per_sec) {
  const unsigned int S = 14, SB = 16, SBIG = 24;
  const float GAP = 8.0f, MARGIN = 24.0f;
  const float sw = static_cast<float>(screen_w),
              sh = static_cast<float>(screen_h);

  int hp = player_stats[8];
  Color hp_color = hp > 30 ? Color::Green : Color::Red;
  float hs = static_cast<float>(S);

  draw_text(window, ui_text, font_ready, "HP", MARGIN, 20.0f, S, hp_color);
  float pen_x = draw_number(window, ui_text, font_ready, hp,
                            MARGIN + 2.0f * hs + GAP, 20.0f, S, hp_color);
  draw_text(window, ui_text, font_ready, "/", pen_x + GAP, 20.0f, S, hp_color);
  draw_number(window, ui_text, font_ready, 100, pen_x + 2.0f * GAP + hs, 20.0f,
              S, hp_color);

  float score_x = max_float(MARGIN, sw - MARGIN - 15.0f * hs - GAP);
  draw_text(window, ui_text, font_ready, "SCORE", score_x, 20.0f, S,
            Color::Yellow);
  draw_number(window, ui_text, font_ready, game_info[3],
              score_x + 5.0f * hs + GAP, 20.0f, S, Color::Yellow);

  const char *weapon_name =
      player_stats[11] == 1
          ? ".44 MAGNUM"
          : (player_stats[11] == 2 ? "GRENADE" : "LASER WHIP");
  draw_text(window, ui_text, font_ready, weapon_name, MARGIN, 48.0f, S,
            Color::Cyan);

  float as = static_cast<float>(SB);
  draw_text(window, ui_text, font_ready, "AMMO", MARGIN, 78.0f, SB,
            Color::White);
  pen_x = draw_number(window, ui_text, font_ready, player_stats[12],
                      MARGIN + 4.0f * as + GAP, 78.0f, SB, Color::White);
  draw_text(window, ui_text, font_ready, "/", pen_x + GAP, 78.0f, SB,
            Color::White);
  draw_number(window, ui_text, font_ready, 10, pen_x + 2.0f * GAP + as, 78.0f,
              SB, Color::White);
  float gren_x = pen_x + 3.0f * as + 3.0f * GAP;
  draw_text(window, ui_text, font_ready, "GRENADES", gren_x, 78.0f, SB,
            Color::White);
  draw_number(window, ui_text, font_ready, player_stats[13],
              gren_x + 8.0f * as + GAP, 78.0f, SB, Color::White);

  float bottom_y = sh - 28.0f;
  draw_text(window, ui_text, font_ready, stage_name(game_info[1]), MARGIN,
            bottom_y, S, Color::White);
  float time_x = sw - MARGIN - 8.0f * hs;
  draw_text(window, ui_text, font_ready, "TIME", time_x, bottom_y, S,
            Color::White);
  draw_number(window, ui_text, font_ready, game_info[6] / ticks_per_sec,
              time_x + 4.0f * hs + GAP, bottom_y, S, Color::White);

  if (game_info[10] > 0) {
    if (message_kind == 1) {
      draw_text_center(window, ui_text, font_ready, "LEVEL CLEAR", 11, 150.0f,
                       SB, Color::Yellow, screen_w);
    } else {
      draw_text_center(window, ui_text, font_ready, stage_name(game_info[1]),
                       stage_name_chars(game_info[1]), 150.0f, SB,
                       Color::Yellow, screen_w);
    }
  }

  int state = game_info[0];
  if (state == 1) {
    draw_text_center(window, ui_text, font_ready, stage_name(game_info[1]),
                     stage_name_chars(game_info[1]), 270.0f, SBIG,
                     Color::Yellow, screen_w);
    draw_text_center(window, ui_text, font_ready, stage_objective(game_info[1]),
                     stage_objective_chars(game_info[1]), 340.0f, S,
                     Color::White, screen_w);
    draw_text_center(window, ui_text, font_ready, "GET READY", 9, 410.0f, S,
                     Color::Cyan, screen_w);
  } else if (state == 3) {
    draw_text_center(window, ui_text, font_ready, "LEVEL CLEAR", 11, 300.0f,
                     SBIG, Color::Yellow, screen_w);
    draw_text(window, ui_text, font_ready, "SCORE", sw * 0.5f - 80.0f, 380.0f,
              S, Color::White);
    draw_number(window, ui_text, font_ready, game_info[3], sw * 0.5f + GAP,
                380.0f, S, Color::White);
  } else if (state == 4) {
    draw_text_center(window, ui_text, font_ready, "YOU DIED", 8, 300.0f, SBIG,
                     Color::Red, screen_w);
    draw_text_center(window, ui_text, font_ready, "PRESS SPACE TO RETRY", 20,
                     390.0f, S, Color::White, screen_w);
  } else if (state == 5) {
    draw_text_center(window, ui_text, font_ready, "VICTORY", 7, 250.0f, SBIG,
                     Color::Yellow, screen_w);
    float fx = sw * 0.5f - 5.5f * hs;
    draw_text(window, ui_text, font_ready, "FINAL SCORE", fx, 340.0f, S,
              Color::White);
    draw_number(window, ui_text, font_ready, game_info[3],
                fx + 11.0f * hs + GAP, 340.0f, S, Color::White);
  }
}

void draw_menu_screen(RenderWindow &window, Sprite &sprite, Texture textures[],
                      int max_textures, Text &ui_text, bool font_ready,
                      int screen_w, int screen_h) {
  if (max_textures > 4 && textures[4].getSize().x != 0) {
    draw_entity_tex(window, sprite, textures[4], 0.0f, 0.0f,
                    static_cast<float>(screen_w), static_cast<float>(screen_h),
                    false);
  }
  draw_text_center(window, ui_text, font_ready, "VICE: PROJECT DOOM", 18, 90.0f,
                   24, Color::Yellow, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "DETECTIVE QUINN HART VS THE GEL CARTEL", 38, 160.0f, 16,
                   Color::Cyan, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "ARROWS / WASD  -  MOVE, CLIMB, CROUCH", 37, 250.0f, 14,
                   Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready, "SPACE  -  JUMP", 14, 285.0f,
                   14, Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "J / Z / K / F  -  ATTACK (WHIP / MAGNUM / GRENADE)", 50,
                   320.0f, 14, Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready, "Q / X / TAB  -  SWITCH WEAPON",
                   29, 355.0f, 14, Color::White, screen_w);
  draw_text_center(
      window, ui_text, font_ready,
      "STAGE SELECT: [T] TUTORIAL  [1] LVL1  [2] LVL2  [3] LVL3  [X] LVL X", 67,
      425.0f, 12, Color::Green, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "PRESS SPACE TO START (TUTORIAL -> LEVEL 1-3 -> LEVEL X)",
                   55, 620.0f, 14, Color::Yellow, screen_w);
}
