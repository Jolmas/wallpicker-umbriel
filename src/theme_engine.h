#ifndef UMB_THEME_ENGINE_H
#define UMB_THEME_ENGINE_H

#include <glib.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  char bg_deep[8];
  char bg_bar[8];
  char bg_card[8];
  char bg_elevated[8];
  char bg_border[8];
  char fg_main[8];
  char fg_muted1[8];
  char fg_muted2[8];
  char accent1[8];
  char accent2[8];
  char accent3[8];
  char ansi_red[8];
  char ansi_green[8];
  char ansi_yellow[8];
  char ansi_blue[8];
  char ansi_magenta[8];
  char ansi_cyan[8];
  gboolean is_mono;
} UmbPalette;

typedef struct {
  gboolean quickshell;
  gboolean waybar;
  gboolean hyprpanel;
  gboolean ags;
  gboolean eww;
  gboolean polybar;
  gboolean swaync;
  gboolean kitty;
  gboolean foot;
  gboolean ghostty;
  gboolean alacritty;
  gboolean wezterm;
  gboolean starship;
  gboolean hyprland;
  gboolean niri;
  gboolean sway;
  gboolean rofi;
  gboolean wofi;
  gboolean fuzzel;
  gboolean hyprlock;
  gboolean notif;
  gboolean gtk34;
  gboolean pywalfox;
  gboolean neovim;
  gboolean btop;
  gboolean yazi;
  gboolean cava;
  gboolean vesktop;
  gboolean discord_clients;
  gboolean hook;
  gboolean light_mode;
  char transition[16];
} UmbThemeSettings;

void umb_theme_init(void);
void umb_theme_load_settings(void);
void umb_theme_save_settings(void);
const UmbThemeSettings *umb_theme_get_settings(void);
void umb_theme_set_settings(const UmbThemeSettings *s);

void umb_theme_apply_wallpaper(const char *path, gboolean is_video, gboolean sync_colors);
gboolean umb_theme_extract_palette(const char *media_path, UmbPalette *pal);
void umb_theme_sync_all_themes(const UmbPalette *pal);
void umb_theme_get_active_palette(UmbPalette *pal);
const char *umb_theme_sanitize_transition(const char *t);

#ifdef __cplusplus
}
#endif

#endif
