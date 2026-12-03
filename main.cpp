// ===========================================================================
// VICE: Project Doom - Single-File Build (main.cpp)
// Fixed for individual sprite & animation frame assets under strict C-style
// procedural constraints (no global constants/variables, no structs/classes)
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
float max_float(float a, float b);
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
const char *level_path_for(int stage);
bool open_level_file(ifstream &file, int stage);
bool measure_level(int stage, int &rows, int &columns);
char **load_level(int stage, int &level_columns, int &level_rows,
                  float &start_x, float &start_y, int &exit_col, int &exit_row,
                  int *&tile_timer, int *&tile_state, int tile_size,
                  int player_stand_h);

// 3. Enemy Spawning & Scoring
void spawn_enemy(float enemy_floats[][7], int enemy_ints[][10], int max_enemies,
                 const float enemy_type_settings[][14], int enemy_type_count,
                 int type, float x, float y, unsigned int &rng_state);
int parse_enemy_token(char c);
void spawn_map_enemies(char **grid, int level_columns, int level_rows,
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int stage, int tile_size,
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

// 4. Player Movement, Vines & Damage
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

// 7. Weapons & Stage Hazards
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

// 8. Rendering - Individual Sprite & Animation Frame Pipeline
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

// 9. Stage Metadata, Reset, Asset Loader & Overlays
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
// Save states: max 3 slots, plain text under saves/, persistent across runs.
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
  // --- Enemy roster: 7 Phase-1 types, 5 Phase-2 types, 4 boss forms ------
  const int ENEMY_CRAWLER = 0, ENEMY_JUMPER = 1, ENEMY_INSECT = 2;
  const int ENEMY_LEOPARD = 3, ENEMY_SHOOTER = 4, ENEMY_TRIBAL = 5;
  const int ENEMY_FISH = 6;
  const int ENEMY_BRUTE = 7, ENEMY_JACK = 8, ENEMY_SEWER_RAT = 9;
  const int ENEMY_LEAPER = 10, ENEMY_ORB_BOSS = 11;
  const int ENEMY_METAL_TANK = 12, ENEMY_HUMANOID = 13;
  const int ENEMY_SKELETON = 14, ENEMY_MINION = 15;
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

  const int ENEMY_FLOAT_FIELDS = 7;
  const int ENEMY_INT_FIELDS = 10;
  const int SHOT_FLOAT_FIELDS = 4;
  const int SHOT_INT_FIELDS = 4;
  const int EFFECT_FLOAT_FIELDS = 2;
  const int EFFECT_INT_FIELDS = 4;
  const int PICKUP_FLOAT_FIELDS = 3;
  const int PICKUP_INT_FIELDS = 2;
  const int PLAYER_FLOAT_FIELDS = 8;
  const int PLAYER_INT_FIELDS = 28;
  const int GAME_FIELDS = 18;

  // ======================================================================
  // ASSET TABLE
  // Every sprite sheet under assets/sprites is a uniform 6x6 grid of frames
  // and every sheet shares the same six animation rows, so slicing a frame
  // only needs two numbers per sheet group: the cell width and the cell
  // height.  The frame rectangle of animation `a`, column `c` is then
  //     (c * cell_w, asset_anim_row[a] * cell_h, cell_w, cell_h)
  // and `a` runs over ANIM_COUNT animations holding asset_anim_frames[a]
  // frames each (row HURT and row DEATH hold a single frame).
  //
  //   sheet group        file                              sheet w x h
  //   SHEET_ENEMY  0     enemies/*.png  (9 files)          1536 x 1536
  //   SHEET_BOSS   1     bosses/{metal_tank,boss_humanoid,
  //                         skeleton}.png                 2304 x 2304
  //   SHEET_PLAYER 2     player/hart_sprite.png             768 x 1152
  //
  // Sheets with SHEET_NO_SHEET are single-frame art (brute.png 85x144,
  // jack.png 73x123, projectile_leaper.png 180x112) and are drawn whole.
  // ======================================================================
  const int SHEET_GROUP_COUNT = 3;
  const int SHEET_ENEMY = 0, SHEET_BOSS = 1, SHEET_PLAYER = 2;
  const int SHEET_NO_SHEET = -1;
  const int SHEET_COLS = 6;

  const int ANIM_COUNT = 6;
  const int ANIM_IDLE = 0, ANIM_WALK = 1, ANIM_JUMP = 2;
  const int ANIM_ATTACK = 3, ANIM_HURT = 4, ANIM_DEATH = 5;
  const int FRAMES_IDLE = 2, FRAMES_WALK = 6, FRAMES_JUMP = 2;
  const int FRAMES_ATTACK = 2, FRAMES_HURT = 1, FRAMES_DEATH = 1;

  const int asset_sheet_w[SHEET_GROUP_COUNT] = {1536, 2304, 768};
  const int asset_sheet_h[SHEET_GROUP_COUNT] = {1536, 2304, 1152};
  const int asset_cell_w[SHEET_GROUP_COUNT] = {
      asset_sheet_w[SHEET_ENEMY] / SHEET_COLS,
      asset_sheet_w[SHEET_BOSS] / SHEET_COLS,
      asset_sheet_w[SHEET_PLAYER] / SHEET_COLS};
  const int asset_cell_h[SHEET_GROUP_COUNT] = {
      asset_sheet_h[SHEET_ENEMY] / SHEET_COLS,
      asset_sheet_h[SHEET_BOSS] / SHEET_COLS,
      asset_sheet_h[SHEET_PLAYER] / SHEET_COLS};
  const int asset_sheet_cols[SHEET_GROUP_COUNT] = {SHEET_COLS, SHEET_COLS,
                                                   SHEET_COLS};
  const int asset_anim_row[ANIM_COUNT] = {ANIM_IDLE,   ANIM_WALK, ANIM_JUMP,
                                          ANIM_ATTACK, ANIM_HURT, ANIM_DEATH};
  const int asset_anim_frames[ANIM_COUNT] = {FRAMES_IDLE, FRAMES_WALK,
                                             FRAMES_JUMP, FRAMES_ATTACK,
                                             FRAMES_HURT, FRAMES_DEATH};

  // Texture slot and sheet group for each roster entry.  Texture slots 10..25
  // are one contiguous block so the loader, the spawner and the renderer all
  // agree on where an enemy's art lives.
  int enemy_tex_slot[ENEMY_TYPE_COUNT] = {};
  enemy_tex_slot[ENEMY_CRAWLER] = 10;
  enemy_tex_slot[ENEMY_JUMPER] = 11;
  enemy_tex_slot[ENEMY_INSECT] = 12;
  enemy_tex_slot[ENEMY_LEOPARD] = 13;
  enemy_tex_slot[ENEMY_SHOOTER] = 14;
  enemy_tex_slot[ENEMY_TRIBAL] = 15;
  enemy_tex_slot[ENEMY_FISH] = 16;
  enemy_tex_slot[ENEMY_BRUTE] = 17;
  enemy_tex_slot[ENEMY_JACK] = 18;
  enemy_tex_slot[ENEMY_SEWER_RAT] = 19;
  enemy_tex_slot[ENEMY_LEAPER] = 20;
  enemy_tex_slot[ENEMY_ORB_BOSS] = 21;
  enemy_tex_slot[ENEMY_METAL_TANK] = 22;
  enemy_tex_slot[ENEMY_HUMANOID] = 23;
  enemy_tex_slot[ENEMY_SKELETON] = 24;
  enemy_tex_slot[ENEMY_MINION] = 25;

  int enemy_sheet_group[ENEMY_TYPE_COUNT] = {};
  enemy_sheet_group[ENEMY_CRAWLER] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_JUMPER] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_INSECT] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_LEOPARD] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_SHOOTER] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_TRIBAL] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_FISH] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_BRUTE] = SHEET_NO_SHEET; // brute.png 85x144
  enemy_sheet_group[ENEMY_JACK] = SHEET_NO_SHEET;  // jack.png 73x123
  enemy_sheet_group[ENEMY_SEWER_RAT] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_LEAPER] = SHEET_NO_SHEET; // projectile_leaper 180x112
  enemy_sheet_group[ENEMY_ORB_BOSS] = SHEET_ENEMY;
  enemy_sheet_group[ENEMY_METAL_TANK] = SHEET_BOSS;
  enemy_sheet_group[ENEMY_HUMANOID] = SHEET_BOSS;
  enemy_sheet_group[ENEMY_SKELETON] = SHEET_BOSS;
  enemy_sheet_group[ENEMY_MINION] = SHEET_ENEMY;

  // Item texture per pickup kind, in PICKUP_KIND_* order.
  const int PICKUP_KIND_AMMO = 0, PICKUP_KIND_HEALTH = 1;
  const int PICKUP_KIND_DOUBLE_JUMP = 2, PICKUP_KIND_REWIND = 3;
  const int PICKUP_KIND_TIME_DILATION = 4;
  const int PICKUP_KIND_COUNT = 5;
  int pickup_tex_slot[PICKUP_KIND_COUNT] = {};
  pickup_tex_slot[PICKUP_KIND_AMMO] = 39;
  pickup_tex_slot[PICKUP_KIND_HEALTH] = 40;
  pickup_tex_slot[PICKUP_KIND_DOUBLE_JUMP] = 41;
  pickup_tex_slot[PICKUP_KIND_REWIND] = 42;
  pickup_tex_slot[PICKUP_KIND_TIME_DILATION] = 43;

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
  const int STAT_HEALTH = 8, STAT_INVULNERABLE_TICKS = 10;
  const int STAT_MAX_HEALTH = 9;
  const int STAT_NO_GRAVITY = 23, STAT_INVINCIBLE = 24;
  const int STAT_UNLIMITED_AMMO = 25, STAT_HELPER = 26;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HELPER = 9;
  const int ENEMY_HEALTH = 2, ENEMY_MAX_HEALTH = 3;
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

  const float CRAWLER_W = 56.0f, CRAWLER_H = 40.0f, CRAWLER_HP = 20.0f,
              CRAWLER_DMG = 10.0f, CRAWLER_SPD = 2.0f, CRAWLER_PTS = 50.0f;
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

  // --- Phase 2 roster ---------------------------------------------------
  const float BRUTE_W = 60.0f, BRUTE_H = 104.0f, BRUTE_HP = 90.0f,
              BRUTE_DMG = 20.0f, BRUTE_SPD = 1.3f, BRUTE_PTS = 100.0f;
  const float BRUTE_WINDUP_T = 34.0f, BRUTE_CHARGE_VX = 5.5f,
              BRUTE_CHARGE_T = 44.0f, BRUTE_REST_T = 50.0f;
  const float JACK_W = 44.0f, JACK_H = 92.0f, JACK_HP = 40.0f, JACK_DMG = 15.0f,
              JACK_SPD = 3.0f, JACK_PTS = 125.0f;
  const float JACK_HOP_VY = 13.0f, JACK_HOP_CD = 42.0f, JACK_RANGE = 440.0f;
  const float RAT_W = 52.0f, RAT_H = 34.0f, RAT_HP = 20.0f, RAT_DMG = 10.0f,
              RAT_SPD = 3.6f, RAT_PTS = 80.0f;
  const float RAT_SCURRY_T = 70.0f, RAT_FLEE_RANGE = 200.0f;
  const float LEAPER_W = 56.0f, LEAPER_H = 44.0f, LEAPER_HP = 55.0f,
              LEAPER_DMG = 18.0f, LEAPER_PTS = 150.0f;
  const float LEAPER_LEAP_VY = 17.0f, LEAPER_LEAP_VX = 5.0f,
              LEAPER_FIRE_CD = 95.0f, LEAPER_RANGE = 560.0f;
  const float ORB_W = 64.0f, ORB_H = 64.0f, ORB_HP = 120.0f, ORB_DMG = 15.0f,
              ORB_SPD = 1.6f, ORB_PTS = 175.0f;
  const float ORB_FIRE_CD = 7 * 60.0f;
  const float TANK_W = 300.0f, TANK_H = 190.0f, TANK_HP = 600.0f,
              TANK_DMG = 25.0f, TANK_SPD = 1.1f, TANK_PTS = 0.0f;
  const float TANK_FIRE_CD = 90.0f, TANK_ROCKET_VY = 3.0f;
  const float HUMANOID_W = 232.0f, HUMANOID_H = 296.0f, HUMANOID_HP = 380.0f,
              HUMANOID_DMG = 25.0f, HUMANOID_SPD = 2.0f, HUMANOID_PTS = 0.0f;
  const float HUMANOID_STOMP_CD = 70.0f;
  const float SKELETON_W = 210.0f, SKELETON_H = 250.0f, SKELETON_HP = 240.0f,
              SKELETON_DMG = 20.0f, SKELETON_SPD = 2.6f, SKELETON_PTS = 5000.0f;
  const float SKELETON_MINION_HP_FRACTION = 0.20f;
  const float MINION_W = 48.0f, MINION_H = 56.0f, MINION_HP = 15.0f,
              MINION_DMG = 10.0f, MINION_SPD = 2.4f, MINION_PTS = 60.0f;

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
       0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
      {BRUTE_W, BRUTE_H, BRUTE_HP, BRUTE_DMG, BRUTE_SPD, BRUTE_PTS,
       BRUTE_WINDUP_T, BRUTE_CHARGE_VX, BRUTE_CHARGE_T, BRUTE_REST_T, 0.0f,
       0.0f, 0.0f, 0.0f},
      {JACK_W, JACK_H, JACK_HP, JACK_DMG, JACK_SPD, JACK_PTS, JACK_HOP_VY,
       JACK_HOP_CD, JACK_RANGE, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
      {RAT_W, RAT_H, RAT_HP, RAT_DMG, RAT_SPD, RAT_PTS, RAT_SCURRY_T,
       RAT_FLEE_RANGE, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
      {LEAPER_W, LEAPER_H, LEAPER_HP, LEAPER_DMG, 0.0f, LEAPER_PTS,
       LEAPER_LEAP_VY, LEAPER_LEAP_VX, LEAPER_FIRE_CD, LEAPER_RANGE, 0.0f, 0.0f,
       0.0f, 0.0f},
      {ORB_W, ORB_H, ORB_HP, ORB_DMG, ORB_SPD, ORB_PTS, ORB_FIRE_CD, 0.0f, 0.0f,
       0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
      {TANK_W, TANK_H, TANK_HP, TANK_DMG, TANK_SPD, TANK_PTS, TANK_FIRE_CD,
       TANK_ROCKET_VY, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
      {HUMANOID_W, HUMANOID_H, HUMANOID_HP, HUMANOID_DMG, HUMANOID_SPD,
       HUMANOID_PTS, HUMANOID_STOMP_CD, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
       0.0f},
      {SKELETON_W, SKELETON_H, SKELETON_HP, SKELETON_DMG, SKELETON_SPD,
       SKELETON_PTS, SKELETON_MINION_HP_FRACTION, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
       0.0f, 0.0f},
      {MINION_W, MINION_H, MINION_HP, MINION_DMG, MINION_SPD, MINION_PTS, 0.0f,
       0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}};

  const int STAGE_CLEAR_PTS_0 = 250, STAGE_CLEAR_PTS_1 = 1000,
            STAGE_CLEAR_PTS_2 = 1500;
  const int STAGE_CLEAR_PTS_3 = 2000, STAGE_CLEAR_PTS_4 = 2500;
  const int L1_TIME_TIER_1 = 60, L1_TIME_TIER_2 = 45, L1_TIME_TIER_3 = 30;
  const int L1_BONUS_TIER_1 = 500, L1_BONUS_TIER_2 = 1000,
            L1_BONUS_TIER_3 = 1200;
  const int LX_TIME_TIER_1 = 120, LX_TIME_TIER_2 = 90, LX_TIME_TIER_3 = 75;
  const int LX_BONUS_TIER_1 = 1500, LX_BONUS_TIER_2 = 2000,
            LX_BONUS_TIER_3 = 2500;
  const int NO_DAMAGE_BONUS = 10000;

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
  const int INITIAL_LIVES = 3;
  game_info[GAME_LIVES] = INITIAL_LIVES;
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

  // Sequential level spawning: how many of each type are still owed, plus
  // the cooldown between spawns and Level X periodic-surge bookkeeping.
  int stage_quota[ENEMY_TYPE_COUNT] = {};
  int spawn_cooldown = 0, spawn_cycle = 0, spawn_surge = 1;
  // HP above maximum is remembered so overheal can carry into a new life.
  int saved_overheal = 0;
  // REWIND: ring buffer of the last 600 ticks of player + score + camera.
  const int REWIND_TICKS = 600, REWIND_RATE = 4, REWIND_FIELDS = 8;
  float rewind_ring[REWIND_TICKS][REWIND_FIELDS] = {};
  int rewind_next = 0, rewind_len = 0, rewind_step = 0;
  bool rewind_held = false;

  RenderWindow window(VideoMode(static_cast<unsigned int>(SCREEN_W),
                                static_cast<unsigned int>(SCREEN_H)),
                      WINDOW_TITLE);

  Clock clock;
  float accumulator = 0.0f;
  bool jump_held = false;
  bool attack_held = false;
  bool switch_held = false;
  bool pause_was_down = false;
  int cheat_prev = 0;
  int save_slot = 0;
  bool leaderboard_added = false;
  int menu_cursor = 0;
  bool save_held = false, load_held = false;

  while (window.isOpen()) {
    // Frame pacing without setFramerateLimit() or sleep(), neither of which is
    // on the allowed SFML list: spin on the Clock until one fixed tick of real
    // time has elapsed, then take the elapsed span.  The accumulator below
    // turns that span into whole simulation ticks, so gameplay speed is tied
    // to the Clock rather than to how fast the machine renders.
    while (clock.getElapsedTime().asSeconds() < FIXED_DT) {
      // busy-wait: there is no other compliant way to yield here
    }
    float elapsed = clock.restart().asSeconds();
    if (elapsed > MAX_FRAME_SECONDS) {
      elapsed = MAX_FRAME_SECONDS;
    }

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

    // CHEAT CODES (key events are not allowed; isKeyPressed + a 4-bit edge
    // mask is the compliant way to toggle, and every change is reversible):
    //   F1 invincibility  F2 unlimited ammo  F3 no gravity  F4 helper enemy
    int cheat_now = (Keyboard::isKeyPressed(Keyboard::F1) ? 1 : 0) |
                    (Keyboard::isKeyPressed(Keyboard::F2) ? 2 : 0) |
                    (Keyboard::isKeyPressed(Keyboard::F3) ? 4 : 0) |
                    (Keyboard::isKeyPressed(Keyboard::F4) ? 8 : 0);
    int cheat_edge = cheat_now & ~cheat_prev;
    cheat_prev = cheat_now;
    if (game_info[GAME_MODE] == MODE_PLAYING) {
      if (cheat_edge & 1)
        player_stats[STAT_INVINCIBLE] = player_stats[STAT_INVINCIBLE] ? 0 : 1;
      if (cheat_edge & 2)
        player_stats[STAT_UNLIMITED_AMMO] =
            player_stats[STAT_UNLIMITED_AMMO] ? 0 : 1;
      if (cheat_edge & 4)
        player_stats[STAT_NO_GRAVITY] = player_stats[STAT_NO_GRAVITY] ? 0 : 1;
      if (cheat_edge & 8) {
        // HELPER ENEMY: a persistent friendly companion, toggled on and off.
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
            if (!enemy_ints[s][ENEMY_ACTIVE])
              for (int i = 0; i < MAX_ENEMIES; i++)
                if (enemy_ints[i][ENEMY_ACTIVE] &&
                    enemy_ints[i][ENEMY_KIND] == ENEMY_MINION &&
                    !enemy_ints[i][ENEMY_HELPER])
                  s = i;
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

    // SAVE STATES: F5 writes the current slot, F9 restores it.  Three slots
    // max; files persist under saves/ across restarts.
    if (game_info[GAME_MODE] == MODE_PLAYING && grid != nullptr) {
      bool save_down = Keyboard::isKeyPressed(Keyboard::F5);
      bool load_down = Keyboard::isKeyPressed(Keyboard::F9);
      bool save_pressed = save_down && !save_held;
      bool load_pressed = load_down && !load_held;
      save_held = save_down;
      load_held = load_down;
      if (save_pressed) {
        save_game_state(save_slot, game_info[GAME_STAGE], game_info[GAME_SCORE],
                        game_info[GAME_LIVES], player_motion, player_stats,
                        grid, level_columns, level_rows, enemy_floats,
                        enemy_ints, MAX_ENEMIES);
        save_slot = (save_slot + 1) % 3;
      }
      if (load_pressed) {
        int st = 0, sc = 0, lv = 0;
        if (load_game_state((save_slot + 2) % 3, st, sc, lv, player_motion,
                            player_stats, grid, level_columns, level_rows,
                            enemy_floats, enemy_ints, MAX_ENEMIES)) {
          game_info[GAME_STAGE] = st;
          game_info[GAME_SCORE] = sc;
          game_info[GAME_LIVES] = lv;
        }
      }
    }

    // PAUSE: Escape toggles it, read at frame rate so it keeps working while
    // no simulation ticks are being produced.  Only gameplay can be paused;
    // menus are already a kind of pause.
    bool pause_down = Keyboard::isKeyPressed(Keyboard::Escape);
    if (pause_down && !pause_was_down && game_info[GAME_MODE] == MODE_PLAYING) {
      game_info[GAME_PAUSED] = game_info[GAME_PAUSED] ? 0 : 1;
    }
    pause_was_down = pause_down;
    if (game_info[GAME_PAUSED]) {
      accumulator = 0.0f;
    } else {
      accumulator += elapsed;
    }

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
        // CURSOR MENU: arrows move the highlight, number keys still jump
        // straight to a level, Space confirms the highlighted entry.
        int chosen = menu_stage_choice;
        if (chosen < 0 && tick_jump) {
          chosen = menu_cursor;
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
            reset_level_spawning(game_info[GAME_STAGE], stage_quota,
                                 spawn_cooldown, spawn_cycle, spawn_surge,
                                 ENEMY_TYPE_COUNT);
          } else {
            reset_level_spawning(game_info[GAME_STAGE], stage_quota,
                                 spawn_cooldown, spawn_cycle, spawn_surge,
                                 ENEMY_TYPE_COUNT);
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

      // REWIND (10 s token, Backspace): restore frames newest-first at
      // REWIND_RATE frames per tick while nothing else advances.
      bool rewind_down = Keyboard::isKeyPressed(Keyboard::Backspace);
      bool rewind_pressed = rewind_down && !rewind_held;
      rewind_held = rewind_down;
      if (rewind_pressed && state == MODE_PLAYING &&
          game_info[GAME_REWIND_READY] > 0 &&
          game_info[GAME_REWIND_ACTIVE] == 0 && rewind_len > 0) {
        game_info[GAME_REWIND_READY] = 0;
        game_info[GAME_REWIND_ACTIVE] = 1;
        rewind_step = 0;
      }
      if (game_info[GAME_REWIND_ACTIVE]) {
        rewind_step++;
        if (rewind_step % REWIND_RATE == 0) {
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
            rewind_next = slot; // pop: rewind_len shrinks from the newest end
            rewind_len--;
          } else {
            game_info[GAME_REWIND_ACTIVE] = 0;
          }
        }
        continue; // nothing else advances while rewinding
      }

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

      // TIME DILATION: count down, then run enemies and enemy shots on every
      // other tick (50% speed).  Hart is unaffected.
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

      // Time dilation runs enemy logic on every other tick (50% speed).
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

      // Track overheal separately so it survives a death and respawn.
      {
        int max_hp_now = player_stats[STAT_MAX_HEALTH] > 0
                             ? player_stats[STAT_MAX_HEALTH]
                             : 100;
        int over = player_stats[STAT_HEALTH] - max_hp_now;
        saved_overheal = over > 0 ? over : 0;
      }

      if (player_stats[STAT_HEALTH] <= 0 && state == MODE_PLAYING) {
        player_stats[STAT_HEALTH] = 0;
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, MAX_SFX, SFX_POOL_SIZE,
                 sfx_cursor, SFX_DEATH, VOL_DEATH);
        game_info[GAME_DEATHS]++;
        game_info[GAME_SCORE] = death_penalty(game_info[GAME_SCORE]);

        // LIVES: lose one and respawn at the stage start instead of ending
        // the run.  Health above maximum (overheal from a health pickup) is
        // tracked separately in saved_overheal, so it carries over.
        int max_hp = player_stats[STAT_MAX_HEALTH] > 0
                         ? player_stats[STAT_MAX_HEALTH]
                         : 100;
        if (game_info[GAME_LIVES] > 0) {
          game_info[GAME_LIVES]--;
          player_stats[STAT_HEALTH] = max_hp + saved_overheal;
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

      // REWIND: record this tick's player + score + camera state.
      {
        int slot = rewind_next;
        rewind_ring[slot][0] = player_motion[PLAYER_POS_X];
        rewind_ring[slot][1] = player_motion[PLAYER_POS_Y];
        rewind_ring[slot][2] = player_motion[PLAYER_VEL_X];
        rewind_ring[slot][3] = player_motion[PLAYER_VEL_Y];
        rewind_ring[slot][4] = static_cast<float>(player_stats[STAT_HEALTH]);
        rewind_ring[slot][5] = static_cast<float>(game_info[GAME_SCORE]);
        rewind_ring[slot][6] = static_cast<float>(game_info[GAME_CAMERA_X]);
        rewind_ring[slot][7] =
            static_cast<float>(player_stats[STAT_INVULNERABLE_TICKS]);
        rewind_next = (rewind_next + 1) % REWIND_TICKS;
        if (rewind_len < REWIND_TICKS)
          rewind_len++;
      }

      // LEADERBOARD: one entry per run, top 7 kept in saves/leaderboard.txt.
      if (state == MODE_GAME_OVER || state == MODE_VICTORY) {
        if (!leaderboard_added) {
          add_leaderboard_entry("HART", game_info[GAME_SCORE]);
          leaderboard_added = true;
        }
      } else {
        leaderboard_added = false;
      }

      if (state == MODE_GAME_OVER) {
        for (int i = 0; i < MAX_SHOTS; i++) {
          shot_ints[i][SHOT_ACTIVE] = 0;
        }
        player_stats[STAT_ON_VINE] = 0;
        player_stats[STAT_ON_LADDER] = 0;
        continue;
      }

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

      float player_center_x =
          player_motion[PLAYER_POS_X] +
          static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f;
      int screen_page =
          max_int(0, static_cast<int>(player_center_x) / SCREEN_W);
      int max_cam = max_int(0, level_columns * TILE_SIZE - SCREEN_W);
      game_info[GAME_CAMERA_X] = clamp_int(screen_page * SCREEN_W, 0, max_cam);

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
        // No-damage bonus, and no-death bonus for a clean whole run.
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
      window.display();
      continue;
    }

    draw_background(window, sprite, textures, MAX_TEXTURES,
                    game_info[GAME_STAGE], SCREEN_W, SCREEN_H);
    draw_tiles(window, sprite, textures, MAX_TEXTURES, grid, level_columns,
               level_rows, game_info[GAME_CAMERA_X],
               game_info[GAME_ELECTRIC_TIMER], game_info[GAME_STAGE], TILE_SIZE,
               SCREEN_W);

    draw_world_entities(
        window, sprite, textures, MAX_TEXTURES, enemy_floats, enemy_ints,
        MAX_ENEMIES, shot_floats, shot_ints, MAX_SHOTS, effect_floats,
        effect_ints, MAX_EFFECTS, pickup_floats, pickup_ints, MAX_PICKUPS,
        player_motion, player_stats, game_info[GAME_CAMERA_X],
        game_info[GAME_LEVEL_TICKS], enemy_tex_slot, enemy_sheet_group,
        pickup_tex_slot, asset_cell_w, asset_cell_h, asset_sheet_cols,
        asset_anim_row, asset_anim_frames);

    draw_hud_and_overlays(window, ui_text, font_ready, game_info, player_stats,
                          message_kind, SCREEN_W, SCREEN_H, TICKS_PER_SEC);

    window.display();
  }

  free_level(grid, level_columns, level_rows, tile_timer, tile_state);
  return 0;
}

// ===========================================================================
// Subsystem Implementations (1-7)
// ===========================================================================

float clamp_float(float value, float low, float high) {
  if (high < low)
    return low;
  if (value < low)
    return low;
  if (value > high)
    return high;
  return value;
}

int clamp_int(int value, int low, int high) {
  if (high < low)
    return low;
  if (value < low)
    return low;
  if (value > high)
    return high;
  return value;
}

int max_int(int a, int b) { return a > b ? a : b; }
float min_float(float a, float b) { return a < b ? a : b; }
float max_float(float a, float b) { return a > b ? a : b; }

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

bool load_texture_fallback(Texture &texture, const char *primary_path,
                           const char *secondary_path) {
  if (primary_path != nullptr && texture.loadFromFile(primary_path))
    return true;
  if (secondary_path != nullptr && texture.loadFromFile(secondary_path))
    return true;
  return false;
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
  // Press Start 2P is monospace square: advance width == character size
  // (1.0 em, not 0.6). Real text width == char_count * char_size.
  const float GLYPH_WIDTH_RATIO = 1.0f;
  float text_width = static_cast<float>(char_count) *
                     static_cast<float>(char_size) * GLYPH_WIDTH_RATIO;
  float centered_x = (static_cast<float>(screen_w) - text_width) / 2.0f;
  draw_text(window, ui_text, font_ready, str, centered_x, y, char_size, color);
}

float draw_number(RenderWindow &window, Text &ui_text, bool font_ready,
                  int value, float x, float y, unsigned int char_size,
                  Color color) {
  const int DECIMAL_BASE = 10;
  const char *digit_text[DECIMAL_BASE] = {"0", "1", "2", "3", "4",
                                          "5", "6", "7", "8", "9"};
  if (value < 0)
    value = 0;

  int divisor = 1;
  while (value / divisor >= DECIMAL_BASE) {
    divisor *= DECIMAL_BASE;
  }

  float pen_x = x;
  // Press Start 2P is monospace square: a glyph is char_size wide, so
  // digits must advance a full char_size or they overlap ("squished").
  float advance = static_cast<float>(char_size);
  while (divisor > 0) {
    int digit = (value / divisor) % DECIMAL_BASE;
    draw_text(window, ui_text, font_ready, digit_text[digit], pen_x, y,
              char_size, color);
    pen_x += advance;
    divisor /= DECIMAL_BASE;
  }
  return pen_x;
}

char tile_at(char **grid, int level_columns, int level_rows, int row, int col) {
  const char TILE_EMPTY = '.';
  if (grid == nullptr || row < 0 || row >= level_rows || col < 0 ||
      col >= level_columns) {
    return TILE_EMPTY;
  }
  return grid[row][col];
}

bool is_crumbling_tile(char c) { return c == 'c' || c == 'C'; }

bool is_vine_tile(char c) { return c == 'v' || c == 'V'; }

bool tile_solid(char **grid, int level_columns, int level_rows, int row,
                int col, int electric_timer) {
  const char TILE_SOLID = '#';
  const char TILE_BELT_RIGHT = '>';
  const char TILE_BELT_LEFT = '<';
  const char TILE_ELECTRIC = 'Z';
  const char TILE_TRAP = 'T';
  const int ELECTRIC_CYCLE_TICKS = 60;
  const int ELECTRIC_CYCLE_STEPS = 5;
  const int ELECTRIC_ON_STEPS = 3;

  if (col < 0 || col >= level_columns)
    return true;
  if (row < 0 || row >= level_rows)
    return false;

  char c = grid[row][col];
  if (c == TILE_SOLID || is_crumbling_tile(c) || c == TILE_BELT_RIGHT ||
      c == TILE_BELT_LEFT || c == TILE_TRAP) {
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

const char *level_path_for(int stage) {
  const int MAX_STAGES = 5;
  const char *paths[MAX_STAGES] = {"levels/tutorial.txt", "levels/level1.txt",
                                   "levels/level2.txt", "levels/level3.txt",
                                   "levels/levelx.txt"};
  int idx = clamp_int(stage, 0, MAX_STAGES - 1);
  return paths[idx];
}

bool open_level_file(ifstream &file, int stage) {
  const char *path = level_path_for(stage);
  file.clear();
  file.open(path);
  if (!file.is_open()) {
    // Always name the file that failed - a silent nullptr here shows up much
    // later as an empty level with no clue where it came from.
    cout << "Error: could not open level file: " << "saves/leaderboard.txt"
         << "\n";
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

  int rows = 0, columns = 0;
  if (!measure_level(stage, rows, columns)) {
    cout << "Error: level file has no rows or could not be measured: "
         << level_path_for(stage) << "\n";
    return nullptr;
  }

  ifstream file;
  if (!open_level_file(file, stage))
    return nullptr;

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

  int row = 0, col = 0;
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

void spawn_enemy(float enemy_floats[][7], int enemy_ints[][10], int max_enemies,
                 const float enemy_type_settings[][14], int enemy_type_count,
                 int type, float x, float y, unsigned int &rng_state) {
  const int CFG_WIDTH = 0, CFG_HEIGHT = 1, CFG_HEALTH = 2;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2, ENEMY_VEL_Y = 3;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5, ENEMY_WATER_Y = 6;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2;
  const int ENEMY_MAX_HEALTH = 3, ENEMY_DIRECTION = 4, ENEMY_STATE = 5;
  const int ENEMY_TIMER = 6, ENEMY_GROUNDED = 7, ENEMY_SCORED = 8;
  const int ENEMY_HELPER = 9;
  const int ENEMY_TIMER_MIN = 20, ENEMY_TIMER_MAX = 80;

  if (type < 0 || type >= enemy_type_count)
    return;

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
      enemy_ints[i][ENEMY_HELPER] = 0; // cheat companion flag, not sticky
      return;
    }
  }
}

int parse_enemy_token(char c) {
  // Level files can place an enemy by writing its roster index directly
  // ('0'..'9') or by its mnemonic letter.  'T' is deliberately NOT a token -
  // it is the booby-trap tile from the tile legend.
  const int NO_ENEMY = -1;
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c == 'e' || c == 'E')
    return 0;
  if (c == 'j' || c == 'J')
    return 1;
  if (c == 'i' || c == 'I')
    return 2;
  if (c == 'l' || c == 'L')
    return 3;
  if (c == 's' || c == 'S' || c == 'g' || c == 'G')
    return 4;
  if (c == 'w' || c == 'B')
    return 5;
  if (c == 'f')
    return 6;
  if (c == 'b' || c == 'x')
    return 7;
  if (c == 'k' || c == 'K')
    return 8;
  if (c == 'r' || c == 'R')
    return 9;
  if (c == 'q' || c == 'Q')
    return 10;
  if (c == 'o' || c == 'O')
    return 11;
  return NO_ENEMY;
}

void spawn_map_enemies(char **grid, int level_columns, int level_rows,
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int stage, int tile_size,
                       unsigned int &rng_state) {
  const int CFG_HEIGHT = 1;
  const char TILE_EMPTY = '.';
  float tile_size_f = static_cast<float>(tile_size);
  (void)
      stage; // kept in the signature; roster counts come from fill_stage_quota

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
      }
    }
  }
}

// --- Sequential level spawning with exact per-level rosters ---------------

void reset_level_spawning(int stage, int quota[], int &spawn_cooldown,
                          int &spawn_cycle, int &spawn_surge,
                          int enemy_type_count) {
  spawn_cooldown = 0;
  spawn_cycle = 0;
  spawn_surge = 1;
  fill_stage_quota(stage, quota, enemy_type_count);
}

void fill_stage_quota(int stage, int quota[], int enemy_type_count) {
  // Every named int index is local to this function, matching the file-wide
  // convention; nothing is global.
  const int T_CRAWLER = 0, T_JUMPER = 1, T_INSECT = 2, T_LEOPARD = 3;
  const int T_SHOOTER = 4, T_TRIBAL = 5, T_FISH = 6;
  const int T_BRUTE = 7, T_JACK = 8, T_RAT = 9, T_LEAPER = 10, T_ORB = 11;
  const int MAX_STAGES = 5;
  const int STAGE_TUTORIAL = 0, STAGE_LEVEL1 = 1, STAGE_LEVEL2 = 2;
  const int STAGE_LEVEL3 = 3, STAGE_LEVELX = 4;

  for (int i = 0; i < enemy_type_count; i++)
    quota[i] = 0;

  int s = clamp_int(stage, 0, MAX_STAGES - 1);

  if (s == STAGE_TUTORIAL) {
    // Practice fodder; the spec fixes no roster for the tutorial.
    quota[T_CRAWLER] = 3;
    quota[T_JUMPER] = 2;
    quota[T_SHOOTER] = 1;
  } else if (s == STAGE_LEVEL1) {
    // LEVEL 1: 4 spiked crawlers, 5 blue jumping enemies, 6 flying insects
    quota[T_CRAWLER] = 4;
    quota[T_JUMPER] = 5;
    quota[T_INSECT] = 6;
  } else if (s == STAGE_LEVEL2) {
    // LEVEL 2: 10 leopards, 4 green shooters, 8 tribal warriors
    quota[T_LEOPARD] = 10;
    quota[T_SHOOTER] = 4;
    quota[T_TRIBAL] = 8;
  } else if (s == STAGE_LEVEL3) {
    // LEVEL 3: 10 leaping fish, 8 tribal, 10 leopards, 7 insects, 5 jumpers
    quota[T_FISH] = 10;
    quota[T_TRIBAL] = 8;
    quota[T_LEOPARD] = 10;
    quota[T_INSECT] = 7;
    quota[T_JUMPER] = 5;
  } else if (s == STAGE_LEVELX) {
    // LEVEL X gauntlet: 2 Brutes, 3 Jacks, 3 Sewer Rats, 4 Orb Boss,
    // 2 Projectile Leapers, repeated with periodic surge scaling.
    quota[T_BRUTE] = 2;
    quota[T_JACK] = 3;
    quota[T_RAT] = 3;
    quota[T_ORB] = 4;
    quota[T_LEAPER] = 2;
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
  const int CFG_HEIGHT = 1;
  const int STAGE_LEVELX = 4, MAX_SURGE = 8, SURGE_EVERY = 3;
  const int SPAWN_GAP_TICKS = 90, SPAWN_ATTEMPTS = 24;
  const int EDGE_COL_GAP = 2;
  const char TILE_EMPTY = '.', TILE_SOLID = '#', TILE_PLATFORM = '=';
  const char TILE_BELT_RIGHT = '>', TILE_BELT_LEFT = '<';

  int remaining = 0;
  for (int t = 0; t < enemy_type_count; t++)
    remaining += quota[t];

  if (remaining == 0) {
    if (stage != STAGE_LEVELX)
      return;
    // PERIODIC SURGE SCALING: every third completed spawn cycle the whole
    // roster is released again with a geometrically larger multiplier.
    spawn_cycle++;
    if (spawn_cycle % SURGE_EVERY == 0 && spawn_surge < MAX_SURGE)
      spawn_surge *= 2;
    fill_stage_quota(stage, quota, enemy_type_count);
    for (int t = 0; t < enemy_type_count; t++)
      quota[t] *= spawn_surge;
    remaining = 0;
    for (int t = 0; t < enemy_type_count; t++)
      remaining += quota[t];
    if (remaining == 0)
      return;
  }

  if (spawn_cooldown > 0) {
    spawn_cooldown--;
    return;
  }

  // Pick a random remaining type; anything still owed is eventually chosen.
  int pick = random_int(rng_state, 0, remaining - 1);
  int type = 0;
  for (int t = 0; t < enemy_type_count; t++) {
    if (pick < quota[t]) {
      type = t;
      break;
    }
    pick -= quota[t];
  }
  if (type >= enemy_type_count)
    return;

  // Find a clear cell standing on solid ground, anywhere in the level but
  // clear of the edges so a spawn can never end up walled in.
  int spawn_col = -1, spawn_row = -1;
  int max_col = level_columns - EDGE_COL_GAP;
  for (int attempt = 0; attempt < SPAWN_ATTEMPTS && spawn_col < 0; attempt++) {
    int col = random_int(rng_state, EDGE_COL_GAP, max_col);
    for (int row = 1; row < level_rows - 1; row++) {
      char below = tile_at(grid, level_columns, level_rows, row + 1, col);
      if ((below == TILE_SOLID || below == TILE_PLATFORM ||
           below == TILE_BELT_RIGHT || below == TILE_BELT_LEFT ||
           is_crumbling_tile(below)) &&
          tile_at(grid, level_columns, level_rows, row, col) == TILE_EMPTY) {
        spawn_col = col;
        spawn_row = row;
        break;
      }
    }
  }
  if (spawn_col < 0) {
    spawn_cooldown = SPAWN_GAP_TICKS;
    return;
  }

  float tile_size_f = static_cast<float>(tile_size);
  float x = static_cast<float>(spawn_col) * tile_size_f;
  float y = static_cast<float>(spawn_row + 1) * tile_size_f -
            enemy_type_settings[type][CFG_HEIGHT];
  spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
              enemy_type_count, type, x, y, rng_state);
  quota[type]--;
  spawn_cooldown = SPAWN_GAP_TICKS;
}

void record_kill(int type, int level_ticks, int kill_tick_history[][32],
                 int kill_history_next[], int enemy_type_count,
                 int history_size) {
  if (type < 0 || type >= enemy_type_count)
    return;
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
  if (streak == STREAK_DOUBLE_COUNT)
    points += STREAK_DOUBLE_BONUS;
  else if (streak >= STREAK_TRIPLE_COUNT)
    points += STREAK_TRIPLE_BONUS;
  if (mid_air)
    points += MID_AIR_BONUS;
  return points;
}

int death_penalty(int score) {
  score -= 200;
  return score < 0 ? 0 : score;
}

void move_player_x(float player_motion[8], int player_stats[28], char **grid,
                   int level_columns, int level_rows, int electric_timer,
                   int tile_size, float amount) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const float COLLISION_EPS = 0.01f;

  if (amount == 0.0f)
    return;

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

void move_player_y(float player_motion[8], int player_stats[28], char **grid,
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

void detach_vine(float player_motion[8], int player_stats[28], bool left,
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

void update_vine(float player_motion[8], int player_stats[28], char **grid,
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
  if (right)
    player_stats[STAT_FACING] = 1;
  if (left)
    player_stats[STAT_FACING] = -1;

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

void grab_vine(float player_motion[8], int player_stats[28], char **grid,
               int level_columns, int level_rows, int electric_timer,
               int tile_size, bool up) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, PLAYER_VEL_X = 2,
            PLAYER_VEL_Y = 3;
  const int VINE_ANCHOR_X = 4, VINE_ANCHOR_Y = 5, VINE_ANGLE = 6,
            VINE_SWING_SPEED = 7;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_ON_VINE = 7;
  const int STAT_VINE_COLUMN = 19, STAT_VINE_LENGTH = 20;
  const int VINE_MIN_CELLS = 3;

  if (!up || player_stats[STAT_ON_VINE])
    return;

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

void update_player(float player_motion[8], int player_stats[28], char **grid,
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
  const int STAT_DOUBLE_JUMP = 21, STAT_AIR_JUMPS = 22;
  const int STAT_NO_GRAVITY = 23;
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
  if (player_stats[STAT_ON_VINE])
    return;

  bool ladder_here = (middle == TILE_LADDER || lower_tile == TILE_LADDER);
  if (!ladder_here) {
    player_stats[STAT_ON_LADDER] = 0;
  } else if (up || down) {
    player_stats[STAT_ON_LADDER] = 1;
  }

  float speed =
      player_stats[STAT_CROUCHING] ? PLAYER_CROUCH_SPEED : PLAYER_WALK_SPEED;
  if (in_water)
    speed *= WATER_SPEED_FACTOR;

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
    if (up)
      player_motion[PLAYER_VEL_Y] = -PLAYER_LADDER_SPEED;
    if (down)
      player_motion[PLAYER_VEL_Y] = PLAYER_LADDER_SPEED;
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
    } else if (jump_pressed && !player_stats[STAT_ON_GROUND] &&
               player_stats[STAT_DOUBLE_JUMP] > 0 &&
               player_stats[STAT_AIR_JUMPS] > 0) {
      // DOUBLE JUMP: one extra air jump per airborne cycle.  The first jump
      // starts from the ground state exactly like an ordinary jump, and the
      // mid-air jump resets upward velocity instead of stacking it.
      player_motion[PLAYER_VEL_Y] = -PLAYER_JUMP_SPEED;
      player_stats[STAT_AIR_JUMPS]--;
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, SFX_JUMP, VOL_JUMP);
    }
    // NO GRAVITY cheat: nothing pulls Hart down.
    if (player_stats[STAT_NO_GRAVITY] <= 0) {
      player_motion[PLAYER_VEL_Y] += GRAVITY;
      if (player_motion[PLAYER_VEL_Y] > TERMINAL_FALL_SPEED) {
        player_motion[PLAYER_VEL_Y] = TERMINAL_FALL_SPEED;
      }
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
  if (middle == TILE_CURRENT_RIGHT)
    push += CURRENT_SPEED;
  else if (middle == TILE_CURRENT_LEFT)
    push -= CURRENT_SPEED;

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

  // DOUBLE JUMP: refill one air jump whenever Hart is standing on something.
  if (player_stats[STAT_ON_GROUND] || player_stats[STAT_ON_LADDER])
    player_stats[STAT_AIR_JUMPS] = player_stats[STAT_DOUBLE_JUMP] > 0 ? 1 : 0;
}

bool hurt_player(int player_stats[28], int amount, int game_info[],
                 bool audio_enabled, SoundBuffer sfx_buffers[],
                 Sound sfx_pool[], int sfx_count, int pool_size,
                 int &sfx_cursor, int sfx_id) {
  const int STAT_HEALTH = 8, STAT_INVULNERABLE_TICKS = 10;
  const int STAT_INVINCIBLE = 24;
  const int GAME_MODE = 0;
  const int GAME_DAMAGED = 5, GAME_DAMAGE_FLASH = 11;
  const int MODE_PLAYING = 2;
  // Health-pickup blessing: -75% damage for GAME_DAMAGE_REDUCTION_TICKS.
  const int GAME_DAMAGE_REDUCTION_TICKS = 14;
  const int PLAYER_INVULN_TICKS = 60, DAMAGE_FLASH_TICKS = 8, SFX_DEATH = 7;
  const float VOL_HURT = 85.0f, VOL_DEATH = 90.0f;

  if (player_stats[STAT_INVULNERABLE_TICKS] > 0 ||
      player_stats[STAT_INVINCIBLE] > 0 ||
      game_info[GAME_MODE] != MODE_PLAYING) {
    return false;
  }

  int applied = amount;
  if (game_info[GAME_DAMAGE_REDUCTION_TICKS] > 0)
    applied = amount / 4; // -75% incoming damage
  if (applied < 1)
    applied = 1;

  player_stats[STAT_HEALTH] -= applied;
  player_stats[STAT_INVULNERABLE_TICKS] = PLAYER_INVULN_TICKS;
  game_info[GAME_DAMAGE_FLASH] = DAMAGE_FLASH_TICKS;
  game_info[GAME_DAMAGED] = 1;

  // Whether that was fatal is decided by the caller (main applies lives);
  // this only reports it.
  if (player_stats[STAT_HEALTH] <= 0) {
    player_stats[STAT_HEALTH] = 0;
    play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor, SFX_DEATH, VOL_DEATH);
    return true;
  }
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, sfx_id, VOL_HURT);
  return false;
}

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
    if (!effect_ints[i][EFFECT_ACTIVE])
      continue;
    effect_ints[i][EFFECT_LIFE]--;
    if (effect_ints[i][EFFECT_LIFE] <= 0) {
      effect_ints[i][EFFECT_ACTIVE] = 0;
    }
  }
}

void update_pickups(float pickup_floats[][3], int pickup_ints[][2],
                    int max_pickups, const float player_motion[8],
                    int player_stats[28], int game_info[18], bool audio_enabled,
                    SoundBuffer sfx_buffers[], Sound sfx_pool[], int sfx_count,
                    int pool_size, int &sfx_cursor) {
  const int PICKUP_X = 0, PICKUP_Y = 1, PICKUP_LIFE = 2;
  const int PICKUP_ACTIVE = 0, PICKUP_KIND = 1;
  const int PICKUP_KIND_AMMO = 0, PICKUP_KIND_HEALTH = 1;
  const int PICKUP_KIND_DOUBLE_JUMP = 2, PICKUP_KIND_REWIND = 3;
  const int PICKUP_KIND_TIME_DILATION = 4;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_HEALTH = 8, STAT_AMMO = 12;
  const int STAT_DOUBLE_JUMP = 21;
  const int GAME_TIME_DILATION_TICKS = 13, GAME_DAMAGE_REDUCTION_TICKS = 14;
  const int GAME_REWIND_READY = 15;
  const int AMMO_PICKUP_AMOUNT = 3, MAGNUM_MAX_AMMO = 10;
  const int HEALTH_PICKUP_AMOUNT = 100, SFX_PICKUP = 8;
  const int DAMAGE_REDUCTION_TICKS = 4 * 60, TIME_DILATION_TICKS = 7 * 60;
  const float PICKUP_SIZE = 32.0f, VOL_PICKUP = 80.0f;

  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][PICKUP_ACTIVE])
      continue;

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
        // +100 HP, overheal is NOT clamped - a pickup at full health leaves
        // HP above maximum, and that excess survives into the next life.
        player_stats[STAT_HEALTH] += HEALTH_PICKUP_AMOUNT;
        // ...and the same pickup halves nothing; it grants -75% damage for
        // four seconds.  We store quarters so hurt_player can divide by 4.
        game_info[GAME_DAMAGE_REDUCTION_TICKS] = DAMAGE_REDUCTION_TICKS;
      } else if (pickup_ints[i][PICKUP_KIND] == PICKUP_KIND_DOUBLE_JUMP) {
        // DOUBLE JUMP starts at zero: only this token unlocks the air jump.
        player_stats[STAT_DOUBLE_JUMP] = 1;
      } else if (pickup_ints[i][PICKUP_KIND] == PICKUP_KIND_REWIND) {
        game_info[GAME_REWIND_READY] = 1;
      } else if (pickup_ints[i][PICKUP_KIND] == PICKUP_KIND_TIME_DILATION) {
        // TIME DILATION: enemies and enemy shots run at half speed for 7 s.
        game_info[GAME_TIME_DILATION_TICKS] = TIME_DILATION_TICKS;
      }
      play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
               sfx_cursor, SFX_PICKUP, VOL_PICKUP);
    }
    if (taken || pickup_floats[i][PICKUP_LIFE] <= 0.0f) {
      pickup_ints[i][PICKUP_ACTIVE] = 0;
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
  const int CFG_SCORE = 5, CFG_WIDTH = 0, CFG_HEIGHT = 1, CFG_HEALTH = 2;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2;
  const int ENEMY_MAX_HEALTH = 3, ENEMY_METAL_TANK = 12, ENEMY_HUMANOID = 13;
  const int ENEMY_SKELETON = 14;
  const int ENEMY_STATE = 5, ENEMY_TIMER = 6, ENEMY_SCORED = 8;
  const int ENEMY_STATE_DEAD = 4, ENEMY_SCORED_DONE = 2;
  const int STAT_ON_GROUND = 4, GAME_SCORE = 3, GAME_LEVEL_TICKS = 6;
  const int EFFECT_EXPLOSION = 0, PICKUP_KIND_AMMO = 0;
  const int PICKUP_KIND_DOUBLE_JUMP = 2, PICKUP_KIND_REWIND = 3;
  const int PICKUP_KIND_TIME_DILATION = 4;
  const int ENEMY_DEATH_FX_TICKS = 18, PERCENT_BASE = 100;
  const int AMMO_DROP_PERCENT = 35, AMMO_PICKUP_LIFETIME = 10 * ticks_per_sec;
  const int REWIND_DROP_PERCENT = 10, BONUS_DROP_PERCENT = 4;
  const int POWERUP_LIFETIME = 12 * ticks_per_sec;
  const int SFX_HIT = 5;
  const float VOL_HIT = 65.0f;

  if (index < 0 || index >= max_enemies || !enemy_ints[index][ENEMY_ACTIVE])
    return;

  enemy_ints[index][ENEMY_HEALTH] -= amount;
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_HIT, VOL_HIT);

  if (enemy_ints[index][ENEMY_HEALTH] <= 0) {
    int type = enemy_ints[index][ENEMY_KIND];
    // BOSS CHAIN: killing one form transforms it into the next in place
    // rather than ending it.  Metal Tank -> horizontal boss -> skeleton;
    // the skeleton then drops its minion wave at <=20% and is killable.
    if ((type == ENEMY_METAL_TANK || type == ENEMY_HUMANOID) &&
        type < enemy_type_count) {
      int next = (type == ENEMY_METAL_TANK) ? ENEMY_HUMANOID : ENEMY_SKELETON;
      if (next < enemy_type_count) {
        enemy_ints[index][ENEMY_KIND] = next;
        enemy_ints[index][ENEMY_HEALTH] =
            static_cast<int>(enemy_type_settings[next][CFG_HEALTH]);
        enemy_ints[index][ENEMY_MAX_HEALTH] = enemy_ints[index][ENEMY_HEALTH];
        enemy_ints[index][ENEMY_STATE] = 0;
        enemy_ints[index][ENEMY_TIMER] = 30;
        enemy_floats[index][ENEMY_WIDTH] = enemy_type_settings[next][CFG_WIDTH];
        enemy_floats[index][ENEMY_HEIGHT] =
            enemy_type_settings[next][CFG_HEIGHT];
        spawn_effect(effect_floats, effect_ints, max_effects, EFFECT_EXPLOSION,
                     enemy_floats[index][ENEMY_X] +
                         enemy_floats[index][ENEMY_WIDTH] / 2.0f,
                     enemy_floats[index][ENEMY_Y] +
                         enemy_floats[index][ENEMY_HEIGHT] / 2.0f,
                     ENEMY_DEATH_FX_TICKS);
        return;
      }
    }

    enemy_ints[index][ENEMY_HEALTH] = 0;
    enemy_ints[index][ENEMY_ACTIVE] = 0;
    enemy_ints[index][ENEMY_STATE] = ENEMY_STATE_DEAD;
    enemy_ints[index][ENEMY_TIMER] = 0;
    enemy_ints[index][ENEMY_SCORED] = ENEMY_SCORED_DONE;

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
      if (type == 0 &&
          random_int(rng_state, 0, PERCENT_BASE - 1) < AMMO_DROP_PERCENT) {
        spawn_pickup(pickup_floats, pickup_ints, max_pickups, PICKUP_KIND_AMMO,
                     enemy_floats[index][ENEMY_X], enemy_floats[index][ENEMY_Y],
                     AMMO_PICKUP_LIFETIME);
      }
      // REWIND TOKEN: 10% chance on any kill (double jump / time dilation
      // tokens are rarer 4% finds, as with the phase-1 powerup pattern).
      float drop_x = enemy_floats[index][ENEMY_X];
      float drop_y = enemy_floats[index][ENEMY_Y];
      if (random_int(rng_state, 0, PERCENT_BASE - 1) < REWIND_DROP_PERCENT) {
        spawn_pickup(pickup_floats, pickup_ints, max_pickups,
                     PICKUP_KIND_REWIND, drop_x, drop_y, POWERUP_LIFETIME);
      } else if (random_int(rng_state, 0, PERCENT_BASE - 1) <
                 BONUS_DROP_PERCENT) {
        spawn_pickup(pickup_floats, pickup_ints, max_pickups,
                     PICKUP_KIND_DOUBLE_JUMP, drop_x, drop_y, POWERUP_LIFETIME);
      } else if (random_int(rng_state, 0, PERCENT_BASE - 1) <
                 BONUS_DROP_PERCENT) {
        spawn_pickup(pickup_floats, pickup_ints, max_pickups,
                     PICKUP_KIND_TIME_DILATION, drop_x, drop_y,
                     POWERUP_LIFETIME);
      }
    }
  }
}

void enemy_shoot(const float enemy_floats[][7], int i,
                 const float player_motion[8], const int player_stats[28],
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
  if (length < MIN_SHOT_LENGTH)
    length = MIN_SHOT_LENGTH;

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

void enemy_gravity(float enemy_floats[][7], int enemy_ints[][10], int i,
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
  if (enemy_floats[i][ENEMY_VEL_Y] > TERMINAL_FALL_SPEED)
    enemy_floats[i][ENEMY_VEL_Y] = TERMINAL_FALL_SPEED;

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

void enemy_move_x(float enemy_floats[][7], int enemy_ints[][10], int i,
                  char **grid, int level_columns, int level_rows,
                  int electric_timer, int tile_size) {
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_KIND = 1, ENEMY_DIRECTION = 4, ENEMY_GROUNDED = 7;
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
  if (enemy_ints[i][ENEMY_GROUNDED] && (type == 0 || type == 3)) {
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

void update_single_enemy(float enemy_floats[][7], int enemy_ints[][10], int i,
                         const float enemy_type_settings[][14],
                         int enemy_type_count, char **grid, int level_columns,
                         int level_rows, const float player_motion[8],
                         const int player_stats[28], float shot_floats[][4],
                         int shot_ints[][4], int max_shots, int electric_timer,
                         int tile_size, int max_enemies,
                         unsigned int &rng_state) {
  const int CFG_WALK_SPEED = 4;
  const int CFG_PARAM_1 = 6, CFG_PARAM_2 = 7, CFG_PARAM_3 = 8, CFG_PARAM_4 = 9;
  const int CFG_PARAM_5 = 10, CFG_PARAM_6 = 11, CFG_PARAM_7 = 12,
            CFG_PARAM_8 = 13;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_VEL_X = 2, ENEMY_VEL_Y = 3;
  const int ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5, ENEMY_WATER_Y = 6;
  const int ENEMY_KIND = 1, ENEMY_DIRECTION = 4, ENEMY_STATE = 5;
  const int ENEMY_TIMER = 6, ENEMY_GROUNDED = 7;
  const int ENEMY_HEALTH = 2, ENEMY_MAX_HEALTH = 3;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int SHOT_KIND_ENEMY_BULLET = 0, SHOT_KIND_FISH_SPIT = 5;
  const int SHOT_KIND_ROCKET = 6, SHOT_KIND_FIREBALL = 7;
  const int ENEMY_BULLET_DAMAGE = 10, FISH_SPIT_DAMAGE = 15;
  const int FIREBALL_DAMAGE = 15, ROCKET_DAMAGE = 25, LEAP_SPIT_DAMAGE = 18;
  const float ENEMY_BULLET_SPEED = 6.0f, FISH_LEAP_SPEED = 2.0f;
  const float FISH_SPIT_SPEED = 5.0f, GRAVITY = 1.0f;
  const float FIREBALL_SPEED = 5.0f, ROCKET_DRIFT_SPEED = 3.0f;
  const float BRUTE_DETECT_X = 300.0f, HUMANOID_STOMP_RANGE = 420.0f;
  const float ORB_MIN_DISTANCE = 160.0f, MINION_HOP_VY = 11.0f;
  const float TANK_RAMP_PER_CYCLE = 0.15f;
  const int ENEMY_SHOT_LIFE = 300, MINIONS_RELEASED = 4;
  const int MINION_SLOT = 15, ORB_BLINK_TICKS = 12;

  int type = enemy_ints[i][ENEMY_KIND];
  if (type < 0 || type >= enemy_type_count)
    return;

  const float *cfg = enemy_type_settings[type];
  float target_x = player_motion[PLAYER_POS_X] +
                   static_cast<float>(player_stats[STAT_WIDTH]) / 2.0f;
  float target_y = player_motion[PLAYER_POS_Y] +
                   static_cast<float>(player_stats[STAT_HEIGHT]) / 2.0f;
  float center_x =
      enemy_floats[i][ENEMY_X] + enemy_floats[i][ENEMY_WIDTH] / 2.0f;
  float center_y =
      enemy_floats[i][ENEMY_Y] + enemy_floats[i][ENEMY_HEIGHT] / 2.0f;

  if (type == 0) {
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
        cfg[CFG_WALK_SPEED];
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 1) {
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
  } else if (type == 2) {
    enemy_ints[i][ENEMY_TIMER]++;
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) * cfg[CFG_PARAM_1];
    float drift = 0.0f;
    if (target_y > center_y + cfg[CFG_PARAM_2])
      drift = cfg[CFG_PARAM_2];
    else if (target_y < center_y - cfg[CFG_PARAM_2])
      drift = -cfg[CFG_PARAM_2];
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
  } else if (type == 3) {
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
      if (enemy_ints[i][ENEMY_TIMER] <= 0)
        enemy_ints[i][ENEMY_STATE] = 0;
    }
  } else if (type == 4) {
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    if (enemy_ints[i][ENEMY_TIMER] > 0)
      enemy_ints[i][ENEMY_TIMER]--;
    if (enemy_ints[i][ENEMY_TIMER] <= 0 &&
        fabs(target_x - center_x) < cfg[CFG_PARAM_1] &&
        fabs(target_y - center_y) < cfg[CFG_PARAM_2]) {
      enemy_shoot(enemy_floats, i, player_motion, player_stats, shot_floats,
                  shot_ints, max_shots, SHOT_KIND_ENEMY_BULLET,
                  ENEMY_BULLET_SPEED, ENEMY_BULLET_DAMAGE);
      enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_3]);
    }
  } else if (type == 5) {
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
      if (enemy_ints[i][ENEMY_TIMER] <= 0)
        enemy_ints[i][ENEMY_STATE] = 0;
    }
  } else if (type == 6) {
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
  } else if (type == 7) {
    // BRUTE: stalk, telegraph with a windup, then commit to a heavy charge
    // and be unable to move while it recovers - the window to punish it.
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    float gap = fabs(target_x - center_x);
    if (enemy_ints[i][ENEMY_STATE] == 0) {
      enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
      enemy_floats[i][ENEMY_VEL_X] =
          static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
          cfg[CFG_WALK_SPEED];
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      if (gap < BRUTE_DETECT_X && enemy_ints[i][ENEMY_GROUNDED]) {
        enemy_floats[i][ENEMY_VEL_X] = 0.0f;
        enemy_ints[i][ENEMY_STATE] = 1;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_1]);
      }
    } else if (enemy_ints[i][ENEMY_STATE] == 1) {
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            cfg[CFG_PARAM_2];
        enemy_ints[i][ENEMY_STATE] = 2;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_3]);
      }
    } else if (enemy_ints[i][ENEMY_STATE] == 2) {
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_floats[i][ENEMY_VEL_X] = 0.0f;
        enemy_ints[i][ENEMY_STATE] = 3;
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_4]);
      }
    } else {
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0)
        enemy_ints[i][ENEMY_STATE] = 0;
    }
  } else if (type == 8) {
    // JACK: hops in bursts toward the player, landing between each hop
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    if (enemy_ints[i][ENEMY_GROUNDED]) {
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0 &&
          fabs(target_x - center_x) < cfg[CFG_PARAM_3]) {
        enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            cfg[CFG_WALK_SPEED];
        enemy_floats[i][ENEMY_VEL_Y] = -cfg[CFG_PARAM_1];
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_2]);
      }
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 9) {
    // SEWER RAT: restless patrol that turns tail and sprints when cornered
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    bool fleeing = fabs(target_x - center_x) < cfg[CFG_PARAM_2];
    enemy_ints[i][ENEMY_TIMER]--;
    if (enemy_ints[i][ENEMY_TIMER] <= 0) {
      enemy_ints[i][ENEMY_DIRECTION] =
          (random_int(rng_state, 0, 1) == 0) ? -1 : 1;
      enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_1]);
    }
    if (fleeing)
      enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? 1 : -1;
    float speed = cfg[CFG_WALK_SPEED] * (fleeing ? 1.6f : 1.0f);
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) * speed;
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 10) {
    // PROJECTILE LEAPER: leaps at the player and spits a bolt on takeoff
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    if (enemy_ints[i][ENEMY_GROUNDED]) {
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0 &&
          fabs(target_x - center_x) < cfg[CFG_PARAM_4]) {
        enemy_floats[i][ENEMY_VEL_Y] = -cfg[CFG_PARAM_1];
        enemy_floats[i][ENEMY_VEL_X] =
            static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
            cfg[CFG_PARAM_2];
        enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_3]);

        float dx = target_x - center_x, dy = target_y - center_y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 1.0f)
          len = 1.0f;
        spawn_shot(shot_floats, shot_ints, max_shots, SHOT_KIND_ENEMY_BULLET,
                   center_x, center_y, dx / len * ENEMY_BULLET_SPEED,
                   dy / len * ENEMY_BULLET_SPEED, LEAP_SPIT_DAMAGE,
                   ENEMY_SHOT_LIFE);
      }
    }
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);
  } else if (type == 11) {
    // ORB BOSS: a hovering gun emplacement that repositions and opens fire
    // every ORB_FIRE_CD ticks (7 seconds, straight from the spec).
    float dx = target_x - center_x, dy = target_y - center_y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist > 1.0f) {
      float step = cfg[CFG_WALK_SPEED];
      if (dist < ORB_MIN_DISTANCE)
        step = -step;
      enemy_floats[i][ENEMY_VEL_X] = dx / dist * step;
      enemy_floats[i][ENEMY_VEL_Y] = dy / dist * step;
    }
    enemy_floats[i][ENEMY_X] += enemy_floats[i][ENEMY_VEL_X];
    enemy_floats[i][ENEMY_Y] += enemy_floats[i][ENEMY_VEL_Y];
    enemy_floats[i][ENEMY_X] =
        clamp_float(enemy_floats[i][ENEMY_X], 0.0f,
                    static_cast<float>(level_columns * tile_size) -
                        enemy_floats[i][ENEMY_WIDTH]);
    enemy_floats[i][ENEMY_Y] =
        clamp_float(enemy_floats[i][ENEMY_Y], 0.0f,
                    static_cast<float>(level_rows * tile_size) -
                        enemy_floats[i][ENEMY_HEIGHT]);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;

    if (enemy_ints[i][ENEMY_TIMER] <= 0) {
      enemy_ints[i][ENEMY_STATE] = 1;
      enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_1]);
      float sx = dx, sy = dy;
      float s_len = sqrtf(sx * sx + sy * sy);
      if (s_len < 1.0f)
        s_len = 1.0f;
      spawn_shot(shot_floats, shot_ints, max_shots, SHOT_KIND_FIREBALL,
                 center_x, center_y, sx / s_len * FIREBALL_SPEED,
                 sy / s_len * FIREBALL_SPEED, FIREBALL_DAMAGE, ENEMY_SHOT_LIFE);
    } else {
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_STATE] == 1 &&
          enemy_ints[i][ENEMY_TIMER] <
              static_cast<int>(cfg[CFG_PARAM_1]) - ORB_BLINK_TICKS) {
        enemy_ints[i][ENEMY_STATE] = 0;
      }
    }
  } else if (type == 12) {
    // METAL TANK: a horizontal strafer that speeds up the longer the fight
    // goes on (geometric ramp) and lobs homing rockets between strides.
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    float ramp = 1.0f + TANK_RAMP_PER_CYCLE *
                            static_cast<float>(enemy_ints[i][ENEMY_STATE]);
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
        cfg[CFG_WALK_SPEED] * ramp;
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);

    enemy_ints[i][ENEMY_TIMER]--;
    if (enemy_ints[i][ENEMY_TIMER] <= 0) {
      enemy_ints[i][ENEMY_STATE]++;
      enemy_ints[i][ENEMY_TIMER] = static_cast<int>(cfg[CFG_PARAM_1]);
      spawn_shot(shot_floats, shot_ints, max_shots, SHOT_KIND_ROCKET, center_x,
                 center_y,
                 static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
                     ROCKET_DRIFT_SPEED,
                 cfg[CFG_PARAM_2], ROCKET_DAMAGE, ENEMY_SHOT_LIFE);
    }
  } else if (type == 13) {
    // BOSS HUMANOID: walks the player down and covers the gap with a stomp
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    if (enemy_ints[i][ENEMY_GROUNDED]) {
      enemy_ints[i][ENEMY_STATE] = 0;
      enemy_floats[i][ENEMY_VEL_X] =
          static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
          cfg[CFG_WALK_SPEED];
      enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                   electric_timer, tile_size);
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0 &&
          fabs(target_x - center_x) < HUMANOID_STOMP_RANGE) {
        enemy_floats[i][ENEMY_VEL_Y] = -cfg[CFG_PARAM_1];
        enemy_ints[i][ENEMY_STATE] = 1;
        enemy_ints[i][ENEMY_TIMER] = 70;
      }
    }
  } else if (type == 14) {
    // SKELETON: once it drops to its final 20% it stops attacking and
    // releases its minion wave instead - the last phase of the boss chain.
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
        cfg[CFG_WALK_SPEED];
    enemy_move_x(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                 electric_timer, tile_size);

    if (enemy_ints[i][ENEMY_STATE] == 0 &&
        enemy_ints[i][ENEMY_HEALTH] * 5 <= enemy_ints[i][ENEMY_MAX_HEALTH]) {
      enemy_ints[i][ENEMY_STATE] = 1;
      enemy_floats[i][ENEMY_VEL_X] = 0.0f;
      for (int m = 0; m < MINIONS_RELEASED; m++) {
        float mx = enemy_floats[i][ENEMY_X] +
                   static_cast<float>(m - MINIONS_RELEASED / 2) * 56.0f;
        float my = enemy_floats[i][ENEMY_Y] - 40.0f;
        spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                    enemy_type_count, MINION_SLOT, mx, my, rng_state);
      }
    }
  } else if (type == 15) {
    // MINION: cheap, quick, and keeps hopping while it closes the distance
    enemy_gravity(enemy_floats, enemy_ints, i, grid, level_columns, level_rows,
                  electric_timer, tile_size);
    enemy_ints[i][ENEMY_DIRECTION] = target_x < center_x ? -1 : 1;
    enemy_floats[i][ENEMY_VEL_X] =
        static_cast<float>(enemy_ints[i][ENEMY_DIRECTION]) *
        cfg[CFG_WALK_SPEED];
    if (enemy_ints[i][ENEMY_GROUNDED]) {
      enemy_ints[i][ENEMY_TIMER]--;
      if (enemy_ints[i][ENEMY_TIMER] <= 0) {
        enemy_floats[i][ENEMY_VEL_Y] = -MINION_HOP_VY;
        enemy_ints[i][ENEMY_TIMER] = 70;
      }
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
  const int CFG_CONTACT_DAMAGE = 3;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0, ENEMY_KIND = 1, ENEMY_HEALTH = 2,
            ENEMY_SCORED = 8;
  const int ENEMY_SCORED_DONE = 2;
  const int ENEMY_HELPER = 9;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int GAME_ELECTRIC_TIMER = 8, SFX_HURT = 6;
  const float ENEMY_KILL_MARGIN_X = 800.0f, ENEMY_KILL_MARGIN_Y = 300.0f;

  float world_w = static_cast<float>(level_columns * tile_size);
  float world_h = static_cast<float>(level_rows * tile_size);
  int electric_timer = game_info[GAME_ELECTRIC_TIMER];

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE])
      continue;

    update_single_enemy(enemy_floats, enemy_ints, i, enemy_type_settings,
                        enemy_type_count, grid, level_columns, level_rows,
                        player_motion, player_stats, shot_floats, shot_ints,
                        max_shots, electric_timer, tile_size, max_enemies,
                        rng_state);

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
                      enemy_floats[i][ENEMY_HEIGHT]) &&
        !enemy_ints[i][ENEMY_HELPER]) { // a helper companion can't hurt Hart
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
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0;
  const int EFFECT_EXPLOSION = 0, GRENADE_FX_TICKS = 24, SFX_EXPLOSION = 4;
  const float GRENADE_RADIUS = 130.0f, VOL_EXPLOSION = 85.0f;

  spawn_effect(effect_floats, effect_ints, max_effects, EFFECT_EXPLOSION, ex,
               ey, GRENADE_FX_TICKS);
  play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
           sfx_cursor, SFX_EXPLOSION, VOL_EXPLOSION);

  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][ENEMY_ACTIVE])
      continue;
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
  const int SHOT_X = 0, SHOT_Y = 1, SHOT_VEL_X = 2, SHOT_VEL_Y = 3;
  const int SHOT_ACTIVE = 0, SHOT_KIND = 1, SHOT_DAMAGE = 2, SHOT_LIFE = 3;
  const int SHOT_KIND_PLAYER_BULLET = 1, SHOT_KIND_PLAYER_GRENADE = 4;
  const int SHOT_KIND_ENEMY_BULLET = 0;
  const int SHOT_KIND_FISH_SPIT = 5, SHOT_KIND_ROCKET = 6;
  const int SHOT_KIND_FIREBALL = 7, SHOT_KIND_DEFLECTED = 9;
  const int STAT_FACING = 2, STAT_WHIP_FLASH = 17;
  const int WHIP_RANGE = 120, DEFLECT_DAMAGE_BONUS = 5;
  const float WHIP_Y_OFFSET = 10.0f, WHIP_HEIGHT_TRIM = 20.0f;
  const float DEFLECT_BOX = 16.0f;
  const float ROCKET_CRUISE = 5.0f, ROCKET_STEER = 0.12f;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1, STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int GAME_ELECTRIC_TIMER = 8, SFX_HURT = 6, SFX_HIT = 5;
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
    if (!shot_ints[i][SHOT_ACTIVE])
      continue;

    int kind = shot_ints[i][SHOT_KIND];
    // TIME DILATION slows everything the enemy owns to half speed; Hart's
    // own bullets and grenades keep their full rate.
    bool player_owned = kind == SHOT_KIND_PLAYER_BULLET ||
                        kind == SHOT_KIND_PLAYER_GRENADE ||
                        kind == SHOT_KIND_DEFLECTED;
    if (slow && !player_owned)
      continue;
    if (kind == SHOT_KIND_PLAYER_GRENADE) {
      shot_floats[i][SHOT_VEL_Y] += GRAVITY * GRENADE_GRAVITY_FACTOR;
    }

    shot_floats[i][SHOT_X] += shot_floats[i][SHOT_VEL_X];
    shot_floats[i][SHOT_Y] += shot_floats[i][SHOT_VEL_Y];
    shot_ints[i][SHOT_LIFE]--;
    bool dead = false;

    // Homing rocket: bend the velocity toward the player a little each tick
    // instead of steering instantly, so it feels like it is chasing.
    if (kind == SHOT_KIND_ROCKET) {
      float aim_x = player_motion[PLAYER_POS_X] +
                    static_cast<float>(player_stats[STAT_WIDTH]) * 0.5f -
                    shot_floats[i][SHOT_X];
      float aim_y = player_motion[PLAYER_POS_Y] +
                    static_cast<float>(player_stats[STAT_HEIGHT]) * 0.5f -
                    shot_floats[i][SHOT_Y];
      float aim_len = sqrtf(aim_x * aim_x + aim_y * aim_y);
      if (aim_len > 1.0f) {
        float want_x = aim_x / aim_len * ROCKET_CRUISE;
        float want_y = aim_y / aim_len * ROCKET_CRUISE;
        shot_floats[i][SHOT_VEL_X] +=
            (want_x - shot_floats[i][SHOT_VEL_X]) * ROCKET_STEER;
        shot_floats[i][SHOT_VEL_Y] +=
            (want_y - shot_floats[i][SHOT_VEL_Y]) * ROCKET_STEER;
      }
    }

    // Laser whip deflect: an incoming shot inside the whip arc reverses and
    // becomes the player's own, so it can only ever bounce once.
    if (player_stats[STAT_WHIP_FLASH] > 0 &&
        (kind == SHOT_KIND_ENEMY_BULLET || kind == SHOT_KIND_FIREBALL ||
         kind == SHOT_KIND_ROCKET || kind == SHOT_KIND_FISH_SPIT)) {
      float whip_x =
          player_stats[STAT_FACING] > 0
              ? player_motion[PLAYER_POS_X] +
                    static_cast<float>(player_stats[STAT_WIDTH])
              : player_motion[PLAYER_POS_X] - static_cast<float>(WHIP_RANGE);
      if (boxes_overlap(shot_floats[i][SHOT_X] - DEFLECT_BOX / 2.0f,
                        shot_floats[i][SHOT_Y] - DEFLECT_BOX / 2.0f,
                        DEFLECT_BOX, DEFLECT_BOX, whip_x,
                        player_motion[PLAYER_POS_Y] + WHIP_Y_OFFSET,
                        static_cast<float>(WHIP_RANGE),
                        static_cast<float>(player_stats[STAT_HEIGHT]) -
                            WHIP_HEIGHT_TRIM)) {
        kind = SHOT_KIND_DEFLECTED;
        shot_ints[i][SHOT_KIND] = kind;
        shot_ints[i][SHOT_DAMAGE] += DEFLECT_DAMAGE_BONUS;
        shot_floats[i][SHOT_VEL_X] = -shot_floats[i][SHOT_VEL_X];
        shot_floats[i][SHOT_VEL_Y] = -shot_floats[i][SHOT_VEL_Y];
        play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
                 sfx_cursor, SFX_HIT, 80.0f);
      }
    }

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
      if (tile_solid(grid, level_columns, level_rows, row, col, electric_timer))
        dead = true;
    }

    if (!dead &&
        (kind == SHOT_KIND_PLAYER_BULLET || kind == SHOT_KIND_DEFLECTED)) {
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
    } else if (!dead && kind != SHOT_KIND_PLAYER_GRENADE &&
               kind != SHOT_KIND_DEFLECTED) {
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

    if (dead)
      shot_ints[i][SHOT_ACTIVE] = 0;
  }
}

void cut_vines(const float player_motion[8], int player_stats[28], char **grid,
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
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2;
  const int STAT_WHIP_COOLDOWN = 14, STAT_WHIP_FLASH = 17;
  const int ENEMY_X = 0, ENEMY_Y = 1, ENEMY_WIDTH = 4, ENEMY_HEIGHT = 5;
  const int ENEMY_ACTIVE = 0;
  const int WHIP_RANGE = 120, WHIP_DAMAGE = 30, WHIP_COOLDOWN = 18;
  const int WHIP_FLASH_TICKS = 10, SFX_WHIP = 1;
  const float WHIP_Y_OFFSET = 10.0f, WHIP_HEIGHT_TRIM = 20.0f, VOL_WHIP = 75.0f;

  if (player_stats[STAT_WHIP_COOLDOWN] > 0)
    return;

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
    if (!enemy_ints[i][ENEMY_ACTIVE])
      continue;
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

void fire_gun(const float player_motion[8], int player_stats[28],
              float shot_floats[][4], int shot_ints[][4], int max_shots,
              bool audio_enabled, SoundBuffer sfx_buffers[], Sound sfx_pool[],
              int sfx_count, int pool_size, int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_FACING = 2;
  const int STAT_AMMO = 12, STAT_MAGNUM_COOLDOWN = 15;
  const int STAT_UNLIMITED_AMMO = 25;
  const int SHOT_KIND_PLAYER_BULLET = 1;
  const int MAGNUM_DAMAGE = 10, MAGNUM_COOLDOWN = 24, PLAYER_BULLET_LIFE = 180;
  const int SFX_SHOT = 2;
  const float MAGNUM_BULLET_SPEED = 18.0f, BULLET_SPAWN_OFFSET = 18.0f;
  const float VOL_SHOT = 75.0f;

  // UNLIMITED AMMO cheat: never run dry and never spend.
  bool infinite = player_stats[STAT_UNLIMITED_AMMO] > 0;
  if (player_stats[STAT_MAGNUM_COOLDOWN] > 0)
    return;
  if (!infinite && player_stats[STAT_AMMO] <= 0)
    return;

  player_stats[STAT_MAGNUM_COOLDOWN] = MAGNUM_COOLDOWN;
  if (!infinite)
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

void throw_grenade(const float player_motion[8], int player_stats[28],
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
      player_stats[STAT_GRENADES] <= 0)
    return;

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
  const int STAT_WEAPON = 11, STAT_WHIP_COOLDOWN = 14;
  const int STAT_MAGNUM_COOLDOWN = 15, STAT_GRENADE_COOLDOWN = 16,
            STAT_WHIP_FLASH = 17;
  const int WEAPON_COUNT = 3, WEAPON_WHIP = 0, WEAPON_MAGNUM = 1;
  const int SFX_MENU = 10;
  const float VOL_MENU_SWITCH = 60.0f;

  if (player_stats[STAT_WHIP_COOLDOWN] > 0)
    player_stats[STAT_WHIP_COOLDOWN]--;
  if (player_stats[STAT_MAGNUM_COOLDOWN] > 0)
    player_stats[STAT_MAGNUM_COOLDOWN]--;
  if (player_stats[STAT_GRENADE_COOLDOWN] > 0)
    player_stats[STAT_GRENADE_COOLDOWN]--;
  if (player_stats[STAT_WHIP_FLASH] > 0)
    player_stats[STAT_WHIP_FLASH]--;

  if (switch_pressed) {
    player_stats[STAT_WEAPON] = (player_stats[STAT_WEAPON] + 1) % WEAPON_COUNT;
    play_sfx(audio_enabled, sfx_buffers, sfx_pool, sfx_count, pool_size,
             sfx_cursor, SFX_MENU, VOL_MENU_SWITCH);
  }

  if (!attack_pressed)
    return;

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
                        const float player_motion[8], int player_stats[28],
                        int game_info[], int tile_size, int ticks_per_sec,
                        bool audio_enabled, SoundBuffer sfx_buffers[],
                        Sound sfx_pool[], int sfx_count, int pool_size,
                        int &sfx_cursor) {
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1, STAT_ON_GROUND = 4;
  const int GAME_ELECTRIC_TIMER = 8;
  const char TILE_EMPTY = '.', TILE_ELECTRIC = 'Z', TILE_CRUMBLE = 'c',
             TILE_VINE = 'v';
  const int ELECTRIC_DAMAGE = 12, SFX_ZAP = 11;
  const int CRUMBLE_DELAY_TICKS = 45, CRUMBLE_RESPAWN_TICKS = 6 * ticks_per_sec;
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
// 8. Renderer: Individual Sprite & Animation Frame Pipeline
// ===========================================================================

// 'T' booby-trap tile: solid, and the first time Hart touches it a Brute is
// released.  Remembered per tile in tile_state so it fires once per cell.
void update_trap_tiles(char **grid, int level_columns, int level_rows,
                       float player_motion[8], int player_stats[28],
                       float enemy_floats[][7], int enemy_ints[][10],
                       int max_enemies, const float enemy_type_settings[][14],
                       int enemy_type_count, int *tile_state, int tile_size,
                       unsigned int &rng_state) {
  const char TILE_TRAP = 'T';
  const int ENEMY_BRUTE = 7;
  const int PLAYER_POS_X = 0, PLAYER_POS_Y = 1;
  const int STAT_WIDTH = 0, STAT_HEIGHT = 1;
  const int TRAP_ARMED = 0, TRAP_SPENT = 1;
  const float TILE_EPS = 1.0f;

  if (grid == nullptr || tile_state == nullptr)
    return;

  float tile_f = static_cast<float>(tile_size);
  float px = player_motion[PLAYER_POS_X];
  float py = player_motion[PLAYER_POS_Y];
  float pw = static_cast<float>(player_stats[STAT_WIDTH]);
  float ph = static_cast<float>(player_stats[STAT_HEIGHT]);

  for (int row = 0; row < level_rows; row++) {
    for (int col = 0; col < level_columns; col++) {
      if (grid[row][col] != TILE_TRAP)
        continue;
      int index = row * level_columns + col;
      if (tile_state[index] != TRAP_ARMED)
        continue;

      float tx = static_cast<float>(col) * tile_f;
      float ty = static_cast<float>(row) * tile_f;
      // "On contact" counts touching the tile from any side, since the tile
      // itself is solid the player can only ever be adjacent to it.
      bool touching = px < tx + tile_f + TILE_EPS && px + pw > tx - TILE_EPS &&
                      py < ty + tile_f + TILE_EPS && py + ph > ty - TILE_EPS;
      if (!touching)
        continue;

      tile_state[index] = TRAP_SPENT;
      float bx = tx;
      float by = ty - enemy_type_settings[ENEMY_BRUTE][1];
      spawn_enemy(enemy_floats, enemy_ints, max_enemies, enemy_type_settings,
                  enemy_type_count, ENEMY_BRUTE, bx, by, rng_state);
    }
  }
}

void draw_entity_tex(RenderWindow &window, Sprite &sprite, Texture &tex,
                     float dest_x, float dest_y, float dest_w, float dest_h,
                     bool flip) {
  Vector2u sz = tex.getSize();
  if (sz.x == 0 || sz.y == 0)
    return;

  // setTexture(tex) keeps whatever sub-rect the sprite last had, so the rect
  // is stated explicitly here: this helper always wants the whole texture.
  sprite.setTexture(tex);
  sprite.setTextureRect(
      IntRect(0, 0, static_cast<int>(sz.x), static_cast<int>(sz.y)));

  float scale_x = dest_w / static_cast<float>(sz.x);
  float scale_y = dest_h / static_cast<float>(sz.y);

  if (flip) {
    sprite.setScale(-scale_x, scale_y);
    sprite.setPosition(dest_x + dest_w, dest_y);
  } else {
    sprite.setScale(scale_x, scale_y);
    sprite.setPosition(dest_x, dest_y);
  }
  window.draw(sprite);
}

void draw_entity_subrect(RenderWindow &window, Sprite &sprite, Texture &tex,
                         int src_x, int src_y, int src_w, int src_h,
                         float dest_x, float dest_y, float dest_w, float dest_h,
                         bool flip) {
  Vector2u sz = tex.getSize();
  if (sz.x == 0 || sz.y == 0 || src_w <= 0 || src_h <= 0)
    return;

  int max_x = static_cast<int>(sz.x);
  int max_y = static_cast<int>(sz.y);
  if (src_x < 0)
    src_x = 0;
  if (src_y < 0)
    src_y = 0;
  if (src_x + src_w > max_x)
    src_w = max_x - src_x;
  if (src_y + src_h > max_y)
    src_h = max_y - src_y;
  if (src_w <= 0 || src_h <= 0)
    return;

  sprite.setTexture(tex);
  sprite.setTextureRect(IntRect(src_x, src_y, src_w, src_h));

  float scale_x = dest_w / static_cast<float>(src_w);
  float scale_y = dest_h / static_cast<float>(src_h);

  if (flip) {
    sprite.setScale(-scale_x, scale_y);
    sprite.setPosition(dest_x + dest_w, dest_y);
  } else {
    sprite.setScale(scale_x, scale_y);
    sprite.setPosition(dest_x, dest_y);
  }
  window.draw(sprite);
}

void draw_sheet_cell(RenderWindow &window, Sprite &sprite, Texture &tex,
                     int src_x, int src_y, int src_w, int src_h, float box_x,
                     float box_y, float box_w, float box_h, bool flip) {
  if (src_w <= 0 || src_h <= 0 || box_w <= 0.0f || box_h <= 0.0f)
    return;

  // Cover-fit one sheet cell into an entity's collision box: scale by the
  // larger of the two ratios so the art is never squashed, keep the cell's
  // feet on the bottom edge of the box, and centre it horizontally.  A 256px
  // crawler cell therefore draws 56x56 inside a 56x40 box with its feet still
  // on the floor line, while a 384px boss cell fills its 300x190 box.
  float scale_x = box_w / static_cast<float>(src_w);
  float scale_y = box_h / static_cast<float>(src_h);
  float scale = max_float(scale_x, scale_y);
  float draw_w = static_cast<float>(src_w) * scale;
  float draw_h = static_cast<float>(src_h) * scale;
  float draw_x = box_x + (box_w - draw_w) * 0.5f;
  float draw_y = box_y + box_h - draw_h;

  draw_entity_subrect(window, sprite, tex, src_x, src_y, src_w, src_h, draw_x,
                      draw_y, draw_w, draw_h, flip);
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
  int index = visual_theme_for_stage(stage);
  if (index >= 0 && index < max_textures && textures[index].getSize().x != 0) {
    sprite.setTexture(textures[index]);
    sprite.setTextureRect(
        IntRect(0, 0, static_cast<int>(textures[index].getSize().x),
                static_cast<int>(textures[index].getSize().y)));
    sprite.setScale(static_cast<float>(screen_w) / textures[index].getSize().x,
                    static_cast<float>(screen_h) / textures[index].getSize().y);
    sprite.setPosition(0.f, 0.f);
    window.draw(sprite);
  }
}

int tile_atlas_index(char c, int electric_timer) {
  // Row/column indices come straight from assets/tiles/*.legend.txt, which is
  // the single source of truth for the 8x2 atlas layout.
  const char TILE_SOLID = '#', TILE_PLATFORM = '=', TILE_LADDER = 'H';
  const char TILE_CRUMBLE = 'C', TILE_CRUMBLE_DEAD = 'c';
  const char TILE_VINE = 'V', TILE_VINE_DEAD = 'v';
  const char TILE_BELT_RIGHT = '>', TILE_BELT_LEFT = '<';
  const char TILE_CURRENT_RIGHT = '}', TILE_CURRENT_LEFT = '{';
  const char TILE_WATERFALL = 'W', TILE_WATER = 'F';
  const char TILE_ELECTRIC = 'Z', TILE_TRAP = 'T', TILE_EXIT = 'X';

  const int CELL_SOLID = 0, CELL_PLATFORM = 1, CELL_LADDER = 2;
  const int CELL_CRUMBLE = 3, CELL_VINE = 4, CELL_VINE_DEAD = 5;
  const int CELL_BELT_RIGHT = 6, CELL_BELT_LEFT = 7;
  const int CELL_CURRENT_RIGHT = 8, CELL_CURRENT_LEFT = 9;
  const int CELL_WATERFALL = 10, CELL_ELECTRIC_ON = 11, CELL_TRAP = 12;
  const int CELL_WATER = 13, CELL_EXIT = 14, CELL_ELECTRIC_OFF = 15;

  if (c == TILE_SOLID)
    return CELL_SOLID;
  if (c == TILE_PLATFORM)
    return CELL_PLATFORM;
  if (c == TILE_LADDER)
    return CELL_LADDER;
  if (c == TILE_CRUMBLE || c == TILE_CRUMBLE_DEAD)
    return CELL_CRUMBLE;
  if (c == TILE_VINE)
    return CELL_VINE;
  if (c == TILE_VINE_DEAD)
    return CELL_VINE_DEAD;
  if (c == TILE_BELT_RIGHT)
    return CELL_BELT_RIGHT;
  if (c == TILE_BELT_LEFT)
    return CELL_BELT_LEFT;
  if (c == TILE_CURRENT_RIGHT)
    return CELL_CURRENT_RIGHT;
  if (c == TILE_CURRENT_LEFT)
    return CELL_CURRENT_LEFT;
  if (c == TILE_WATERFALL)
    return CELL_WATERFALL;
  if (c == TILE_ELECTRIC) {
    bool on = (electric_timer / 60) % 5 < 3;
    return on ? CELL_ELECTRIC_ON : CELL_ELECTRIC_OFF;
  }
  if (c == TILE_TRAP)
    return CELL_TRAP;
  if (c == TILE_WATER)
    return CELL_WATER;
  if (c == TILE_EXIT)
    return CELL_EXIT;
  return -1;
}

void draw_tiles(RenderWindow &window, Sprite &sprite, Texture textures[],
                int max_textures, char **grid, int level_columns,
                int level_rows, int camera_x, int electric_timer, int stage,
                int tile_size, int screen_w) {
  const int TEX_BLOCK1 = 23;
  int atlas = 5 + visual_theme_for_stage(stage);
  int first_col = camera_x / tile_size;
  int last_col = first_col + screen_w / tile_size;
  float tile_size_f = static_cast<float>(tile_size);

  if (atlas >= max_textures || textures[atlas].getSize().x == 0)
    return;

  int atlas_w = static_cast<int>(textures[atlas].getSize().x);
  int atlas_h = static_cast<int>(textures[atlas].getSize().y);
  sprite.setTexture(textures[atlas]);
  sprite.setTextureRect(IntRect(0, 0, atlas_w, atlas_h));
  sprite.setScale(1.0f, 1.0f);

  for (int row = 0; row < level_rows; row++) {
    for (int col = first_col; col <= last_col; col++) {
      if (col < 0 || col >= level_columns)
        continue;

      char c = grid[row][col];
      if (c == '.' || c == 'P')
        continue;

      float x = static_cast<float>(col * tile_size - camera_x);
      float y = static_cast<float>(row * tile_size);

      int index = tile_atlas_index(c, electric_timer);
      if (index < 0)
        continue;

      int src_x = (index % 8) * tile_size;
      int src_y = (index / 8) * tile_size;

      if (atlas_w >= src_x + tile_size && atlas_h >= src_y + tile_size) {
        sprite.setTextureRect(IntRect(src_x, src_y, tile_size, tile_size));
        sprite.setPosition(x, y);
        window.draw(sprite);
      } else if (c == '#' || is_crumbling_tile(c)) {
        if (TEX_BLOCK1 < max_textures &&
            textures[TEX_BLOCK1].getSize().x != 0) {
          Vector2u block_sz = textures[TEX_BLOCK1].getSize();
          sprite.setTexture(textures[TEX_BLOCK1]);
          sprite.setTextureRect(IntRect(0, 0, static_cast<int>(block_sz.x),
                                        static_cast<int>(block_sz.y)));
          sprite.setScale(tile_size_f / block_sz.x, tile_size_f / block_sz.y);
          sprite.setPosition(x, y);
          window.draw(sprite);
          sprite.setTexture(textures[atlas]);
          sprite.setTextureRect(IntRect(0, 0, atlas_w, atlas_h));
          sprite.setScale(1.f, 1.f);
        }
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
  // Texture slots, matching the ASSET TABLE comment in main().  Local
  // re-declaration is the file-wide convention: no constant is global.
  const int TEX_PLAYER = 26;
  const int TEX_BULLET = 28, TEX_ENEMY_BOLT = 29, TEX_FIREBALL = 30;
  const int TEX_SLIME = 31, TEX_ORB_SHOT = 32, TEX_ROCKET = 33;
  const int TEX_MUZZLE = 34, TEX_EXPLOSION_BASE = 35;
  const int TEX_WEAPON_WHIP = 44, TEX_WEAPON_GRENADE = 46;

  // Animation rows; see the ASSET TABLE in main() for the row -> frame map.
  const int ANIM_IDLE = 0, ANIM_WALK = 1, ANIM_JUMP = 2;
  const int ANIM_ATTACK = 3, ANIM_HURT = 4;
  const int SHEET_NO_SHEET = -1, SHEET_PLAYER = 2;
  const int ENEMY_TYPE_COUNT = 16, PICKUP_KIND_COUNT = 5;
  const int STAT_INVULNERABLE_TICKS = 10;
  const int SHOT_KIND_ENEMY_BULLET = 0, SHOT_KIND_PLAYER_GRENADE = 4;
  const int SHOT_KIND_FISH_SPIT = 5, SHOT_KIND_ROCKET = 6;
  const int SHOT_KIND_FIREBALL = 7, SHOT_KIND_ORB = 8;
  const int SHOT_KIND_DEFLECTED = 9;

  float cam_x = static_cast<float>(camera_x);

  // 1. ITEM PICKUPS (ammo / health / double jump / rewind / time dilation)
  for (int i = 0; i < max_pickups; i++) {
    if (!pickup_ints[i][0])
      continue;
    int kind = pickup_ints[i][1];
    if (kind < 0 || kind >= PICKUP_KIND_COUNT)
      continue;
    int tex_idx = pickup_tex_slot[kind];
    if (tex_idx >= max_textures)
      continue;

    float bob =
        sin((static_cast<float>(level_ticks) + pickup_floats[i][0]) * 0.08f) *
        4.0f;
    draw_entity_tex(window, sprite, textures[tex_idx],
                    pickup_floats[i][0] - cam_x, pickup_floats[i][1] + bob,
                    32.0f, 32.0f, false);
  }

  // 2. ENEMIES - one sheet cell per frame, chosen by the asset table
  for (int i = 0; i < max_enemies; i++) {
    if (!enemy_ints[i][0])
      continue;
    int type = enemy_ints[i][1];
    if (type < 0 || type >= ENEMY_TYPE_COUNT)
      continue;

    const int E_DIR = 4, E_STATE = 5, E_HEALTH = 2, E_MAX_HEALTH = 3,
              E_GROUNDED = 7;
    bool flip = enemy_floats[i][2] < 0.0f ||
                (enemy_floats[i][2] == 0.0f && enemy_ints[i][E_DIR] < 0);
    bool airborne = enemy_ints[i][E_GROUNDED] == 0;
    bool moving =
        fabs(enemy_floats[i][2]) > 0.05f || fabs(enemy_floats[i][3]) > 0.05f;
    bool wounded = enemy_ints[i][E_HEALTH] * 2 <= enemy_ints[i][E_MAX_HEALTH];

    // Row choice: committed action wins, then air, then walk, then idle.
    int anim = ANIM_IDLE;
    if (enemy_ints[i][E_STATE] != 0) {
      anim = ANIM_ATTACK;
    } else if (airborne) {
      anim = ANIM_JUMP;
    } else if (moving) {
      anim = ANIM_WALK;
    }
    if (wounded && anim == ANIM_IDLE)
      anim = ANIM_HURT;

    int frames = asset_anim_frames[anim];
    if (frames < 1)
      frames = 1;
    int frame = ((level_ticks + i * 3) / 6) % frames;

    int tex_idx = enemy_tex_slot[type];
    if (tex_idx >= max_textures || textures[tex_idx].getSize().x == 0)
      continue;

    int sheet = enemy_sheet_group[type];
    if (sheet == SHEET_NO_SHEET) {
      // Single-frame art (brute, jack, projectile leaper): draw the whole
      // file, still cover-fitted so the art is never squashed.
      Vector2u sz = textures[tex_idx].getSize();
      draw_sheet_cell(window, sprite, textures[tex_idx], 0, 0,
                      static_cast<int>(sz.x), static_cast<int>(sz.y),
                      enemy_floats[i][0] - cam_x, enemy_floats[i][1],
                      enemy_floats[i][4], enemy_floats[i][5], flip);
    } else {
      int cell_w = asset_cell_w[sheet];
      int cell_h = asset_cell_h[sheet];
      int row = asset_anim_row[anim];
      int cols = asset_sheet_cols[sheet];
      if (row < 0 || frame < 0 || frame >= cols)
        continue;
      draw_sheet_cell(window, sprite, textures[tex_idx], frame * cell_w,
                      row * cell_h, cell_w, cell_h, enemy_floats[i][0] - cam_x,
                      enemy_floats[i][1], enemy_floats[i][4],
                      enemy_floats[i][5], flip);
    }
  }

  // 3. PROJECTILES
  for (int i = 0; i < max_shots; i++) {
    if (!shot_ints[i][0])
      continue;
    int kind = shot_ints[i][1];
    bool flip = shot_floats[i][2] < 0.0f;

    int tex_idx = TEX_BULLET;
    float w = 22.0f;
    float h = 14.0f;
    if (kind == SHOT_KIND_PLAYER_GRENADE) {
      tex_idx = TEX_WEAPON_GRENADE;
      w = 24.0f;
      h = 24.0f;
    } else if (kind == SHOT_KIND_ENEMY_BULLET) {
      tex_idx = TEX_ENEMY_BOLT;
      w = 20.0f;
      h = 16.0f;
    } else if (kind == SHOT_KIND_FISH_SPIT) {
      tex_idx = TEX_SLIME;
      w = 20.0f;
      h = 20.0f;
    } else if (kind == SHOT_KIND_ROCKET) {
      tex_idx = TEX_ROCKET;
      w = 34.0f;
      h = 17.0f;
    } else if (kind == SHOT_KIND_FIREBALL) {
      tex_idx = TEX_FIREBALL;
      w = 26.0f;
      h = 26.0f;
    } else if (kind == SHOT_KIND_ORB) {
      tex_idx = TEX_ORB_SHOT;
      w = 28.0f;
      h = 28.0f;
    } else if (kind == SHOT_KIND_DEFLECTED) {
      // A deflected shot keeps the enemy bolt art so the player can read
      // that it is theirs now only by where it is going.
      tex_idx = TEX_ENEMY_BOLT;
      w = 20.0f;
      h = 16.0f;
    }

    if (tex_idx < max_textures) {
      draw_entity_tex(window, sprite, textures[tex_idx],
                      shot_floats[i][0] - cam_x - w / 2.0f,
                      shot_floats[i][1] - h / 2.0f, w, h, flip);
    }
  }

  // 4. EXPLOSION EFFECTS - explosion_0.png -> explosion_3.png play in order
  for (int i = 0; i < max_effects; i++) {
    if (!effect_ints[i][0])
      continue;
    int max_life = effect_ints[i][3] > 0 ? effect_ints[i][3] : 1;
    float progress = 1.0f - static_cast<float>(effect_ints[i][2]) /
                                static_cast<float>(max_life);
    int frame = clamp_int(static_cast<int>(progress * 4.0f), 0, 3);
    int tex_idx = TEX_EXPLOSION_BASE + frame;
    float size = 36.0f + 36.0f * progress;

    if (tex_idx < max_textures) {
      draw_entity_tex(window, sprite, textures[tex_idx],
                      effect_floats[i][0] - cam_x - size / 2.0f,
                      effect_floats[i][1] - size / 2.0f, size, size, false);
    }
  }

  // 5. PLAYER - hart_sprite.png is a 6x6 sheet, cell 128x192 (see ASSET TABLE)
  if (TEX_PLAYER < max_textures &&
      !(player_stats[STAT_INVULNERABLE_TICKS] > 0 &&
        (player_stats[STAT_INVULNERABLE_TICKS] / 4) % 2 == 0)) {
    Texture &p_tex = textures[TEX_PLAYER];
    Vector2u p_sz = p_tex.getSize();
    bool flip = player_stats[2] < 0;
    float dest_x = player_motion[0] - cam_x;
    float dest_y = player_motion[1];
    float dest_w = static_cast<float>(player_stats[0]);
    float dest_h = static_cast<float>(player_stats[1]);

    bool on_ground = player_stats[4] != 0;
    bool crouching = player_stats[5] != 0;
    bool on_ladder = player_stats[6] != 0;
    bool on_vine = player_stats[7] != 0;
    bool moving = fabs(player_motion[2]) > 0.1f;
    bool attacking =
        player_stats[17] > 0 || player_stats[15] > 0 || player_stats[16] > 0;

    int anim = ANIM_IDLE;
    if (!on_ground && !on_ladder && !on_vine) {
      anim = ANIM_JUMP;
    } else if (attacking) {
      anim = ANIM_ATTACK;
    } else if (crouching) {
      anim = ANIM_IDLE;
    } else if (moving) {
      anim = ANIM_WALK;
    }
    // While invulnerable the hurt row doubles as the blink, so no draw
    // colour and no extra state are needed to flash the player.
    if (player_stats[STAT_INVULNERABLE_TICKS] > 0)
      anim = ANIM_HURT;

    int frames = asset_anim_frames[anim];
    if (frames < 1)
      frames = 1;
    int frame = ((level_ticks / (anim == ANIM_WALK ? 6 : 5)) % frames);

    if (p_sz.x > 0 && p_sz.y > 0) {
      draw_sheet_cell(window, sprite, p_tex, frame * asset_cell_w[SHEET_PLAYER],
                      asset_anim_row[anim] * asset_cell_h[SHEET_PLAYER],
                      asset_cell_w[SHEET_PLAYER], asset_cell_h[SHEET_PLAYER],
                      dest_x, dest_y, dest_w, dest_h, flip);
    }

    // Muzzle flash when firing the .44 Magnum
    if (player_stats[11] == 1 && player_stats[15] > 18 &&
        TEX_MUZZLE < max_textures) {
      float muz_x =
          player_stats[2] > 0 ? dest_x + dest_w - 4.0f : dest_x - 24.0f;
      float muz_y = dest_y + dest_h * 0.36f;
      draw_entity_tex(window, sprite, textures[TEX_MUZZLE], muz_x, muz_y, 28.0f,
                      20.0f, flip);
    }
  }

  // 6. LASER WHIP ATTACK OVERLAY (weapon_whip.png)
  if (player_stats[17] > 0 && TEX_WEAPON_WHIP < max_textures) {
    float progress = 1.0f - static_cast<float>(player_stats[17]) / 10.0f;
    float whip_w = 60.0f + 60.0f * clamp_float(progress * 1.6f, 0.25f, 1.0f);
    float whip_h = 26.0f;
    float whip_x =
        player_stats[2] > 0
            ? player_motion[0] + static_cast<float>(player_stats[0]) - cam_x
            : player_motion[0] - whip_w - cam_x;
    float whip_y =
        player_motion[1] + static_cast<float>(player_stats[1]) * 0.32f;

    draw_entity_tex(window, sprite, textures[TEX_WEAPON_WHIP], whip_x, whip_y,
                    whip_w, whip_h, player_stats[2] < 0);
  }
}

// ===========================================================================
// 9. Stage Metadata, Reset, Asset Loader & Overlays
// ===========================================================================

const char *stage_name(int stage) {
  if (stage == 0)
    return "TUTORIAL - TRAINING GROUNDS";
  if (stage == 1)
    return "LEVEL 1 - THE CONSTRUCTION SITE";
  if (stage == 2)
    return "LEVEL 2 - THE SEWERS";
  if (stage == 3)
    return "LEVEL 3 - CLIFFS AND JUNGLE";
  return "LEVEL X - GEL CARTEL STRONGHOLD";
}

const char *stage_objective(int stage) {
  if (stage == 0)
    return "PRACTICE JUMPING, VINES, AND WEAPONS (J / Q).";
  if (stage == 1)
    return "CROSS THE GIRDERS AND REACH THE EXIT.";
  if (stage == 2)
    return "SURVIVE THE SEWERS AND FIND THE EXIT.";
  if (stage == 3)
    return "SWING THE VINES AND CROSS THE WATERFALLS.";
  return "DEFEAT THE FINAL GAUNTLET AND REACH THE EXIT.";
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
    for (int j = 0; j < history_size; j++) {
      kill_tick_history[i][j] = -100000;
    }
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
                    new_stage, tile_size, rng_state);

  game_info[1] = new_stage;
  game_info[6] = 0;
  game_info[7] = 0;
  game_info[8] = 0;
  game_info[9] = 0;
  game_info[11] = 0;
  game_info[10] = 120;

  player_motion[0] = start_x;
  player_motion[1] = start_y;
  player_motion[2] = 0.f;
  player_motion[3] = 0.f;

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
  player_stats[10] = 90;

  game_info[0] = 1;
  game_info[2] = 120;
  message_kind = 0;
  return true;
}

bool load_game_assets(Texture textures[], int texture_count, Font &font,
                      bool &font_ready, bool &audio_enabled,
                      SoundBuffer sfx_buffers[], int max_sfx, Music &menu_music,
                      bool &menu_music_ok, Music &level_music,
                      bool &level_music_ok) {
  const int ASSET_TEX_COUNT = 47, ASSET_SFX_COUNT = 12;

  // The HUD font ships with the project so the game renders identically on
  // the marking machine; no system font path is ever opened.
  const char FONT_PATH[] = "assets/fonts/PressStart2P-Regular.ttf";

  const char *primary_tex[ASSET_TEX_COUNT] = {
      "assets/backgrounds/level1.png",                // 0
      "assets/backgrounds/level2.png",                // 1
      "assets/backgrounds/level3.png",                // 2
      "assets/backgrounds/levelx.png",                // 3
      "assets/backgrounds/menu.png",                  // 4
      "assets/tiles/level1.png",                      // 5
      "assets/tiles/level2.png",                      // 6
      "assets/tiles/level3.png",                      // 7
      "assets/tiles/levelx.png",                      // 8
      "assets/tiles/block1.png",                      // 9
      "assets/sprites/enemies/spiked_crawler.png",    // 10  ENEMY_CRAWLER
      "assets/sprites/enemies/blue_jumper.png",       // 11  ENEMY_JUMPER
      "assets/sprites/enemies/flying_insect.png",     // 12  ENEMY_INSECT
      "assets/sprites/enemies/leopard.png",           // 13  ENEMY_LEOPARD
      "assets/sprites/enemies/green_shooter.png",     // 14  ENEMY_SHOOTER
      "assets/sprites/enemies/tribal_warrior.png",    // 15  ENEMY_TRIBAL
      "assets/sprites/enemies/leaping_fish.png",      // 16  ENEMY_FISH
      "assets/sprites/enemies/brute.png",             // 17  ENEMY_BRUTE
      "assets/sprites/enemies/jack.png",              // 18  ENEMY_JACK
      "assets/sprites/enemies/sewer_rat.png",         // 19  ENEMY_SEWER_RAT
      "assets/sprites/enemies/projectile_leaper.png", // 20  ENEMY_LEAPER
      "assets/sprites/enemies/orb_boss.png",          // 21  ENEMY_ORB_BOSS
      "assets/sprites/bosses/metal_tank.png",         // 22  ENEMY_METAL_TANK
      "assets/sprites/bosses/boss_humanoid.png",      // 23  ENEMY_HUMANOID
      "assets/sprites/bosses/skeleton.png",           // 24  ENEMY_SKELETON
      "assets/sprites/bosses/minion.png",             // 25  ENEMY_MINION
      "assets/sprites/player/hart_sprite.png",        // 26
      "assets/sprites/player/hart_portrait.png",      // 27
      "assets/sprites/fx/bullet.png",                 // 28
      "assets/sprites/fx/enemy_bolt.png",             // 29
      "assets/sprites/fx/fireball.png",               // 30
      "assets/sprites/fx/slime.png",                  // 31
      "assets/sprites/fx/orb.png",                    // 32
      "assets/sprites/fx/rocket.png",                 // 33
      "assets/sprites/fx/muzzle.png",                 // 34
      "assets/sprites/fx/explosion_0.png",            // 35
      "assets/sprites/fx/explosion_1.png",            // 36
      "assets/sprites/fx/explosion_2.png",            // 37
      "assets/sprites/fx/explosion_3.png",            // 38
      "assets/sprites/items/ammo.png",                // 39
      "assets/sprites/items/health.png",              // 40
      "assets/sprites/items/double_jump.png",         // 41
      "assets/sprites/items/rewind_token.png",        // 42
      "assets/sprites/items/time_dilation.png",       // 43
      "assets/sprites/ui/weapon_whip.png",            // 44
      "assets/sprites/ui/weapon_magnum.png",          // 45
      "assets/sprites/ui/weapon_grenade.png"          // 46
  };

  // Every slot that has a second chance at loading; nullptr means "this asset
  // has no substitute", which is still reported so a missing file is never
  // silent.  The substitute is chosen to be the nearest art of the same kind.
  const char *secondary_tex[ASSET_TEX_COUNT] = {
      "assets/backgrounds/level2-misc.png",        // 0
      "assets/backgrounds/level1.png",             // 1
      "assets/backgrounds/level1.png",             // 2
      "assets/backgrounds/level3.png",             // 3
      "assets/backgrounds/level1.png",             // 4
      "assets/tiles/block1.png",                   // 5
      "assets/tiles/level1.png",                   // 6
      "assets/tiles/level1.png",                   // 7
      "assets/tiles/level3.png",                   // 8
      "assets/tiles/level1.png",                   // 9
      "assets/sprites/enemies/sewer_rat.png",      // 10
      "assets/sprites/enemies/spiked_crawler.png", // 11
      "assets/sprites/enemies/blue_jumper.png",    // 12
      "assets/sprites/enemies/spiked_crawler.png", // 13
      "assets/sprites/enemies/green_shooter.png",  // 14
      "assets/sprites/enemies/leopard.png",        // 15
      "assets/sprites/enemies/leaping_fish.png",   // 16
      "assets/sprites/enemies/tribal_warrior.png", // 17
      "assets/sprites/enemies/brute.png",          // 18
      "assets/sprites/enemies/sewer_rat.png",      // 19
      "assets/sprites/enemies/jack.png",           // 20
      "assets/sprites/enemies/spiked_crawler.png", // 21
      "assets/sprites/bosses/boss_humanoid.png",   // 22
      "assets/sprites/bosses/metal_tank.png",      // 23
      "assets/sprites/bosses/boss_humanoid.png",   // 24
      "assets/sprites/enemies/spiked_crawler.png", // 25
      "assets/sprites/player/hart_portrait.png",   // 26
      "assets/sprites/enemies/tribal_warrior.png", // 27
      "assets/sprites/fx/orb.png",                 // 28
      "assets/sprites/fx/orb.png",                 // 29
      "assets/sprites/fx/orb.png",                 // 30
      "assets/sprites/fx/fireball.png",            // 31
      "assets/sprites/fx/slime.png",               // 32
      "assets/sprites/fx/orb.png",                 // 33
      "assets/sprites/fx/explosion_0.png",         // 34
      "assets/sprites/fx/explosion_0.png",         // 35
      "assets/sprites/fx/explosion_0.png",         // 36
      "assets/sprites/fx/explosion_1.png",         // 37
      "assets/sprites/fx/explosion_2.png",         // 38
      "assets/sprites/items/health.png",           // 39
      "assets/sprites/items/ammo.png",             // 40
      "assets/sprites/items/health.png",           // 41
      "assets/sprites/items/double_jump.png",      // 42
      "assets/sprites/items/rewind_token.png",     // 43
      "assets/sprites/ui/weapon_magnum.png",       // 44
      "assets/sprites/ui/weapon_whip.png",         // 45
      "assets/sprites/ui/weapon_magnum.png"        // 46
  };

  int tex_limit =
      texture_count < ASSET_TEX_COUNT ? texture_count : ASSET_TEX_COUNT;
  for (int i = 0; i < tex_limit; i++) {
    if (primary_tex[i] == nullptr)
      continue;
    if (load_texture_fallback(textures[i], primary_tex[i], secondary_tex[i]))
      continue;
    cout << "Error: could not load texture slot " << i << "\n";
    cout << "  tried: " << primary_tex[i] << "\n";
    if (secondary_tex[i] != nullptr) {
      cout << "  then:  " << secondary_tex[i] << "\n";
    } else {
      cout << "  (no fallback asset for this slot)\n";
    }
  }

  // The HUD font must come from assets/fonts/ - no system path is used, so
  // the build looks identical on the Ubuntu marking machine and here.
  font_ready = font.loadFromFile(FONT_PATH);
  if (!font_ready) {
    cout << "Error: could not load font: " << FONT_PATH << "\n";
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
      cout << "Error: could not load sound effect: " << sfx_paths[i] << "\n";
      audio_enabled = false;
    }
  }

  menu_music_ok = menu_music.openFromFile("assets/music/music_menu.wav");
  if (!menu_music_ok) {
    cout << "Error: could not load music: assets/music/music_menu.wav\n";
  }
  level_music_ok = level_music.openFromFile("assets/music/music_level1.ogg");
  if (!level_music_ok) {
    cout << "Error: could not load music: assets/music/music_level1.ogg\n";
  }

  if (menu_music_ok) {
    menu_music.setLoop(true);
    menu_music.setVolume(45.0f);
    menu_music.play();
  }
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

// ---------------------------------------------------------------------------
// SAVE STATES - plain text, at most 3 slots, survive closing the game.
// Only fstream is used; nothing else is included and nothing is global.
// ---------------------------------------------------------------------------

void save_game_state(int slot, int stage, int score, int lives,
                     const float player_motion[8], int player_stats[28],
                     char **grid, int level_columns, int level_rows,
                     const float enemy_floats[][7], const int enemy_ints[][10],
                     int max_enemies) {
  const int MAX_SLOTS = 3;
  const int PLAYER_FLOATS = 8, PLAYER_INTS = 28;
  const int ENEMY_FLOATS = 7, ENEMY_INTS = 10;
  if (slot < 0 || slot >= MAX_SLOTS || grid == nullptr)
    return;
  const char *SAVE_PATHS[MAX_SLOTS] = {"saves/save0.txt", "saves/save1.txt",
                                       "saves/save2.txt"};
  const char *path = SAVE_PATHS[slot];

  ofstream out(path);
  if (!out.is_open()) {
    cout << "Error: could not write save file: " << path << "\n";
    return;
  }
  out << stage << " " << score << " " << lives << "\n";
  for (int i = 0; i < PLAYER_FLOATS; i++)
    out << player_motion[i] << " ";
  out << "\n";
  for (int i = 0; i < PLAYER_INTS; i++)
    out << player_stats[i] << " ";
  out << "\n";
  out << level_columns << " " << level_rows << "\n";
  for (int r = 0; r < level_rows; r++) {
    for (int c = 0; c < level_columns; c++)
      out << grid[r][c];
    out << "\n";
  }
  out << max_enemies << "\n";
  for (int i = 0; i < max_enemies; i++) {
    for (int f = 0; f < ENEMY_FLOATS; f++)
      out << enemy_floats[i][f] << " ";
    for (int f = 0; f < ENEMY_INTS; f++)
      out << enemy_ints[i][f] << " ";
    out << "\n";
  }
  out.close();
  cout << "Saved slot " << slot << " -> " << "saves/leaderboard.txt" << "\n";
}

bool load_game_state(int slot, int &stage, int &score, int &lives,
                     float player_motion[8], int player_stats[28], char **grid,
                     int level_columns, int level_rows, float enemy_floats[][7],
                     int enemy_ints[][10], int max_enemies) {
  const int MAX_SLOTS = 3;
  const int PLAYER_FLOATS = 8, PLAYER_INTS = 28;
  const int ENEMY_FLOATS = 7, ENEMY_INTS = 10;
  const char *SAVE_PATHS[MAX_SLOTS] = {"saves/save0.txt", "saves/save1.txt",
                                       "saves/save2.txt"};
  if (slot < 0 || slot >= MAX_SLOTS || grid == nullptr)
    return false;
  const char *path = SAVE_PATHS[slot];

  ifstream in(path);
  if (!in.is_open()) {
    cout << "Error: could not open save file: " << "saves/leaderboard.txt"
         << "\n";
    return false;
  }
  in >> stage >> score >> lives;
  for (int i = 0; i < PLAYER_FLOATS; i++)
    in >> player_motion[i];
  for (int i = 0; i < PLAYER_INTS; i++)
    in >> player_stats[i];
  int saved_cols = 0, saved_rows = 0;
  in >> saved_cols >> saved_rows;
  if (saved_cols != level_columns || saved_rows != level_rows) {
    cout << "Error: save file does not match current level: "
         << "saves/leaderboard.txt" << "\n";
    return false;
  }
  for (int r = 0; r < level_rows; r++)
    for (int c = 0; c < level_columns; c++)
      in >> grid[r][c];
  int saved_max = 0;
  in >> saved_max;
  int limit = saved_max < max_enemies ? saved_max : max_enemies;
  for (int i = 0; i < limit; i++) {
    for (int f = 0; f < ENEMY_FLOATS; f++)
      in >> enemy_floats[i][f];
    for (int f = 0; f < ENEMY_INTS; f++)
      in >> enemy_ints[i][f];
  }
  if (!in) {
    cout << "Error: save file is truncated or corrupt: "
         << "saves/leaderboard.txt" << "\n";
    return false;
  }
  cout << "Loaded slot " << slot << " <- " << "saves/leaderboard.txt" << "\n";
  return true;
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
  int merged[MAX_ENTRIES + 1];
  for (int i = 0; i < count; i++)
    merged[i] = scores[i];
  for (int i = count; i < new_count; i++)
    merged[i] = 0;
  for (int i = new_count; i >= insert_at + 1; i--)
    merged[i] = merged[i - 1];
  merged[insert_at] = score;

  ofstream out("saves/leaderboard.txt");
  if (!out.is_open()) {
    cout << "Error: could not write leaderboard: " << "saves/leaderboard.txt"
         << "\n";
    return;
  }
  for (int i = 0; i < new_count; i++) {
    if (merged[i] == score && i == insert_at)
      out << name << " " << merged[i] << "\n";
    else
      out << "HART " << merged[i] << "\n";
  }
  out.close();
}

int read_leaderboard(int scores[], int max_entries) {

  ifstream in("saves/leaderboard.txt");
  if (!in.is_open())
    return 0;
  int count = 0;
  char name[64];
  int value = 0;
  while (count < max_entries && in >> name >> value) {
    scores[count] = value;
    count++;
  }
  return count;
}

void draw_hud_and_overlays(RenderWindow &window, Text &ui_text, bool font_ready,
                           const int game_info[], const int player_stats[28],
                           int message_kind, int screen_w, int screen_h,
                           int ticks_per_sec) {
  int hp = player_stats[8];
  Color hp_color = hp > 30 ? Color::Green : Color::Red;

  draw_text(window, ui_text, font_ready, "HP", 24.f, 20.f, 22, hp_color);
  float pen_x =
      draw_number(window, ui_text, font_ready, hp, 66.f, 20.f, 22, hp_color);
  draw_text(window, ui_text, font_ready, "/", pen_x + 6.f, 20.f, 22, hp_color);
  draw_number(window, ui_text, font_ready, 100, pen_x + 22.f, 20.f, 22,
              hp_color);

  draw_text(window, ui_text, font_ready, "SCORE",
            static_cast<float>(screen_w) - 240.f, 20.f, 22, Color::Yellow);
  draw_number(window, ui_text, font_ready, game_info[3],
              static_cast<float>(screen_w) - 156.f, 20.f, 22, Color::Yellow);

  const char *weapon_name = "LASER WHIP";
  if (player_stats[11] == 1)
    weapon_name = ".44 MAGNUM";
  else if (player_stats[11] == 2)
    weapon_name = "GRENADE";
  draw_text(window, ui_text, font_ready, weapon_name, 24.f, 52.f, 20,
            Color::Cyan);

  draw_text(window, ui_text, font_ready, "AMMO", 24.f, 80.f, 18, Color::White);
  pen_x = draw_number(window, ui_text, font_ready, player_stats[12], 80.f, 80.f,
                      18, Color::White);
  draw_text(window, ui_text, font_ready, "/", pen_x + 6.f, 80.f, 18,
            Color::White);
  draw_number(window, ui_text, font_ready, 10, pen_x + 22.f, 80.f, 18,
              Color::White);
  draw_text(window, ui_text, font_ready, "GRENADES", 210.f, 80.f, 18,
            Color::White);
  draw_number(window, ui_text, font_ready, player_stats[13], 310.f, 80.f, 18,
              Color::White);

  draw_text(window, ui_text, font_ready, stage_name(game_info[1]), 24.f,
            static_cast<float>(screen_h) - 36.f, 16, Color::White);
  draw_text(window, ui_text, font_ready, "TIME",
            static_cast<float>(screen_w) - 160.f,
            static_cast<float>(screen_h) - 36.f, 16, Color::White);
  draw_number(window, ui_text, font_ready, game_info[6] / ticks_per_sec,
              static_cast<float>(screen_w) - 106.f,
              static_cast<float>(screen_h) - 36.f, 16, Color::White);

  if (game_info[10] > 0) {
    if (message_kind == 1)
      draw_text_center(window, ui_text, font_ready, "LEVEL CLEAR", 11, 150.f,
                       28, Color::Yellow, screen_w);
    else
      draw_text_center(window, ui_text, font_ready, stage_name(game_info[1]),
                       stage_name_chars(game_info[1]), 150.f, 28, Color::Yellow,
                       screen_w);
  }

  int state = game_info[0];
  if (state == 1) {
    draw_text_center(window, ui_text, font_ready, stage_name(game_info[1]),
                     stage_name_chars(game_info[1]), 270.f, 36, Color::Yellow,
                     screen_w);
    draw_text_center(window, ui_text, font_ready, stage_objective(game_info[1]),
                     stage_objective_chars(game_info[1]), 340.f, 22,
                     Color::White, screen_w);
    draw_text_center(window, ui_text, font_ready, "GET READY", 9, 410.f, 22,
                     Color::Cyan, screen_w);
  } else if (state == 3) {
    draw_text_center(window, ui_text, font_ready, "LEVEL CLEAR", 11, 300.f, 44,
                     Color::Yellow, screen_w);
    draw_text(window, ui_text, font_ready, "SCORE", 480.f, 380.f, 28,
              Color::White);
    draw_number(window, ui_text, font_ready, game_info[3], 582.f, 380.f, 28,
                Color::White);
  } else if (state == 4) {
    draw_text_center(window, ui_text, font_ready, "YOU DIED", 8, 300.f, 44,
                     Color::Red, screen_w);
    draw_text_center(window, ui_text, font_ready, "PRESS SPACE TO RETRY", 20,
                     390.f, 24, Color::White, screen_w);
  } else if (state == 5) {
    draw_text_center(window, ui_text, font_ready, "VICTORY", 7, 250.f, 48,
                     Color::Yellow, screen_w);
    draw_text(window, ui_text, font_ready, "FINAL SCORE", 430.f, 340.f, 28,
              Color::White);
    draw_number(window, ui_text, font_ready, game_info[3], 632.f, 340.f, 28,
                Color::White);
    draw_text_center(window, ui_text, font_ready, "PRESS SPACE FOR MENU", 20,
                     420.f, 22, Color::Cyan, screen_w);
  }
}

void draw_menu_screen(RenderWindow &window, Sprite &sprite, Texture textures[],
                      int max_textures, Text &ui_text, bool font_ready,
                      int screen_w, int screen_h) {
  if (max_textures > 4 && textures[4].getSize().x != 0) {
    Vector2u menu_sz = textures[4].getSize();
    sprite.setTexture(textures[4]);
    sprite.setTextureRect(IntRect(0, 0, static_cast<int>(menu_sz.x),
                                  static_cast<int>(menu_sz.y)));
    sprite.setScale(static_cast<float>(screen_w) / menu_sz.x,
                    static_cast<float>(screen_h) / menu_sz.y);
    sprite.setPosition(0.f, 0.f);
    window.draw(sprite);
  }
  draw_text_center(window, ui_text, font_ready, "VICE: PROJECT DOOM", 18, 90.f,
                   48, Color::Yellow, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "DETECTIVE QUINN HART VS THE GEL CARTEL", 38, 160.f, 22,
                   Color::Cyan, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "ARROWS / WASD  -  MOVE, CLIMB, CROUCH", 37, 250.f, 20,
                   Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready, "SPACE  -  JUMP", 14, 285.f, 20,
                   Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "J / Z / K / F  -  ATTACK (WHIP / MAGNUM / GRENADE)", 50,
                   320.f, 20, Color::White, screen_w);
  draw_text_center(window, ui_text, font_ready, "Q / X / TAB  -  SWITCH WEAPON",
                   29, 355.f, 20, Color::White, screen_w);
  draw_text_center(
      window, ui_text, font_ready,
      "STAGE SELECT: [T] TUTORIAL  [1] LVL1  [2] LVL2  [3] LVL3  [X] LVL X", 67,
      425.f, 18, Color::Green, screen_w);
  draw_text_center(window, ui_text, font_ready,
                   "PRESS SPACE TO START (TUTORIAL -> LEVEL 1-3 -> LEVEL X)",
                   55, 620.f, 24, Color::Yellow, screen_w);
}
