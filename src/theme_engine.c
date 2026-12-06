#define _GNU_SOURCE
#include "theme_engine.h"

#include <ctype.h>
#include <dirent.h>
#include <gio/gio.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <utime.h>
#include <sys/time.h>

#ifndef MAX
#define MAX(a,b) ((a)>(b)?(a):(b))
#endif
#ifndef MIN
#define MIN(a,b) ((a)<(b)?(a):(b))
#endif
#ifndef CLAMP
#define CLAMP(x,lo,hi) (MIN(MAX((x),(lo)),(hi)))
#endif

#define MAX_PIX 4096
#define K_CLUSTERS 6

typedef UmbPalette Palette;

static UmbThemeSettings g_cfg = {
    .quickshell = TRUE,
    .waybar = FALSE,
    .hyprpanel = FALSE,
    .ags = FALSE,
    .eww = FALSE,
    .polybar = FALSE,
    .swaync = FALSE,
    .kitty = FALSE,
    .foot = FALSE,
    .ghostty = FALSE,
    .alacritty = FALSE,
    .wezterm = FALSE,
    .starship = TRUE,
    .hyprland = TRUE,
    .niri = FALSE,
    .sway = FALSE,
    .rofi = FALSE,
    .wofi = FALSE,
    .fuzzel = FALSE,
    .hyprlock = FALSE,
    .notif = FALSE,
    .gtk34 = FALSE,
    .pywalfox = FALSE,
    .neovim = FALSE,
    .btop = FALSE,
    .yazi = FALSE,
    .cava = FALSE,
    .vesktop = TRUE,
    .discord_clients = FALSE,
    .hook = TRUE,
    .light_mode = FALSE,
    .transition = "wave",
};

const UmbThemeSettings *umb_theme_get_settings(void){ return &g_cfg; }
void umb_theme_set_settings(const UmbThemeSettings *s){ if(s) g_cfg = *s; }

static const char *VID_EXTS[] = {"mp4", "mkv", "webm", "mov", "avi", "m4v",
                                 "flv", "ts",  "ogv",  "wmv", NULL};
static gboolean has_ext(const char *name, const char **exts, char *out_ext,
                        size_t cap) {
  const char *dot = strrchr(name, '.');
  if (!dot || dot[1] == '\0')
    return FALSE;
  dot++;
  for (int i = 0; exts[i]; i++) {
    if (strcasecmp(dot, exts[i]) == 0) {
      if (out_ext && cap > 0) {
        size_t j = 0;
        for (; dot[j] && j + 1 < cap; j++)
          out_ext[j] = (char)toupper((unsigned char)dot[j]);
        out_ext[j] = '\0';
      }
      return TRUE;
    }
  }
  return FALSE;
}


static gboolean file_non_empty(const char *path) {
  struct stat st;
  if (stat(path, &st) != 0)
    return FALSE;
  return st.st_size > 100;
}

static const char *TRANSITION_MODES[] = {"wave",  "grow", "wipe",
                                         "outer", "fade", "random", NULL};

static const char *sanitize_transition(const char *t) {
  if (!t || t[0] == '\0')
    return "wave";
  for (int i = 0; TRANSITION_MODES[i]; i++) {
    if (strcasecmp(t, TRANSITION_MODES[i]) == 0)
      return TRANSITION_MODES[i];
  }
  return "wave";
}


void umb_theme_load_settings(void) {
  char *cfgdir = g_build_filename(g_get_user_config_dir(), "umbriel-wallpicker", NULL);
  g_mkdir_with_parents(cfgdir, 0755);
  g_free(cfgdir);

  char *path = g_build_filename(g_get_user_config_dir(),
                                "umbriel-wallpicker", "theme.conf", NULL);
  char *txt = NULL;
  if (g_file_get_contents(path, &txt, NULL, NULL)) {
    char **lines = g_strsplit(txt, "\n", -1);
    for (int i = 0; lines[i]; i++) {
      g_strstrip(lines[i]);
      if (lines[i][0] == '\0' || lines[i][0] == '#')
        continue;
      char *eq = strchr(lines[i], '=');
      if (!eq)
        continue;
      *eq = '\0';
      const char *k = lines[i];
      const char *val = eq + 1;
      gboolean v = (atoi(val) != 0);
      if (strcmp(k, "quickshell") == 0)
        g_cfg.quickshell = v;
      else if (strcmp(k, "waybar") == 0)
        g_cfg.waybar = v;
      else if (strcmp(k, "hyprpanel") == 0)
        g_cfg.hyprpanel = v;
      else if (strcmp(k, "ags") == 0)
        g_cfg.ags = v;
      else if (strcmp(k, "eww") == 0)
        g_cfg.eww = v;
      else if (strcmp(k, "polybar") == 0)
        g_cfg.polybar = v;
      else if (strcmp(k, "swaync") == 0)
        g_cfg.swaync = v;
      else if (strcmp(k, "kitty") == 0)
        g_cfg.kitty = v;
      else if (strcmp(k, "foot") == 0)
        g_cfg.foot = v;
      else if (strcmp(k, "ghostty") == 0)
        g_cfg.ghostty = v;
      else if (strcmp(k, "alacritty") == 0)
        g_cfg.alacritty = v;
      else if (strcmp(k, "wezterm") == 0)
        g_cfg.wezterm = v;
      else if (strcmp(k, "starship") == 0)
        g_cfg.starship = v;
      else if (strcmp(k, "hyprland") == 0)
        g_cfg.hyprland = v;
      else if (strcmp(k, "niri") == 0)
        g_cfg.niri = v;
      else if (strcmp(k, "sway") == 0)
        g_cfg.sway = v;
      else if (strcmp(k, "vesktop") == 0)
        g_cfg.vesktop = v;
      else if (strcmp(k, "discord_clients") == 0)
        g_cfg.discord_clients = v;
      else if (strcmp(k, "rofi") == 0)
        g_cfg.rofi = v;
      else if (strcmp(k, "wofi") == 0)
        g_cfg.wofi = v;
      else if (strcmp(k, "fuzzel") == 0)
        g_cfg.fuzzel = v;
      else if (strcmp(k, "hyprlock") == 0)
        g_cfg.hyprlock = v;
      else if (strcmp(k, "notif") == 0)
        g_cfg.notif = v;
      else if (strcmp(k, "gtk34") == 0)
        g_cfg.gtk34 = v;
      else if (strcmp(k, "pywalfox") == 0)
        g_cfg.pywalfox = v;
      else if (strcmp(k, "neovim") == 0)
        g_cfg.neovim = v;
      else if (strcmp(k, "btop") == 0)
        g_cfg.btop = v;
      else if (strcmp(k, "yazi") == 0)
        g_cfg.yazi = v;
      else if (strcmp(k, "cava") == 0)
        g_cfg.cava = v;
      else if (strcmp(k, "hook") == 0)
        g_cfg.hook = v;
      else if (strcmp(k, "light_mode") == 0)
        g_cfg.light_mode = v;
      else if (strcmp(k, "transition") == 0)
        snprintf(g_cfg.transition, sizeof(g_cfg.transition), "%s",
                 sanitize_transition(val));
    }
    g_strfreev(lines);
    g_free(txt);
  }
  g_free(path);
}

void umb_theme_save_settings(void) {
  char *dir = g_build_filename(g_get_user_config_dir(), "umbriel-wallpicker", NULL);
  g_mkdir_with_parents(dir, 0755);
  g_free(dir);

  char *path = g_build_filename(g_get_user_config_dir(),
                                "umbriel-wallpicker", "theme.conf", NULL);
  char *out = g_strdup_printf(
      "quickshell=%d\nwaybar=%d\nhyprpanel=%d\nags=%d\neww=%d\npolybar=%d\n"
      "swaync=%d\nkitty=%d\nfoot=%d\nghostty=%d\nalacritty=%d\nwezterm=%d\n"
      "starship=%d\nhyprland=%d\nniri=%d\nsway=%d\nrofi=%d\nwofi=%d\n"
      "fuzzel=%d\nhyprlock=%d\nnotif=%d\ngtk34=%d\npywalfox=%d\nneovim=%d\n"
      "btop=%d\nyazi=%d\ncava=%d\nvesktop=%d\ndiscord_clients=%d\nhook=%d\n"
      "light_mode=%d\ntransition=%s\n",
      g_cfg.quickshell ? 1 : 0, g_cfg.waybar ? 1 : 0,
      g_cfg.hyprpanel ? 1 : 0, g_cfg.ags ? 1 : 0,
      g_cfg.eww ? 1 : 0, g_cfg.polybar ? 1 : 0,
      g_cfg.swaync ? 1 : 0, g_cfg.kitty ? 1 : 0,
      g_cfg.foot ? 1 : 0, g_cfg.ghostty ? 1 : 0,
      g_cfg.alacritty ? 1 : 0, g_cfg.wezterm ? 1 : 0,
      g_cfg.starship ? 1 : 0, g_cfg.hyprland ? 1 : 0,
      g_cfg.niri ? 1 : 0, g_cfg.sway ? 1 : 0,
      g_cfg.rofi ? 1 : 0, g_cfg.wofi ? 1 : 0,
      g_cfg.fuzzel ? 1 : 0, g_cfg.hyprlock ? 1 : 0,
      g_cfg.notif ? 1 : 0, g_cfg.gtk34 ? 1 : 0,
      g_cfg.pywalfox ? 1 : 0, g_cfg.neovim ? 1 : 0,
      g_cfg.btop ? 1 : 0, g_cfg.yazi ? 1 : 0,
      g_cfg.cava ? 1 : 0, g_cfg.vesktop ? 1 : 0,
      g_cfg.discord_clients ? 1 : 0, g_cfg.hook ? 1 : 0,
      g_cfg.light_mode ? 1 : 0,
      sanitize_transition(g_cfg.transition));
  g_file_set_contents(path, out, -1, NULL);
  g_free(out);
  g_free(path);
}

static void rgb_to_hsl(double r, double g, double b, double *h, double *s,
                       double *l) {
  double mx = fmax(r, fmax(g, b));
  double mn = fmin(r, fmin(g, b));
  *l = (mx + mn) / 2.0;
  if (mx == mn) {
    *h = 0.0;
    *s = 0.0;
    return;
  }
  double d = mx - mn;
  *s = (*l > 0.5) ? d / (2.0 - mx - mn) : d / (mx + mn);
  if (mx == r)
    *h = (g - b) / d + (g < b ? 6.0 : 0.0);
  else if (mx == g)
    *h = (b - r) / d + 2.0;
  else
    *h = (r - g) / d + 4.0;
  *h /= 6.0;
}

static double hue2rgb(double p, double q, double t) {
  if (t < 0.0)
    t += 1.0;
  if (t > 1.0)
    t -= 1.0;
  if (t < 1.0 / 6.0)
    return p + (q - p) * 6.0 * t;
  if (t < 1.0 / 2.0)
    return q;
  if (t < 2.0 / 3.0)
    return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
  return p;
}

static void hsl_to_rgb(double h, double s, double l, double *r, double *g,
                       double *b) {
  while (h < 0.0)
    h += 1.0;
  while (h >= 1.0)
    h -= 1.0;
  s = CLAMP(s, 0.0, 1.0);
  l = CLAMP(l, 0.0, 1.0);
  if (s == 0.0) {
    *r = *g = *b = l;
  } else {
    double q = l < 0.5 ? l * (1.0 + s) : l + s - l * s;
    double p = 2.0 * l - q;
    *r = hue2rgb(p, q, h + 1.0 / 3.0);
    *g = hue2rgb(p, q, h);
    *b = hue2rgb(p, q, h - 1.0 / 3.0);
  }
}

static void hsl_to_hex(double h, double s, double l, char out[8]) {
  double r, g, b;
  hsl_to_rgb(h, s, l, &r, &g, &b);
  int ri = CLAMP((int)llround(r * 255.0), 0, 255);
  int gi = CLAMP((int)llround(g * 255.0), 0, 255);
  int bi = CLAMP((int)llround(b * 255.0), 0, 255);
  snprintf(out, 8, "#%02x%02x%02x", ri, gi, bi);
}

static void hex_to_rgb(const char *hex, double *r, double *g, double *b) {
  unsigned int ri = 0, gi = 0, bi = 0;
  if (hex && hex[0] == '#')
    sscanf(hex + 1, "%02x%02x%02x", &ri, &gi, &bi);
  *r = ri / 255.0;
  *g = gi / 255.0;
  *b = bi / 255.0;
}

static void blend_hex(double base_h, double s, double l, const char *accent_hex,
                      double mix, char out[8]) {
  double r1, g1, b1, r2, g2, b2;
  hsl_to_rgb(base_h, s, l, &r1, &g1, &b1);
  hex_to_rgb(accent_hex, &r2, &g2, &b2);
  double r = r1 * (1.0 - mix) + r2 * mix;
  double g = g1 * (1.0 - mix) + g2 * mix;
  double b = b1 * (1.0 - mix) + b2 * mix;
  int ri = CLAMP((int)llround(r * 255.0), 0, 255);
  int gi = CLAMP((int)llround(g * 255.0), 0, 255);
  int bi = CLAMP((int)llround(b * 255.0), 0, 255);
  snprintf(out, 8, "#%02x%02x%02x", ri, gi, bi);
}

static double hue_dist(double h1, double h2) {
  double d = fabs(h1 - h2);
  if (d > 0.5)
    d = 1.0 - d;
  return d;
}

static void ensure_unique_hex(char hex[8], char used[][8], int count) {
  for (int tries = 0; tries < 24; tries++) {
    gboolean dup = FALSE;
    for (int i = 0; i < count; i++) {
      if (strcasecmp(hex, used[i]) == 0) {
        dup = TRUE;
        break;
      }
    }
    if (!dup)
      return;
    unsigned int r = 0, g = 0, b = 0;
    sscanf(hex + 1, "%02x%02x%02x", &r, &g, &b);
    b = (b + 1) & 0xFF;
    snprintf(hex, 8, "#%02x%02x%02x", r, g, b);
  }
}

static void populate_harmonious_ansi(Palette *pal) {
  if (pal->is_mono) {
    snprintf(pal->ansi_red, 8, "#c2c2ca");
    snprintf(pal->ansi_green, 8, "#d4d4dc");
    snprintf(pal->ansi_yellow, 8, "#e6e6ec");
    snprintf(pal->ansi_blue, 8, "#b0b0ba");
    snprintf(pal->ansi_magenta, 8, "#d8d8e0");
    snprintf(pal->ansi_cyan, 8, "#f0f0f5");
  } else {
    // Blend the base color into terminal colors to match the background
    blend_hex(0.98, 0.72, 0.70, pal->accent1, 0.28, pal->ansi_red);
    blend_hex(0.36, 0.56, 0.72, pal->accent2, 0.28, pal->ansi_green);
    blend_hex(0.11, 0.72, 0.75, pal->accent1, 0.30, pal->ansi_yellow);
    blend_hex(0.58, 0.68, 0.72, pal->accent1, 0.28, pal->ansi_blue);
    blend_hex(0.84, 0.62, 0.74, pal->accent2, 0.28, pal->ansi_magenta);
    blend_hex(0.49, 0.58, 0.72, pal->accent2, 0.30, pal->ansi_cyan);
  }
}

static void read_saved_palette(Palette *pal, char out_old[11][8]) {
  char def_h[11][8] = {"#100d0c", "#171312", "#241e1c", "#3d322e",
                       "#2b2421", "#ede5e0", "#756861", "#9a8a82",
                       "#f4a58d", "#dde8c2", "#f7f0d6"};
  for (int i = 0; i < 11; i++)
    memcpy(out_old[i], def_h[i], 8);

  char *state_path = g_build_filename(g_get_user_config_dir(),
                                      "umbriel-wallpicker", "palette.state", NULL);
  char *st_txt = NULL;
  if (g_file_get_contents(state_path, &st_txt, NULL, NULL)) {
    char *line = st_txt;
    int idx = 0;
    while (line && idx < 11) {
      char *nl = strchr(line, '\n');
      if (nl)
        *nl = '\0';
      if (line[0] == '#' && strlen(line) >= 7) {
        memcpy(out_old[idx], line, 7);
        out_old[idx][7] = '\0';
        idx++;
      }
      line = nl ? nl + 1 : NULL;
    }
    g_free(st_txt);
  }
  g_free(state_path);

  if (pal) {
    memcpy(pal->bg_deep, out_old[0], 8);
    memcpy(pal->bg_bar, out_old[1], 8);
    memcpy(pal->bg_card, out_old[2], 8);
    memcpy(pal->bg_elevated, out_old[3], 8);
    memcpy(pal->bg_border, out_old[4], 8);
    memcpy(pal->fg_main, out_old[5], 8);
    memcpy(pal->fg_muted1, out_old[6], 8);
    memcpy(pal->fg_muted2, out_old[7], 8);
    memcpy(pal->accent1, out_old[8], 8);
    memcpy(pal->accent2, out_old[9], 8);
    memcpy(pal->accent3, out_old[10], 8);
    unsigned int r = 0, g = 0, b = 0;
    sscanf(pal->accent1 + 1, "%02x%02x%02x", &r, &g, &b);
    double h, s, l;
    rgb_to_hsl(r / 255.0, g / 255.0, b / 255.0, &h, &s, &l);
    pal->is_mono = (s < 0.08);
    populate_harmonious_ansi(pal);
  }
}

static void extract_palette(const char *media_path, const char *thumb_path,
                            gboolean is_video, Palette *pal) {
  double *pr = g_new0(double, MAX_PIX);
  double *pg = g_new0(double, MAX_PIX);
  double *pb = g_new0(double, MAX_PIX);
  int npix = 0;

  const char *fast_src = (thumb_path && file_non_empty(thumb_path))
                             ? thumb_path
                             : (!is_video ? media_path : NULL);
  if (fast_src) {
    GdkPixbuf *pix =
        gdk_pixbuf_new_from_file_at_scale(fast_src, 64, 64, FALSE, NULL);
    if (pix) {
      int w = gdk_pixbuf_get_width(pix);
      int h = gdk_pixbuf_get_height(pix);
      int nc = gdk_pixbuf_get_n_channels(pix);
      int rs = gdk_pixbuf_get_rowstride(pix);
      const guchar *data = gdk_pixbuf_get_pixels(pix);
      for (int y = 0; y < h && npix < MAX_PIX; y++) {
        for (int x = 0; x < w && npix < MAX_PIX; x++) {
          const guchar *p = data + y * rs + x * nc;
          if (nc >= 4 && p[3] < 128)
            continue;
          pr[npix] = p[0] / 255.0;
          pg[npix] = p[1] / 255.0;
          pb[npix] = p[2] / 255.0;
          npix++;
        }
      }
      g_object_unref(pix);
    }
  }

  if (npix < 64) {
    npix = 0;
    char *q = g_shell_quote(media_path);
    unsigned char buf[MAX_PIX * 3];
    size_t n = 0;

  if (is_video) {
      char *cmd =
          g_strdup_printf("ffmpeg -y -loglevel error -ss 00:00:01 -i %s "
                          "-vframes 1 -vf scale=64:64:flags=fast_bilinear -f "
                          "rawvideo -pix_fmt rgb24 - 2>/dev/null",
                          q);
      FILE *fp = popen(cmd, "r");
      if (fp) {
        n = fread(buf, 1, sizeof(buf), fp);
        pclose(fp);
      }
      g_free(cmd);
    }
    if (n < 64 * 3) {
      char *cmd = g_strdup_printf("ffmpeg -y -loglevel error -i %s -vframes 1 "
                                  "-vf scale=64:64:flags=fast_bilinear -f "
                                  "rawvideo -pix_fmt rgb24 - 2>/dev/null",
                                  q);
      FILE *fp = popen(cmd, "r");
      if (fp) {
        n = fread(buf, 1, sizeof(buf), fp);
        pclose(fp);
      }
      g_free(cmd);
    }
    g_free(q);

    size_t cnt = n / 3;
    if (cnt > MAX_PIX)
      cnt = MAX_PIX;
    for (size_t i = 0; i < cnt; i++) {
      pr[i] = buf[i * 3] / 255.0;
      pg[i] = buf[i * 3 + 1] / 255.0;
      pb[i] = buf[i * 3 + 2] / 255.0;
      npix++;
    }
  }

  double sat_sum = 0.0, luma_sum = 0.0;
  int colorful_cnt = 0;
  double dark_sin = 0.0, dark_cos = 0.0, dark_w = 0.0;

  for (int i = 0; i < npix; i++) {
    double h, s, l;
    rgb_to_hsl(pr[i], pg[i], pb[i], &h, &s, &l);
    sat_sum += s;
    luma_sum += l;
    if (s > 0.16 && l > 0.08 && l < 0.94)
      colorful_cnt++;
    if (l < 0.42 && s > 0.10) {
      double ang = h * 2.0 * M_PI;
      double wt = (0.45 - l) * s;
      dark_sin += sin(ang) * wt;
      dark_cos += cos(ang) * wt;
      dark_w += wt;
    }
  }

  double avg_sat = npix > 0 ? (sat_sum / npix) : 0.0;
  double avg_luma = npix > 0 ? (luma_sum / npix) : 0.2;
  double colorful_ratio = npix > 0 ? ((double)colorful_cnt / npix) : 0.0;
  gboolean use_light = (g_cfg.light_mode && avg_luma > 0.60);

  if (npix == 0 || colorful_ratio < 0.055 || avg_sat < 0.075) {
    pal->is_mono = TRUE;
    if (use_light) {
      snprintf(pal->bg_deep, 8, "#f4f4f6");
      snprintf(pal->bg_bar, 8, "#eaecef");
      snprintf(pal->bg_card, 8, "#dfe2e7");
      snprintf(pal->bg_elevated, 8, "#cfd4dc");
      snprintf(pal->bg_border, 8, "#bcc2cd");
      snprintf(pal->fg_main, 8, "#16181d");
      snprintf(pal->fg_muted1, 8, "#747b89");
      snprintf(pal->fg_muted2, 8, "#525866");
      snprintf(pal->accent1, 8, "#1e2028");
      snprintf(pal->accent2, 8, "#454a57");
      snprintf(pal->accent3, 8, "#0d0e12");
      populate_harmonious_ansi(pal);
      g_free(pr); g_free(pg); g_free(pb);
      return;
    }
    snprintf(pal->bg_deep, 8, "#09090a");
    snprintf(pal->bg_bar, 8, "#111113");
    snprintf(pal->bg_card, 8, "#1b1b1e");
    snprintf(pal->bg_elevated, 8, "#2b2b30");
    snprintf(pal->bg_border, 8, "#252529");
    snprintf(pal->fg_main, 8, "#f2f2f5");
    snprintf(pal->fg_muted1, 8, "#6c6c75");
    snprintf(pal->fg_muted2, 8, "#9e9ea7");
    snprintf(pal->accent1, 8, "#ededf2");
    snprintf(pal->accent2, 8, "#c8c8d2");
    snprintf(pal->accent3, 8, "#ffffff");
    populate_harmonious_ansi(pal);
    g_free(pr);
    g_free(pg);
    g_free(pb);
    return;
  }

  pal->is_mono = FALSE;

  double cr[K_CLUSTERS], cg[K_CLUSTERS], cb[K_CLUSTERS];
  int step = MAX(1, npix / K_CLUSTERS);
  for (int k = 0; k < K_CLUSTERS; k++) {
    int idx = (k * step + step / 2) % npix;
    cr[k] = pr[idx];
    cg[k] = pg[idx];
    cb[k] = pb[idx];
  }

  int counts[K_CLUSTERS];
  for (int iter = 0; iter < 15; iter++) {
    double sr[K_CLUSTERS] = {0}, sg[K_CLUSTERS] = {0}, sb[K_CLUSTERS] = {0};
    memset(counts, 0, sizeof(counts));

    for (int i = 0; i < npix; i += 2) {
      int best_k = 0;
      double best_d = 1e9;
      for (int k = 0; k < K_CLUSTERS; k++) {
        double dr = pr[i] - cr[k];
        double dg = pg[i] - cg[k];
        double db = pb[i] - cb[k];
        double d = dr * dr + dg * dg + db * db;
        if (d < best_d) {
          best_d = d;
          best_k = k;
        }
      }
      sr[best_k] += pr[i];
      sg[best_k] += pg[i];
      sb[best_k] += pb[i];
      counts[best_k]++;
    }
    for (int k = 0; k < K_CLUSTERS; k++) {
      if (counts[k] > 0) {
        cr[k] = sr[k] / counts[k];
        cg[k] = sg[k] / counts[k];
        cb[k] = sb[k] / counts[k];
      }
    }
  }

  double ch[K_CLUSTERS], cs[K_CLUSTERS], cl[K_CLUSTERS], cscore[K_CLUSTERS];
  int best_c1 = 0;
  for (int k = 0; k < K_CLUSTERS; k++) {
    rgb_to_hsl(cr[k], cg[k], cb[k], &ch[k], &cs[k], &cl[k]);
    double frac = (double)counts[k] / (npix / 2.0 + 1.0);
    double l_pen = (cl[k] < 0.08 || cl[k] > 0.92)
                       ? 0.20
                       : (1.0 - fabs(cl[k] - 0.54) * 0.45);
    cscore[k] = pow(cs[k], 1.30) * sqrt(fmax(0.001, frac)) * l_pen;
    if (cscore[k] > cscore[best_c1])
      best_c1 = k;
  }

  double h1 = ch[best_c1];
  double s1 = CLAMP(cs[best_c1], 0.38, 0.86);
  double l1 = CLAMP(cl[best_c1], 0.66, 0.78);

  int best_c2 = -1;
  for (int k = 0; k < K_CLUSTERS; k++) {
    if (k == best_c1)
      continue;
    if (cs[k] > 0.18 && hue_dist(ch[k], h1) >= 0.09) {
      if (best_c2 == -1 || cscore[k] > cscore[best_c2])
        best_c2 = k;
    }
  }

  double h2, s2, l2;
  if (best_c2 != -1) {
    h2 = ch[best_c2];
    s2 = CLAMP(cs[best_c2], 0.34, 0.80);
    l2 = CLAMP(cl[best_c2], 0.72, 0.84);
  } else {
    h2 = h1 + 0.05;
    s2 = CLAMP(s1 * 0.65, 0.22, 0.55);
    l2 = 0.84;
  }

  // Pick the dark background shade from the image mood and real shadows
  double base_h = h1;
  if (dark_w > npix * 0.04) {
    double dh = atan2(dark_sin, dark_cos) / (2.0 * M_PI);
    if (dh < 0.0)
      dh += 1.0;
    base_h = (hue_dist(dh, h1) < 0.25) ? dh : h1;
  }

  double bg_s = fmin(0.24, fmax(0.09, s1 * 0.26));
  if (use_light) {
    double ls = fmin(0.18, bg_s);
    hsl_to_hex(base_h, ls, 0.955, pal->bg_deep);
    hsl_to_hex(base_h, ls, 0.920, pal->bg_bar);
    hsl_to_hex(base_h, ls, 0.865, pal->bg_card);
    hsl_to_hex(base_h, ls, 0.785, pal->bg_elevated);
    hsl_to_hex(base_h, ls, 0.720, pal->bg_border);

    hsl_to_hex(base_h, 0.14, 0.120, pal->fg_main);
    hsl_to_hex(base_h, ls, 0.500, pal->fg_muted1);
    hsl_to_hex(base_h, ls, 0.360, pal->fg_muted2);

    hsl_to_hex(h1, CLAMP(s1, 0.45, 0.82), 0.440, pal->accent1);
    hsl_to_hex(h2, CLAMP(s2, 0.40, 0.78), 0.480, pal->accent2);
    hsl_to_hex(h1, fmin(0.68, s1), 0.350, pal->accent3);
  } else {
    hsl_to_hex(base_h, bg_s, 0.052, pal->bg_deep);
    hsl_to_hex(base_h, bg_s, 0.084, pal->bg_bar);
    hsl_to_hex(base_h, bg_s, 0.132, pal->bg_card);
    hsl_to_hex(base_h, bg_s, 0.218, pal->bg_elevated);
    hsl_to_hex(base_h, bg_s, 0.172, pal->bg_border);

    hsl_to_hex(base_h, fmin(0.16, bg_s + 0.04), 0.915, pal->fg_main);
    hsl_to_hex(base_h, bg_s * 0.75, 0.445, pal->fg_muted1);
    hsl_to_hex(base_h, bg_s * 0.85, 0.595, pal->fg_muted2);

    hsl_to_hex(h1, s1, l1, pal->accent1);
    hsl_to_hex(h2, s2, l2, pal->accent2);
    hsl_to_hex(h1, fmin(0.68, s1 * 0.82), 0.880, pal->accent3);
  }

  char used[11][8];
  char *fields[11] = {pal->bg_deep,     pal->bg_bar,    pal->bg_card,
                      pal->bg_elevated, pal->bg_border, pal->fg_main,
                      pal->fg_muted1,   pal->fg_muted2, pal->accent1,
                      pal->accent2,     pal->accent3};
  for (int i = 0; i < 11; i++) {
    ensure_unique_hex(fields[i], used, i);
    memcpy(used[i], fields[i], 8);
  }

  populate_harmonious_ansi(pal);
  g_free(pr);
  g_free(pg);
  g_free(pb);
}

static char *replace_ci_multi(const char *src, char old_h[11][8],
                              char new_h[11][8]) {
  GString *out = g_string_sized_new(strlen(src) + 256);
  const char *p = src;
  while (*p) {
    gboolean matched = FALSE;
    if (*p == '#' && p[1] && p[2] && p[3] && p[4] && p[5] && p[6]) {
      for (int i = 0; i < 11; i++) {
        if (strncasecmp(p, old_h[i], 7) == 0 &&
            !isxdigit((unsigned char)p[7])) {
          g_string_append(out, new_h[i]);
          p += 7;
          matched = TRUE;
          break;
        }
      }
    }
    if (!matched) {
      g_string_append_c(out, *p);
      p++;
    }
  }
  return g_string_free(out, FALSE);
}

static gboolean is_writable_or_new(const char *path) {
  if (!path)
    return FALSE;
  if (!g_file_test(path, G_FILE_TEST_EXISTS) &&
      !g_file_test(path, G_FILE_TEST_IS_SYMLINK))
    return TRUE;
  return access(path, W_OK) == 0;
}

static void ensure_line_prefix(const char *file_path, const char *marker,
                               const char *prefix_line,
                               const char *fallback_content) {
  char *txt = NULL;
  if (!g_file_get_contents(file_path, &txt, NULL, NULL)) {
    if (fallback_content && is_writable_or_new(file_path))
      g_file_set_contents(file_path, fallback_content, -1, NULL);
    return;
  }
  if (!strstr(txt, marker) && is_writable_or_new(file_path)) {
    char *bak = g_strdup_printf("%s.bak_umbriel-wallpicker", file_path);
    if (!g_file_test(bak, G_FILE_TEST_EXISTS))
      g_file_set_contents(bak, txt, -1, NULL);
    g_free(bak);

    char *updated = g_strdup_printf("%s\n%s", prefix_line, txt);
    g_file_set_contents(file_path, updated, -1, NULL);
    g_free(updated);
  }
  g_free(txt);
}

static void ensure_line_at_end(const char *file_path, const char *marker,
                               const char *line) {
  if (!is_writable_or_new(file_path))
    return;
  char *txt = NULL;
  if (!g_file_get_contents(file_path, &txt, NULL, NULL))
    return;

  GString *out = g_string_new("");
  char **lines = g_strsplit(txt, "\n", -1);
  for (int i = 0; lines[i]; i++) {
    if (strstr(lines[i], marker))
      continue;
    g_string_append(out, lines[i]);
    g_string_append_c(out, '\n');
  }
  g_strfreev(lines);

  while (out->len > 0 &&
         (out->str[out->len - 1] == '\n' || out->str[out->len - 1] == '\r')) {
    g_string_truncate(out, out->len - 1);
  }
  if (out->len > 0)
    g_string_append(out, "\n\n");
  g_string_append(out, line);
  g_string_append_c(out, '\n');

  if (strcmp(out->str, txt) != 0) {
    char *bak = g_strdup_printf("%s.bak_umbriel-wallpicker", file_path);
    if (!g_file_test(bak, G_FILE_TEST_EXISTS))
      g_file_set_contents(bak, txt, -1, NULL);
    g_free(bak);
    g_file_set_contents(file_path, out->str, -1, NULL);
  }
  g_string_free(out, TRUE);
  g_free(txt);
}

// Fuzzy process match for NixOS wrappers (e.g. .mpvpaper-wrapp)
static gboolean proc_matches(const char *comm, const char *cmdline,
                             const char *target) {
  if (!target || target[0] == '\0')
    return FALSE;
  const char *base = strrchr(cmdline, '/');
  base = base ? base + 1 : cmdline;
  size_t tlen = strlen(target);

  if (strcmp(base, target) == 0)
    return TRUE;
  if (base[0] == '.' && strncmp(base + 1, target, tlen) == 0)
    return TRUE;
  if (strcmp(comm, target) == 0)
    return TRUE;
  if (comm[0] == '.' && strncmp(comm + 1, target, tlen) == 0)
    return TRUE;
  return FALSE;
}

static gboolean proc_is_running(const char *target) {
  DIR *d = opendir("/proc");
  if (!d)
    return FALSE;
  pid_t me = getpid();
  struct dirent *de;
  gboolean found = FALSE;
  while ((de = readdir(d)) != NULL) {
    if (!isdigit((unsigned char)de->d_name[0]))
      continue;
    pid_t pid = atoi(de->d_name);
    if (pid <= 1 || pid == me)
      continue;
    char cpath[64], comm_path[64];
    snprintf(cpath, sizeof(cpath), "/proc/%d/cmdline", pid);
    snprintf(comm_path, sizeof(comm_path), "/proc/%d/comm", pid);

    char cmdline[512] = {0}, comm[64] = {0};
    FILE *f1 = fopen(cpath, "r");
    if (f1) {
      size_t r = fread(cmdline, 1, sizeof(cmdline) - 1, f1);
      (void)r;
      fclose(f1);
    }
    FILE *f2 = fopen(comm_path, "r");
    if (f2) {
      if (fgets(comm, sizeof(comm), f2))
        comm[strcspn(comm, "\n")] = 0;
      fclose(f2);
    }

    if (proc_matches(comm, cmdline, target)) {
      found = TRUE;
      break;
    }
  }
  closedir(d);
  return found;
}

static void signal_proc_like(const char *target, int sig) {
  DIR *d = opendir("/proc");
  if (!d)
    return;
  pid_t me = getpid();
  struct dirent *de;
  while ((de = readdir(d)) != NULL) {
    if (!isdigit((unsigned char)de->d_name[0]))
      continue;
    pid_t pid = atoi(de->d_name);
    if (pid <= 1 || pid == me)
      continue;
    char cpath[64], comm_path[64];
    snprintf(cpath, sizeof(cpath), "/proc/%d/cmdline", pid);
    snprintf(comm_path, sizeof(comm_path), "/proc/%d/comm", pid);

    char cmdline[512] = {0}, comm[64] = {0};
    FILE *f1 = fopen(cpath, "r");
    if (f1) {
      size_t r = fread(cmdline, 1, sizeof(cmdline) - 1, f1);
      (void)r;
      fclose(f1);
    }
    FILE *f2 = fopen(comm_path, "r");
    if (f2) {
      if (fgets(comm, sizeof(comm), f2))
        comm[strcspn(comm, "\n")] = 0;
      fclose(f2);
    }

    if (proc_matches(comm, cmdline, target))
      kill(pid, sig);
  }
  closedir(d);
}

static void kill_proc_like(const char *target) {
  signal_proc_like(target, SIGKILL);
}

static void touch_file(const char *path) {
  if (!path || !is_writable_or_new(path))
    return;
  if (g_file_test(path, G_FILE_TEST_EXISTS))
    utimensat(AT_FDCWD, path, NULL, 0);
}

static char *build_discord_vars(const Palette *pal) {
  const char *online_c = pal->is_mono ? "#d4d4dc" : pal->ansi_green;
  const char *dnd_c = pal->is_mono ? "#a1a1aa" : pal->ansi_red;
  const char *idle_c = pal->is_mono ? "#e4e4e7" : pal->ansi_yellow;

  return g_strdup_printf(
      ":root {\n"
      "  --colors: on;\n"
      "  --text-0: %s;\n"
      "  --text-1: #ffffff;\n"
      "  --text-2: %s;\n"
      "  --text-3: %s;\n"
      "  --text-4: %s;\n"
      "  --text-5: %s;\n"
      "  --bg-1: %s;\n"
      "  --bg-2: %s;\n"
      "  --bg-3: %s;\n"
      "  --bg-4: %s;\n"
      "  --hover: color-mix(in srgb, %s 10%%, transparent);\n"
      "  --active: color-mix(in srgb, %s 18%%, transparent);\n"
      "  --active-2: color-mix(in srgb, %s 26%%, transparent);\n"
      "  --message-hover: color-mix(in srgb, %s 4%%, transparent);\n"
      "  --accent-1: %s;\n"
      "  --accent-2: %s;\n"
      "  --accent-3: %s;\n"
      "  --accent-4: %s;\n"
      "  --accent-5: %s;\n"
      "  --accent-new: %s;\n"
      "  --mention: linear-gradient(to right, color-mix(in srgb, %s 14%%, "
      "transparent) 40%%, transparent);\n"
      "  --mention-hover: linear-gradient(to right, color-mix(in srgb, %s "
      "20%%, transparent) 40%%, transparent);\n"
      "  --reply: linear-gradient(to right, color-mix(in srgb, %s 12%%, "
      "transparent) 40%%, transparent);\n"
      "  --reply-hover: linear-gradient(to right, color-mix(in srgb, %s 18%%, "
      "transparent) 40%%, transparent);\n"
      "  --online: %s;\n"
      "  --dnd: %s;\n"
      "  --idle: %s;\n"
      "  --streaming: %s;\n"
      "  --offline: %s;\n"
      "  --border-light: color-mix(in srgb, %s 10%%, transparent);\n"
      "  --border: %s;\n"
      "  --border-hover: %s;\n"
      "  --button-border: color-mix(in srgb, %s 14%%, transparent);\n"
      "  --bg-floating: %s;\n"
      "}\n",
      pal->bg_deep, pal->fg_main, pal->fg_main, pal->fg_muted2, pal->fg_muted1,
      pal->bg_elevated, pal->bg_card, pal->bg_bar, pal->bg_deep, pal->accent1,
      pal->accent1, pal->accent1, pal->fg_main, pal->accent1, pal->accent1,
      pal->accent1, pal->accent3, pal->accent1, pal->accent2, pal->accent1,
      pal->accent1, pal->accent2, pal->accent2, online_c, dnd_c, idle_c,
      pal->accent2, pal->fg_muted1, pal->fg_main, pal->bg_elevated,
      pal->accent1, pal->fg_main, pal->bg_bar);


}

static void write_discord_system24(const char *css_path, const Palette *pal) {
  char *dir = g_path_get_dirname(css_path);
  g_mkdir_with_parents(dir, 0755);
  g_free(dir);

  char *root_vars = build_discord_vars(pal);

  char *existing = NULL;
  if (g_file_get_contents(css_path, &existing, NULL, NULL)) {
    const char *marker = "/* UmbrielWallpicker Dynamic Theme */";
    char *m = strstr(existing, marker);
    if (m) {
      *m = '\0';
      char *trimmed = g_strchomp(existing);
      char *out = g_strdup_printf("%s\n\n%s\n%s", trimmed, marker, root_vars);
      g_file_set_contents(css_path, out, -1, NULL);
      g_free(out);
    } else {
      char *out = g_strdup_printf("%s\n\n%s\n%s", existing, marker, root_vars);
      g_file_set_contents(css_path, out, -1, NULL);
      g_free(out);
    }
    g_free(existing);
  } else {
    char *full = g_strdup_printf(
        "/**\n"
        " * @name system24 (UmbrielWallpicker)\n"
        " * @description Dynamic wallpaper-synced system24 theme by Umbriel Wallpicker.\n"
        " * @author refact0r\n"
        " * @version 2.0.0\n"
        " */\n\n"
        "@import "
        "url('https://refact0r.github.io/system24/build/system24.css');\n\n"
        "body {\n"
        "  --font: 'JetBrainsMono Nerd Font', 'DM Mono', monospace;\n"
        "  --code-font: 'JetBrainsMono Nerd Font', 'DM Mono', monospace;\n"
        "  --gap: 12px;\n"
        "  --divider-thickness: 4px;\n"
        "  --border-thickness: 2px;\n"
        "  --animations: on;\n"
        "  --panel-labels: on;\n"
        "}\n\n"
        "/* UmbrielWallpicker Dynamic Theme */\n%s",
        root_vars);
    g_file_set_contents(css_path, full, -1, NULL);
    g_free(full);
  }
  g_free(root_vars);
}

static void write_discord_quickcss(const char *css_path, const Palette *pal) {
  char *dir = g_path_get_dirname(css_path);
  g_mkdir_with_parents(dir, 0755);
  g_free(dir);

  char *vars = build_discord_vars(pal);
  char *css = g_strdup_printf("/* UmbrielWallpicker Dynamic QuickCSS */\n%s", vars);
  g_file_set_contents(css_path, css, -1, NULL);
  g_free(css);
  g_free(vars);
}

static int update_quickshell_dir(const char *dir_path, int depth,
                                 char old_h[11][8], char new_h[11][8]) {
  if (depth > 4)
    return 0;
  GDir *d = g_dir_open(dir_path, 0, NULL);
  if (!d)
    return 0;
  int changed = 0;
  const char *name;
  while ((name = g_dir_read_name(d)) != NULL) {
    if (name[0] == '.')
      continue;
    char *full = g_build_filename(dir_path, name, NULL);
    if (g_file_test(full, G_FILE_TEST_IS_DIR)) {
      changed += update_quickshell_dir(full, depth + 1, old_h, new_h);
    } else if (g_str_has_suffix(name, ".qml") && is_writable_or_new(full)) {
      char *txt = NULL;
      if (g_file_get_contents(full, &txt, NULL, NULL)) {
        char *updated = replace_ci_multi(txt, old_h, new_h);
        if (strcmp(updated, txt) != 0) {
          g_file_set_contents(full, updated, -1, NULL);
          changed++;
        }
        g_free(updated);
        g_free(txt);
      }
    }
    g_free(full);
  }
  g_dir_close(d);
  return changed;
}

static gboolean quickshell_has_color(const char *dir_path, const char *color,
                                     int depth) {
  if (depth > 4)
    return FALSE;
  GDir *d = g_dir_open(dir_path, 0, NULL);
  if (!d)
    return FALSE;
  gboolean found = FALSE;
  const char *name;
  while (!found && (name = g_dir_read_name(d)) != NULL) {
    if (name[0] == '.')
      continue;
    char *full = g_build_filename(dir_path, name, NULL);
    if (g_file_test(full, G_FILE_TEST_IS_DIR)) {
      found = quickshell_has_color(full, color, depth + 1);
    } else if (g_str_has_suffix(name, ".qml")) {
      char *txt = NULL;
      if (g_file_get_contents(full, &txt, NULL, NULL)) {
        found = strcasestr(txt, color) != NULL;
        g_free(txt);
      }
    }
    g_free(full);
  }
  g_dir_close(d);
  return found;
}

static gboolean apply_target_quickshell(const Palette *pal, char old_h[11][8],
                                        char new_h[11][8]) {
  char *qs_dir =
      g_build_filename(g_get_home_dir(), ".config/quickshell", NULL);
  if (!g_file_test(qs_dir, G_FILE_TEST_IS_DIR)) {
    g_free(qs_dir);
    return FALSE;
  }

  // Known Quickshell palettes used when the saved state no longer matches the
  // qml files (for example after copying in a shell or restoring a backup).
  static const char *fallbacks[][11] = {
      {"#0d121a", "#10141d", "#1f2633", "#333e52", "#0d4670", "#e2ecfa",
       "#465266", "#8896ad", "#8cc4fa", "#b8dcff", "#524469"},
      {"#0c0d0f", "#131418", "#1e2025", "#32353e", "#272931", "#e6e8ed",
       "#686d7b", "#8e93a1", "#8498cd", "#cccbe1", "#d6dceb"},
      {"#080b10", "#0d121a", "#10141d", "#1e2633", "#465266", "#e2ecfa",
       "#8896ad", "#b8dcff", "#f25c6e", "#e8c47a", "#7ebae4"}};

  int changed = update_quickshell_dir(qs_dir, 0, old_h, new_h);
  for (int f = 0; changed == 0 && f < (int)G_N_ELEMENTS(fallbacks); f++) {
    char fh[11][8];
    for (int i = 0; i < 11; i++)
      g_strlcpy(fh[i], fallbacks[f][i], sizeof(fh[i]));
    changed = update_quickshell_dir(qs_dir, 0, fh, new_h);
  }
  gboolean applied = changed > 0 ||
                     quickshell_has_color(qs_dir, new_h[0], 0) ||
                     quickshell_has_color(qs_dir, new_h[8], 0);

  // Also provide JSON inside ~/.config/quickshell for FileView hot-reloading
  char *jpath = g_build_filename(qs_dir, "umbriel-wallpicker-colors.json", NULL);
  if (is_writable_or_new(jpath)) {
    char *json = g_strdup_printf(
        "{\n"
        "  \"bgDeep\": \"%s\",\n  \"bgBar\": \"%s\",\n  \"bgCard\": \"%s\",\n"
        "  \"bgElevated\": \"%s\",\n  \"bgBorder\": \"%s\",\n"
        "  \"fgMain\": \"%s\",\n  \"fgMuted1\": \"%s\",\n  \"fgMuted2\": \"%s\",\n"
        "  \"accent1\": \"%s\",\n  \"accent2\": \"%s\",\n  \"accent3\": \"%s\"\n"
        "}\n",
        pal->bg_deep, pal->bg_bar, pal->bg_card, pal->bg_elevated,
        pal->bg_border, pal->fg_main, pal->fg_muted1, pal->fg_muted2,
        pal->accent1, pal->accent2, pal->accent3);
    g_file_set_contents(jpath, json, -1, NULL);
    g_free(json);
  }
  g_free(jpath);

  // Touch shell.qml if writable so Quickshell's QFileSystemWatcher fires
  char *shell_qml = g_build_filename(qs_dir, "shell.qml", NULL);
  touch_file(shell_qml);

  // Quickshell natively hot-reloads on file edits; only launch if not running
  if (!proc_is_running("quickshell") && !proc_is_running("qs") &&
      g_file_test(shell_qml, G_FILE_TEST_EXISTS)) {
    char *argv[] = {"sh", "-c",
                    "(command -v qs >/dev/null 2>&1 && nohup qs || nohup quickshell) "
                    ">/tmp/quickshell.log 2>&1 &",
                    NULL};
    g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                  NULL);
  }
  g_free(shell_qml);
  g_free(qs_dir);
  return applied;
}

static void apply_target_waybar(const Palette *pal, char old_h[11][8],
                                char new_h[11][8]) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/waybar", NULL);
  g_mkdir_with_parents(dir, 0755);

  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.css", NULL);
  char *colors = g_strdup_printf(
      "/* UmbrielWallpicker Dynamic Waybar Colors */\n"
      "@define-color rp_bg %s;\n"
      "@define-color rp_bar %s;\n"
      "@define-color rp_surface %s;\n"
      "@define-color rp_elevated %s;\n"
      "@define-color rp_border %s;\n"
      "@define-color rp_fg %s;\n"
      "@define-color rp_muted %s;\n"
      "@define-color rp_accent %s;\n"
      "@define-color rp_accent2 %s;\n"
      "@define-color rp_accent3 %s;\n",
      pal->bg_deep, pal->bg_bar, pal->bg_card, pal->bg_elevated, pal->bg_border,
      pal->fg_main, pal->fg_muted2, pal->accent1, pal->accent2, pal->accent3);
  g_file_set_contents(cpath, colors, -1, NULL);
  g_free(colors);
  g_free(cpath);

  const char *wb_overrides =
      "/* UmbrielWallpicker Waybar Sync */\n"
      "window#waybar { background-color: transparent; color: @rp_fg; }\n"
      "window#waybar > box { background-color: @rp_bar; color: @rp_fg; "
      "border-color: @rp_border; }\n"
      "#left-box, #center-box, #right-box { background-color: @rp_bar; color: "
      "@rp_fg; border-color: @rp_border; }\n"
      ".modules-left > widget > *, .modules-center > widget > *, "
      ".modules-right > widget > *,\n"
      "#workspaces, #taskbar, #clock, #battery, #pulseaudio, #wireplumber, "
      "#network, #bluetooth,\n"
      "#cpu, #memory, #disk, #temperature, #backlight, #tray, #window, #mpris, "
      "#mode, #language,\n"
      "#custom-window, #custom-media, #custom-language, #custom-power, "
      "#custom-launcher {\n"
      "  background-color: @rp_surface;\n"
      "  color: @rp_fg;\n"
      "  border-color: @rp_border;\n"
      "}\n"
      "#workspaces button, #taskbar button { color: @rp_muted; "
      "background-color: transparent; }\n"
      "#workspaces button:hover, #taskbar button:hover { background-color: "
      "@rp_elevated; color: @rp_fg; }\n"
      "#workspaces button.active, #workspaces button.focused, #taskbar "
      "button.active {\n"
      "  background-color: @rp_accent;\n"
      "  color: @rp_bg;\n"
      "}\n"
      "#workspaces button.urgent { background-color: @rp_accent2; color: "
      "@rp_bg; }\n"
      "#battery.charging, #battery.plugged { color: @rp_accent2; }\n"
      "#battery.warning:not(.charging) { color: @rp_accent3; }\n"
      "#battery.critical:not(.charging) { color: @rp_accent; }\n"
      "tooltip { background-color: @rp_bar; color: @rp_fg; border: 1px solid "
      "@rp_border; }\n"
      "tooltip label { color: @rp_fg; }\n";

  char *spath = g_build_filename(dir, "style.css", NULL);
  const char *marker = "/* UmbrielWallpicker Waybar Sync */";
  char *existing = NULL;
  if (!g_file_get_contents(spath, &existing, NULL, NULL)) {
    char *starter =
        g_strdup_printf("@import \"umbriel-wallpicker-colors.css\";\n\n"
                        "* { font-family: \"JetBrainsMono Nerd Font\", "
                        "sans-serif; font-size: 13px; }\n"
                        "window#waybar { background-color: @rp_bar; color: "
                        "@rp_fg; border-bottom: 1px solid @rp_border; }\n"
                        "%s",
                        wb_overrides);
    g_file_set_contents(spath, starter, -1, NULL);
    g_free(starter);
  } else {
    char *replaced = replace_ci_multi(existing, old_h, new_h);
    if (!strstr(replaced, marker)) {
      char *bak = g_strdup_printf("%s.bak_umbriel-wallpicker", spath);
      if (!g_file_test(bak, G_FILE_TEST_EXISTS))
        g_file_set_contents(bak, existing, -1, NULL);
      g_free(bak);

      char *updated =
          g_strdup_printf("%s%s\n\n%s",
                          strstr(replaced, "umbriel-wallpicker-colors.css")
                              ? ""
                              : "@import \"umbriel-wallpicker-colors.css\";\n",
                          replaced, wb_overrides);
      g_file_set_contents(spath, updated, -1, NULL);
      g_free(updated);
    } else {
      g_file_set_contents(spath, replaced, -1, NULL);
    }
    g_free(replaced);
    g_free(existing);
  }
  g_free(spath);
  g_free(dir);

  signal_proc_like("waybar", SIGUSR2);
}

static void apply_target_hyprpanel(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/hyprpanel", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *tpath = g_build_filename(dir, "umbriel-wallpicker-theme.json", NULL);
  char *json = g_strdup_printf(
      "{\n"
      "  \"theme.bar.background\": \"%s\",\n"
      "  \"theme.bar.buttons.background\": \"%s\",\n"
      "  \"theme.bar.buttons.text\": \"%s\",\n"
      "  \"theme.bar.buttons.icon\": \"%s\",\n"
      "  \"theme.bar.buttons.hover\": \"%s\",\n"
      "  \"theme.bar.buttons.workspaces.active\": \"%s\",\n"
      "  \"theme.bar.buttons.workspaces.occupied\": \"%s\",\n"
      "  \"theme.bar.buttons.workspaces.available\": \"%s\",\n"
      "  \"theme.bar.buttons.battery.icon\": \"%s\",\n"
      "  \"theme.bar.buttons.clock.icon\": \"%s\",\n"
      "  \"theme.bar.border.color\": \"%s\",\n"
      "  \"theme.osd.bar_color\": \"%s\",\n"
      "  \"theme.osd.bar_empty_color\": \"%s\",\n"
      "  \"theme.notification.background\": \"%s\"\n"
      "}\n",
      pal->bg_bar, pal->bg_card, pal->fg_main, pal->accent1, pal->bg_elevated,
      pal->accent1, pal->accent2, pal->fg_muted1, pal->accent2, pal->accent1,
      pal->bg_border, pal->accent1, pal->bg_elevated, pal->bg_bar);
  g_file_set_contents(tpath, json, -1, NULL);
  g_free(json);

  char *cmd_str = g_strdup_printf(
      "hyprpanel -r \"useTheme('%s')\" >/dev/null 2>&1 || true", tpath);
  char *cmd[] = {"sh", "-c", cmd_str, NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
  g_free(cmd_str);
  g_free(tpath);
  g_free(dir);
}

static void apply_target_scss_bar(const char *subpath, const char *entry_file,
                                  const char *import_stmt,
                                  const char *reload_cmd, const Palette *pal,
                                  char old_h[11][8], char new_h[11][8]) {
  char *dir = g_build_filename(g_get_home_dir(), subpath, NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.scss", NULL);
  char *scss = g_strdup_printf(
      "// UmbrielWallpicker Dynamic Colors\n"
      "$rp-bg: %s;\n"
      "$rp-bar: %s;\n"
      "$rp-surface: %s;\n"
      "$rp-elevated: %s;\n"
      "$rp-border: %s;\n"
      "$rp-fg: %s;\n"
      "$rp-muted: %s;\n"
      "$rp-accent: %s;\n"
      "$rp-accent2: %s;\n"
      "$rp-accent3: %s;\n",
      pal->bg_deep, pal->bg_bar, pal->bg_card, pal->bg_elevated, pal->bg_border,
      pal->fg_main, pal->fg_muted2, pal->accent1, pal->accent2, pal->accent3);
  g_file_set_contents(cpath, scss, -1, NULL);
  g_free(scss);
  g_free(cpath);

  char *epath = g_build_filename(dir, entry_file, NULL);
  char *etxt = NULL;
  if (g_file_get_contents(epath, &etxt, NULL, NULL)) {
    char *rep = replace_ci_multi(etxt, old_h, new_h);
    g_file_set_contents(epath, rep, -1, NULL);
    g_free(rep);
    g_free(etxt);
    ensure_line_prefix(epath, "umbriel-wallpicker-colors.scss", import_stmt, NULL);
  }
  g_free(epath);
  g_free(dir);

  if (reload_cmd) {
    char *argv[] = {"sh", "-c", (char *)reload_cmd, NULL};
    g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                  NULL);
  }
}

static void apply_target_polybar(const Palette *pal, char old_h[11][8],
                                 char new_h[11][8]) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/polybar", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.ini", NULL);
  char *ini =
      g_strdup_printf("; UmbrielWallpicker Dynamic Colors\n"
                      "[colors]\n"
                      "background = %s\n"
                      "background-alt = %s\n"
                      "foreground = %s\n"
                      "primary = %s\n"
                      "secondary = %s\n"
                      "alert = %s\n"
                      "disabled = %s\n",
                      pal->bg_bar, pal->bg_card, pal->fg_main, pal->accent1,
                      pal->accent2, pal->accent1, pal->fg_muted1);
  g_file_set_contents(cpath, ini, -1, NULL);
  g_free(ini);

  char *cfg = g_build_filename(dir, "config.ini", NULL);
  char *ctxt = NULL;
  if (g_file_get_contents(cfg, &ctxt, NULL, NULL)) {
    char *rep = replace_ci_multi(ctxt, old_h, new_h);
    g_file_set_contents(cfg, rep, -1, NULL);
    g_free(rep);
    g_free(ctxt);
    ensure_line_at_end(
        cfg, "umbriel-wallpicker-colors.ini",
        "include-file = ~/.config/polybar/umbriel-wallpicker-colors.ini");
  }
  g_free(cfg);
  g_free(cpath);
  g_free(dir);

  char *cmd[] = {"sh", "-c", "polybar-msg cmd restart >/dev/null 2>&1 || true",
                 NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static void apply_target_swaync(const Palette *pal, char old_h[11][8],
                                char new_h[11][8]) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/swaync", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.css", NULL);
  char *css = g_strdup_printf("/* UmbrielWallpicker Dynamic Colors */\n"
                              "@define-color cc-bg %s;\n"
                              "@define-color noti-bg %s;\n"
                              "@define-color noti-bg-alt %s;\n"
                              "@define-color noti-border-color %s;\n"
                              "@define-color text-color %s;\n"
                              "@define-color text-color-disabled %s;\n"
                              "@define-color bg-selected %s;\n",
                              pal->bg_bar, pal->bg_card, pal->bg_elevated,
                              pal->bg_border, pal->fg_main, pal->fg_muted2,
                              pal->accent1);
  g_file_set_contents(cpath, css, -1, NULL);
  g_free(css);
  g_free(cpath);

  char *spath = g_build_filename(dir, "style.css", NULL);
  char *stxt = NULL;
  if (g_file_get_contents(spath, &stxt, NULL, NULL)) {
    char *rep = replace_ci_multi(stxt, old_h, new_h);
    g_file_set_contents(spath, rep, -1, NULL);
    g_free(rep);
    g_free(stxt);
    ensure_line_prefix(spath, "umbriel-wallpicker-colors.css",
                       "@import \"umbriel-wallpicker-colors.css\";", NULL);
  }
  g_free(spath);
  g_free(dir);

  char *cmd[] = {"sh", "-c", "swaync-client -rs >/dev/null 2>&1 || true", NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static void apply_target_kitty(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/kitty", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *kitty_path = g_build_filename(dir, "colors.conf", NULL);
  char *kconf = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Palette\n"
      "background              %s\n"
      "foreground              %s\n"
      "selection_background    %s\n"
      "selection_foreground    %s\n"
      "cursor                  %s\n"
      "cursor_text_color       %s\n"
      "url_color               %s\n"
      "active_border_color     %s\n"
      "inactive_border_color   %s\n"
      "bell_border_color       %s\n"
      "active_tab_background   %s\n"
      "active_tab_foreground   %s\n"
      "inactive_tab_background %s\n"
      "inactive_tab_foreground %s\n"
      "tab_bar_background      %s\n\n"
      "color0  %s\ncolor1  %s\ncolor2  %s\ncolor3  %s\n"
      "color4  %s\ncolor5  %s\ncolor6  %s\ncolor7  %s\n"
      "color8  %s\ncolor9  %s\ncolor10 %s\ncolor11 %s\n"
      "color12 %s\ncolor13 %s\ncolor14 %s\ncolor15 %s\n",
      pal->bg_deep, pal->fg_main, pal->bg_elevated, pal->fg_main, pal->accent1,
      pal->bg_deep, pal->accent1, pal->accent1, pal->bg_elevated, pal->accent2,
      pal->accent1, pal->bg_deep, pal->bg_card, pal->fg_muted2, pal->bg_bar,
      pal->bg_card, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan, pal->fg_muted2,
      pal->bg_elevated, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan, pal->fg_main);
  g_file_set_contents(kitty_path, kconf, -1, NULL);
  g_free(kconf);

  char *kcfg = g_build_filename(dir, "kitty.conf", NULL);
  if (g_file_test(kcfg, G_FILE_TEST_EXISTS))
    ensure_line_at_end(kcfg, "colors.conf", "include ./colors.conf");
  g_free(kcfg);

  // 1) Reload via NixOS-aware SIGUSR1
  signal_proc_like("kitty", SIGUSR1);
  // 2) Push OSC colors directly to all open Kitty PTYs (works even with read-only kitty.conf!)
  // 3) Also try kitty remote control if enabled
  char *qk = g_shell_quote(kitty_path);
  char *rcmd = g_strdup_printf(
      "kitty @ set-colors --all --configured %s >/dev/null 2>&1 || true", qk);
  char *k_argv[] = {"sh", "-c", rcmd, NULL};
  g_spawn_async(NULL, k_argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                NULL);
  g_free(rcmd);
  g_free(qk);
  g_free(kitty_path);
  g_free(dir);
}

static gboolean foot_uses_theme_sections(void) {
  // foot 1.26 split [colors] into [colors-dark] and [colors-light].
  gchar *out = NULL;
  gboolean modern = TRUE;
  if (g_spawn_command_line_sync("foot --version", &out, NULL, NULL, NULL) &&
      out) {
    const char *p = strstr(out, "version: ");
    int major = 0, minor = 0;
    if (p && sscanf(p + 9, "%d.%d", &major, &minor) >= 2)
      modern = major > 1 || (major == 1 && minor >= 26);
  }
  g_free(out);
  return modern;
}

// Append our include through a reopened [main] section so the palette wins
// over any earlier [colors-*] sections in the user config.
static void apply_target_foot(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/foot", NULL);
  g_mkdir_with_parents(dir, 0755);

  char *cfg_path = g_build_filename(dir, "foot.ini", NULL);
  
  // Write colors directly to foot.ini for reliable live reload
  GString *out = g_string_new("");
  char *txt = NULL;
  gboolean exists = g_file_get_contents(cfg_path, &txt, NULL, NULL);
  
  if (exists) {
    char **lines = g_strsplit(txt, "\n", -1);
    gboolean in_block = FALSE;
    for (int i = 0; lines[i]; i++) {
      if (!in_block && g_str_has_prefix(lines[i], "# >>> UmbrielWallpicker >>>")) {
        in_block = TRUE;
        continue;
      }
      if (in_block) {
        if (g_str_has_prefix(lines[i], "# <<< UmbrielWallpicker <<<"))
          in_block = FALSE;
        continue;
      }
      g_string_append(out, lines[i]);
      g_string_append_c(out, '\n');
    }
    g_strfreev(lines);
    
    while (out->len > 0 && (out->str[out->len - 1] == '\n' ||
                            out->str[out->len - 1] == '\r'))
      g_string_truncate(out, out->len - 1);
  }
  
  if (out->len > 0)
    g_string_append(out, "\n\n");
  
  if (foot_uses_theme_sections()) {
    g_string_append_printf(out,
        "\n# >>> UmbrielWallpicker >>>\n"
        "[colors-dark]\n"
        "background=%s\n"
        "foreground=%s\n"
        "selection-background=%s\n"
        "selection-foreground=%s\n"
        "cursor=%s %s\n"
        "urls=%s\n"
        "regular0=%s\nregular1=%s\nregular2=%s\nregular3=%s\n"
        "regular4=%s\nregular5=%s\nregular6=%s\nregular7=%s\n"
        "bright0=%s\nbright1=%s\nbright2=%s\nbright3=%s\n"
        "bright4=%s\nbright5=%s\nbright6=%s\nbright7=%s\n"
        "# <<< UmbrielWallpicker <<<\n"
        "\n[colors-light]\n"
        "background=%s\n"
        "foreground=%s\n"
        "selection-background=%s\n"
        "selection-foreground=%s\n"
        "cursor=%s %s\n"
        "urls=%s\n"
        "regular0=%s\nregular1=%s\nregular2=%s\nregular3=%s\n"
        "regular4=%s\nregular5=%s\nregular6=%s\nregular7=%s\n"
        "bright0=%s\nbright1=%s\nbright2=%s\nbright3=%s\n"
        "bright4=%s\nbright5=%s\nbright6=%s\nbright7=%s\n"
        "# <<< UmbrielWallpicker <<<\n",
        pal->bg_deep + 1, pal->fg_main + 1, pal->bg_elevated + 1,
        pal->fg_main + 1, pal->bg_deep + 1, pal->accent1 + 1,
        pal->accent1 + 1, pal->bg_card + 1, pal->ansi_red + 1,
        pal->ansi_green + 1, pal->ansi_yellow + 1, pal->ansi_blue + 1,
        pal->ansi_magenta + 1, pal->ansi_cyan + 1, pal->fg_muted2 + 1,
        pal->bg_elevated + 1, pal->ansi_red + 1, pal->ansi_green + 1,
        pal->ansi_yellow + 1, pal->ansi_blue + 1, pal->ansi_magenta + 1,
        pal->ansi_cyan + 1, pal->fg_main + 1,
        pal->bg_deep + 1, pal->fg_main + 1, pal->bg_elevated + 1,
        pal->fg_main + 1, pal->bg_deep + 1, pal->accent1 + 1,
        pal->accent1 + 1, pal->bg_card + 1, pal->ansi_red + 1,
        pal->ansi_green + 1, pal->ansi_yellow + 1, pal->ansi_blue + 1,
        pal->ansi_magenta + 1, pal->ansi_cyan + 1, pal->fg_muted2 + 1,
        pal->bg_elevated + 1, pal->ansi_red + 1, pal->ansi_green + 1,
        pal->ansi_yellow + 1, pal->ansi_blue + 1, pal->ansi_magenta + 1,
        pal->ansi_cyan + 1, pal->fg_main + 1);
  } else {
    g_string_append_printf(out,
        "\n# >>> UmbrielWallpicker >>>\n"
        "[colors]\n"
        "background=%s\n"
        "foreground=%s\n"
        "selection-background=%s\n"
        "selection-foreground=%s\n"
        "cursor=%s %s\n"
        "urls=%s\n"
        "regular0=%s\nregular1=%s\nregular2=%s\nregular3=%s\n"
        "regular4=%s\nregular5=%s\nregular6=%s\nregular7=%s\n"
        "bright0=%s\nbright1=%s\nbright2=%s\nbright3=%s\n"
        "bright4=%s\nbright5=%s\nbright6=%s\nbright7=%s\n"
        "# <<< UmbrielWallpicker <<<\n",
        pal->bg_deep + 1, pal->fg_main + 1, pal->bg_elevated + 1,
        pal->fg_main + 1, pal->bg_deep + 1, pal->accent1 + 1,
        pal->accent1 + 1, pal->bg_card + 1, pal->ansi_red + 1,
        pal->ansi_green + 1, pal->ansi_yellow + 1, pal->ansi_blue + 1,
        pal->ansi_magenta + 1, pal->ansi_cyan + 1, pal->fg_muted2 + 1,
        pal->bg_elevated + 1, pal->ansi_red + 1, pal->ansi_green + 1,
        pal->ansi_yellow + 1, pal->ansi_blue + 1, pal->ansi_magenta + 1,
        pal->ansi_cyan + 1, pal->fg_main + 1);
  }
  
  if (!exists || strcmp(out->str, txt) != 0) {
    if (exists) {
      char *bak = g_strdup_printf("%s.bak_umbriel-wallpicker", cfg_path);
      if (!g_file_test(bak, G_FILE_TEST_EXISTS))
        g_file_set_contents(bak, txt, -1, NULL);
      g_free(bak);
    }
    g_file_set_contents(cfg_path, out->str, -1, NULL);
  }
  
  g_string_free(out, TRUE);
  g_free(txt);
  
  // Touch the config file to trigger inotify/file monitoring
  touch_file(cfg_path);
  
  g_free(cfg_path);
  g_free(dir);

  // Push OSC escape sequences directly to all open foot PTYs so colors update live
  char *osc = g_strdup_printf(
      "\\033]10;%s\\007\\033]11;%s\\007\\033]12;%s\\007"
      "\\033]4;0;%s\\007\\033]4;1;%s\\007\\033]4;2;%s\\007"
      "\\033]4;3;%s\\007\\033]4;4;%s\\007\\033]4;5;%s\\007"
      "\\033]4;6;%s\\007\\033]4;7;%s\\007\\033]4;8;%s\\007"
      "\\033]4;9;%s\\007\\033]4;10;%s\\007\\033]4;11;%s\\007"
      "\\033]4;12;%s\\007\\033]4;13;%s\\007\\033]4;14;%s\\007"
      "\\033]4;15;%s\\007",
      pal->fg_main, pal->bg_deep, pal->accent1,
      pal->bg_card, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan, pal->fg_muted2,
      pal->bg_elevated, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan, pal->fg_main);
  char *cmd = g_strdup_printf(
      "for p in /dev/pts/*; do [ -w \"$p\" ] && printf '%s' > \"$p\" 2>/dev/null; done",
      osc);
  char *argv[] = {"sh", "-c", cmd, NULL};
  g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
  g_free(cmd);
  g_free(osc);
}

static gboolean apply_target_starship(char old_h[11][8], char new_h[11][8]) {
  char *st_path =
      g_build_filename(g_get_home_dir(), ".config/starship.toml", NULL);
  char *star_txt = NULL;
  gboolean applied = FALSE;
  if (g_file_get_contents(st_path, &star_txt, NULL, NULL)) {
    // Known palettes used when the saved state no longer matches the file.
    static const char *fallbacks[][11] = {
        {"#0d121a", "#10141d", "#1f2633", "#333e52", "#0d4670", "#e2ecfa",
         "#465266", "#8896ad", "#8cc4fa", "#b8dcff", "#524469"},
        {"#0b0c0f", "#121319", "#1c1e27", "#2f3140", "#252733", "#e6e7ed",
         "#64687f", "#8a8ea6", "#7397dd", "#c6c7e6", "#d1dbf0"},
        {"#0c0d0f", "#131418", "#1e2025", "#32353e", "#272931", "#e6e8ed",
         "#686d7b", "#8e93a1", "#8498cd", "#cccbe1", "#d6dceb"},
        {"#080b10", "#0d121a", "#10141d", "#1e2633", "#465266", "#e2ecfa",
         "#8896ad", "#b8dcff", "#f25c6e", "#e8c47a", "#7ebae4"}};

    char *updated = replace_ci_multi(star_txt, old_h, new_h);
    for (int f = 0; !strcmp(updated, star_txt) &&
                    f < (int)G_N_ELEMENTS(fallbacks);
         f++) {
      char fh[11][8];
      for (int i = 0; i < 11; i++)
        g_strlcpy(fh[i], fallbacks[f][i], sizeof(fh[i]));
      char *next = replace_ci_multi(star_txt, fh, new_h);
      g_free(updated);
      updated = next;
    }
    if (strcmp(updated, star_txt) != 0) {
      // Keep one backup before changing the user's starship config.
      char *bak = g_strdup_printf("%s.bak_umbriel-wallpicker", st_path);
      if (!g_file_test(bak, G_FILE_TEST_EXISTS))
        g_file_set_contents(bak, star_txt, -1, NULL);
      g_free(bak);
      g_file_set_contents(st_path, updated, -1, NULL);
      applied = TRUE;
    } else {
      applied = strcasestr(star_txt, new_h[0]) != NULL ||
                strcasestr(star_txt, new_h[8]) != NULL;
    }
    g_free(updated);
    g_free(star_txt);
  }
  g_free(st_path);
  return applied;
}

static void apply_target_hyprland(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/hypr", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.conf", NULL);
  char *conf = g_strdup_printf("# UmbrielWallpicker Dynamic Hyprland Colors\n"
                               "$rp_accent = rgb(%s)\n"
                               "$rp_inactive = rgb(%s)\n\n"
                               "general {\n"
                               "    col.active_border = rgb(%s)\n"
                               "    col.inactive_border = rgb(%s)\n"
                               "}\n",
                               pal->accent1 + 1, pal->bg_elevated + 1,
                               pal->accent1 + 1, pal->bg_elevated + 1);
  g_file_set_contents(cpath, conf, -1, NULL);
  g_free(conf);
  g_free(cpath);

  // Lua copy for newer Hyprland configs
  char *lpath = g_build_filename(dir, "umbriel-wallpicker-colors.lua", NULL);
  char *lua = g_strdup_printf("-- UmbrielWallpicker Dynamic Hyprland Colors\n"
                              "hl.config({\n"
                              "  general = {\n"
                              "    col = {\n"
                              "      active_border = \"rgb(%s)\",\n"
                              "      inactive_border = \"rgb(%s)\",\n"
                              "    },\n"
                              "  },\n"
                              "})\n",
                              pal->accent1 + 1, pal->bg_elevated + 1);
  g_file_set_contents(lpath, lua, -1, NULL);
  g_free(lua);
  g_free(lpath);

  char *hcfg = g_build_filename(dir, "hyprland.conf", NULL);
  if (g_file_test(hcfg, G_FILE_TEST_EXISTS)) {
    ensure_line_at_end(hcfg, "umbriel-wallpicker-colors.conf",
                       "source = ~/.config/hypr/umbriel-wallpicker-colors.conf");
  }
  g_free(hcfg);

  char *hlua = g_build_filename(dir, "hyprland.lua", NULL);
  if (g_file_test(hlua, G_FILE_TEST_EXISTS)) {
    ensure_line_at_end(hlua, "umbriel-wallpicker-colors.lua",
                       "dofile(os.getenv(\"HOME\") .. "
                       "\"/.config/hypr/umbriel-wallpicker-colors.lua\")");
  }
  g_free(hlua);
  g_free(dir);

  char *hcmd = g_strdup_printf(
      "hyprctl keyword general:col.active_border \"rgb(%s)\" >/dev/null 2>&1; "
      "hyprctl keyword general:col.inactive_border \"rgb(%s)\" >/dev/null 2>&1",
      pal->accent1 + 1, pal->bg_elevated + 1);
  char *h_argv[] = {"sh", "-c", hcmd, NULL};
  g_spawn_async(NULL, h_argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                NULL);
  g_free(hcmd);
}

static void apply_target_vesktop(const Palette *pal) {
  const char *home = g_get_home_dir();
  char *p1 =
      g_build_filename(home, ".config/vesktop/themes/system24.theme.css", NULL);
  char *p2 = g_build_filename(
      home,
      ".var/app/dev.vencord.Vesktop/config/vesktop/themes/system24.theme.css",
      NULL);
  char *p2_root = g_build_filename(home, ".var/app/dev.vencord.Vesktop", NULL);
  write_discord_system24(p1, pal);
  if (g_file_test(p2_root, G_FILE_TEST_IS_DIR)) {
    write_discord_system24(p2, pal);
  }

  const char *quick[] = {
      ".config/vesktop/settings/quickCss.css",
      ".var/app/dev.vencord.Vesktop/config/vesktop/settings/quickCss.css",
      NULL};
  for (int i = 0; quick[i]; i++) {
    char *q = g_build_filename(home, quick[i], NULL);
    char *qdir = g_path_get_dirname(q);
    if (g_file_test(qdir, G_FILE_TEST_IS_DIR))
      write_discord_quickcss(q, pal);
    g_free(qdir);
    g_free(q);
  }

  g_free(p1);
  g_free(p2);
  g_free(p2_root);
}

static void apply_target_discord_clients(const Palette *pal) {
  const char *home = g_get_home_dir();
  const char *clients[] = {
      ".config/Vencord/themes", ".config/BetterDiscord/themes",
      ".config/Equicord/themes", ".config/legcord/themes", NULL};
  for (int i = 0; clients[i]; i++) {
    char *dir = g_build_filename(home, clients[i], NULL);
    char *parent = g_path_get_dirname(dir);
    if (g_file_test(parent, G_FILE_TEST_IS_DIR)) {
      char *tpath =
          g_build_filename(dir, "umbriel-wallpicker-system24.theme.css", NULL);
      write_discord_system24(tpath, pal);
      g_free(tpath);
    }
    g_free(parent);
    g_free(dir);
  }

  const char *quick[] = {
      ".config/Vencord/settings/quickCss.css",
      ".config/Equicord/settings/quickCss.css",
      ".config/legcord/settings/quickCss.css",
      NULL};
  for (int i = 0; quick[i]; i++) {
    char *q = g_build_filename(home, quick[i], NULL);
    char *qdir = g_path_get_dirname(q);
    if (g_file_test(qdir, G_FILE_TEST_IS_DIR))
      write_discord_quickcss(q, pal);
    g_free(qdir);
    g_free(q);
  }
}


static void apply_target_rofi(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/rofi", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.rasi", NULL);
  char *rasi = g_strdup_printf(
      "/* UmbrielWallpicker Dynamic Rofi Colors */\n"
      "* {\n"
      "    background: %s;\n"
      "    background-alt: %s;\n"
      "    foreground: %s;\n"
      "    selected: %s;\n"
      "    active: %s;\n"
      "    urgent: %s;\n"
      "    border-color: %s;\n"
      "}\n",
      pal->bg_deep, pal->bg_card, pal->fg_main, pal->accent1,
      pal->accent2, pal->accent3, pal->bg_border);
  g_file_set_contents(cpath, rasi, -1, NULL);
  g_free(rasi);

  char *cfg = g_build_filename(dir, "config.rasi", NULL);
  if (g_file_test(cfg, G_FILE_TEST_EXISTS))
    ensure_line_at_end(cfg, "umbriel-wallpicker-colors.rasi", "@import \"umbriel-wallpicker-colors.rasi\"");
  g_free(cfg);
  g_free(cpath);
  g_free(dir);
}

static void apply_target_wofi(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/wofi", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.css", NULL);
  char *css = g_strdup_printf(
      "/* UmbrielWallpicker Dynamic Wofi Colors */\n"
      "window { background-color: %s; border: 2px solid %s; color: %s; }\n"
      "#input { background-color: %s; color: %s; border: 1px solid %s; }\n"
      "#entry:selected { background-color: %s; color: %s; }\n"
      "#text:selected { color: %s; }\n",
      pal->bg_deep, pal->accent1, pal->fg_main,
      pal->bg_card, pal->fg_main, pal->bg_border,
      pal->accent1, pal->bg_deep, pal->bg_deep);
  g_file_set_contents(cpath, css, -1, NULL);
  g_free(css);

  char *scfg = g_build_filename(dir, "style.css", NULL);
  if (g_file_test(scfg, G_FILE_TEST_EXISTS))
    ensure_line_prefix(scfg, "umbriel-wallpicker-colors.css", "@import \"umbriel-wallpicker-colors.css\";", NULL);
  else
    g_file_set_contents(scfg, "@import \"umbriel-wallpicker-colors.css\";\n", -1, NULL);
  g_free(scfg);
  g_free(cpath);
  g_free(dir);
}

static void apply_target_fuzzel(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/fuzzel", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.ini", NULL);
  char *ini = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Fuzzel Colors\n"
      "[colors]\n"
      "background=%sf0\n"
      "text=%sff\n"
      "match=%sff\n"
      "selection=%sff\n"
      "selection-text=%sff\n"
      "selection-match=%sff\n"
      "border=%sff\n",
      pal->bg_deep + 1, pal->fg_main + 1, pal->accent1 + 1,
      pal->bg_elevated + 1, pal->fg_main + 1, pal->accent1 + 1, pal->accent1 + 1);
  g_file_set_contents(cpath, ini, -1, NULL);
  g_free(ini);

  char *cfg = g_build_filename(dir, "fuzzel.ini", NULL);
  if (g_file_test(cfg, G_FILE_TEST_EXISTS))
    ensure_line_prefix(cfg, "umbriel-wallpicker-colors.ini", "include=~/.config/fuzzel/umbriel-wallpicker-colors.ini", NULL);
  g_free(cfg);
  g_free(cpath);
  g_free(dir);
}

static void apply_target_hyprlock(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/hypr", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "umbriel-wallpicker-hyprlock.conf", NULL);
  char *conf = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Hyprlock Colors\n"
      "$rp_hl_bg = rgb(%s)\n"
      "$rp_hl_card = rgb(%s)\n"
      "$rp_hl_fg = rgb(%s)\n"
      "$rp_hl_accent = rgb(%s)\n"
      "$rp_hl_muted = rgb(%s)\n",
      pal->bg_deep + 1, pal->bg_card + 1, pal->fg_main + 1,
      pal->accent1 + 1, pal->fg_muted2 + 1);
  g_file_set_contents(cpath, conf, -1, NULL);
  g_free(conf);

  char *hl = g_build_filename(dir, "hyprlock.conf", NULL);
  if (g_file_test(hl, G_FILE_TEST_EXISTS))
    ensure_line_prefix(hl, "umbriel-wallpicker-hyprlock.conf", "source = ~/.config/hypr/umbriel-wallpicker-hyprlock.conf", NULL);
  g_free(hl);
  g_free(cpath);
  g_free(dir);
}

static void apply_target_notif(const Palette *pal) {
  const char *home = g_get_home_dir();
  char *mdir = g_build_filename(home, ".config/mako", NULL);
  if (g_file_test(mdir, G_FILE_TEST_IS_DIR)) {
    char *mcfg = g_build_filename(mdir, "config", NULL);
    char *txt = NULL;
    gboolean exists = g_file_get_contents(mcfg, &txt, NULL, NULL);
    GString *out = g_string_new("");
    if (exists) {
      char **lines = g_strsplit(txt, "\n", -1);
      gboolean in_blk = FALSE;
      for (int i = 0; lines[i]; i++) {
        if (!in_blk && g_str_has_prefix(lines[i], "# >>> UmbrielWallpicker >>>")) { in_blk = TRUE; continue; }
        if (in_blk) { if (g_str_has_prefix(lines[i], "# <<< UmbrielWallpicker <<<")) in_blk = FALSE; continue; }
        g_string_append(out, lines[i]);
        g_string_append_c(out, '\n');
      }
      g_strfreev(lines);
      g_free(txt);
    }
    g_string_append_printf(out,
                           "\n# >>> UmbrielWallpicker >>>\n"
                           "background-color=%s\n"
                           "text-color=%s\n"
                           "border-color=%s\n"
                           "# <<< UmbrielWallpicker <<<\n",
                           pal->bg_bar, pal->fg_main, pal->accent1);
    g_file_set_contents(mcfg, out->str, -1, NULL);
    g_string_free(out, TRUE);
    g_free(mcfg);
    char *cmd[] = {"sh", "-c", "makoctl reload >/dev/null 2>&1 || true", NULL};
    g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
  }
  g_free(mdir);

  char *ddir = g_build_filename(home, ".config/dunst/dunstrc.d", NULL);
  char *dparent = g_path_get_dirname(ddir);
  if (g_file_test(dparent, G_FILE_TEST_IS_DIR)) {
    g_mkdir_with_parents(ddir, 0755);
    char *dpath = g_build_filename(ddir, "99-umbriel-wallpicker.conf", NULL);
    char *dconf = g_strdup_printf(
        "# UmbrielWallpicker Dynamic Dunst Colors\n"
        "[global]\nframe_color = \"%s\"\n\n"
        "[urgency_low]\nbackground = \"%s\"\nforeground = \"%s\"\nframe_color = \"%s\"\n\n"
        "[urgency_normal]\nbackground = \"%s\"\nforeground = \"%s\"\nframe_color = \"%s\"\n\n"
        "[urgency_critical]\nbackground = \"%s\"\nforeground = \"%s\"\nframe_color = \"%s\"\n",
        pal->accent1,
        pal->bg_bar, pal->fg_muted2, pal->bg_border,
        pal->bg_bar, pal->fg_main, pal->accent1,
        pal->bg_card, pal->accent1, pal->accent1);
    g_file_set_contents(dpath, dconf, -1, NULL);
    g_free(dconf);
    g_free(dpath);
    char *cmd[] = {
        "sh", "-c",
        "if pgrep -x dunst >/dev/null 2>&1; then "
        "pkill -x dunst; sleep 0.2; nohup dunst >/dev/null 2>&1 & "
        "fi",
        NULL};
    g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
  }
  g_free(dparent);
  g_free(ddir);
}

static void append_json_escaped(GString *out, const char *s) {
  if (!s)
    return;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (*p == '"' || *p == '\\') {
      g_string_append_c(out, '\\');
      g_string_append_c(out, (char)*p);
    } else if (*p == '\n') {
      g_string_append(out, "\\n");
    } else if (*p == '\r') {
      g_string_append(out, "\\r");
    } else if (*p == '\t') {
      g_string_append(out, "\\t");
    } else if (*p >= 0x20) {
      g_string_append_c(out, (char)*p);
    }
  }
}

static void export_universal_palette(const Palette *pal) {
  char *cdir = g_build_filename(g_get_user_cache_dir(), "umbriel-wallpicker", NULL);
  g_mkdir_with_parents(cdir, 0755);

  char *last_file = g_build_filename(g_get_user_config_dir(),
                                     "umbriel-wallpicker", "last_wallpaper", NULL);
  char *wp = NULL;
  if (g_file_get_contents(last_file, &wp, NULL, NULL))
    g_strstrip(wp);
  g_free(last_file);

  char *jpath = g_build_filename(cdir, "colors.json", NULL);
  GString *js = g_string_new("{\n  \"wallpaper\": \"");
  append_json_escaped(js, wp ? wp : "");
  g_string_append_printf(
      js,
      "\",\n"
      "  \"bg_deep\": \"%s\",\n"
      "  \"bg_bar\": \"%s\",\n"
      "  \"bg_card\": \"%s\",\n"
      "  \"bg_elevated\": \"%s\",\n"
      "  \"bg_border\": \"%s\",\n"
      "  \"fg_main\": \"%s\",\n"
      "  \"fg_muted1\": \"%s\",\n"
      "  \"fg_muted2\": \"%s\",\n"
      "  \"accent1\": \"%s\",\n"
      "  \"accent2\": \"%s\",\n"
      "  \"accent3\": \"%s\",\n"
      "  \"ansi\": {\n"
      "    \"red\": \"%s\",\n"
      "    \"green\": \"%s\",\n"
      "    \"yellow\": \"%s\",\n"
      "    \"blue\": \"%s\",\n"
      "    \"magenta\": \"%s\",\n"
      "    \"cyan\": \"%s\"\n"
      "  }\n}\n",
      pal->bg_deep, pal->bg_bar, pal->bg_card, pal->bg_elevated, pal->bg_border,
      pal->fg_main, pal->fg_muted1, pal->fg_muted2, pal->accent1, pal->accent2,
      pal->accent3, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan);
  g_file_set_contents(jpath, js->str, -1, NULL);
  g_string_free(js, TRUE);
  g_free(jpath);

  char *cpath = g_build_filename(cdir, "colors.css", NULL);
  char *css = g_strdup_printf(
      "/* UmbrielWallpicker Universal CSS Palette */\n"
      ":root {\n"
      "  --rp-bg-deep: %s;\n"
      "  --rp-bg-bar: %s;\n"
      "  --rp-bg-card: %s;\n"
      "  --rp-bg-elevated: %s;\n"
      "  --rp-bg-border: %s;\n"
      "  --rp-fg-main: %s;\n"
      "  --rp-fg-muted1: %s;\n"
      "  --rp-fg-muted2: %s;\n"
      "  --rp-accent1: %s;\n"
      "  --rp-accent2: %s;\n"
      "  --rp-accent3: %s;\n"
      "}\n",
      pal->bg_deep, pal->bg_bar, pal->bg_card, pal->bg_elevated, pal->bg_border,
      pal->fg_main, pal->fg_muted1, pal->fg_muted2, pal->accent1, pal->accent2,
      pal->accent3);
  g_file_set_contents(cpath, css, -1, NULL);
  g_free(css);
  g_free(cpath);

  char *spath = g_build_filename(cdir, "colors.sh", NULL);
  char *sh = g_strdup_printf(
      "# UmbrielWallpicker Shell Palette\n"
      "RP_BG_DEEP='%s'\nRP_BG_BAR='%s'\nRP_BG_CARD='%s'\n"
      "RP_BG_ELEVATED='%s'\nRP_BG_BORDER='%s'\nRP_FG_MAIN='%s'\n"
      "RP_FG_MUTED1='%s'\nRP_FG_MUTED2='%s'\nRP_ACCENT1='%s'\n"
      "RP_ACCENT2='%s'\nRP_ACCENT3='%s'\n",
      pal->bg_deep, pal->bg_bar, pal->bg_card, pal->bg_elevated, pal->bg_border,
      pal->fg_main, pal->fg_muted1, pal->fg_muted2, pal->accent1, pal->accent2,
      pal->accent3);
  g_file_set_contents(spath, sh, -1, NULL);
  g_free(sh);
  g_free(spath);
  g_free(cdir);

  if (g_cfg.hook) {
    char *hook = g_build_filename(g_get_user_config_dir(),
                                  "umbriel-wallpicker", "hook.sh", NULL);
    if (g_file_test(hook, G_FILE_TEST_IS_EXECUTABLE)) {
      char *argv[] = {hook, wp ? wp : "", (char *)pal->accent1, NULL};
      g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL,
                    NULL);
    }
    g_free(hook);
  }
  g_free(wp);
}

static void apply_target_gtk34(const Palette *pal) {
  const char *home = g_get_home_dir();
  const char *dirs[2] = {".config/gtk-3.0", ".config/gtk-4.0"};
  for (int i = 0; i < 2; i++) {
    char *dir = g_build_filename(home, dirs[i], NULL);
    g_mkdir_with_parents(dir, 0755);
    char *cpath = g_build_filename(dir, "umbriel-wallpicker-colors.css", NULL);
    char *css = g_strdup_printf(
        "/* UmbrielWallpicker Dynamic GTK Colors */\n"
        "@define-color accent_color %s;\n"
        "@define-color accent_bg_color %s;\n"
        "@define-color accent_fg_color %s;\n"
        "@define-color window_bg_color %s;\n"
        "@define-color window_fg_color %s;\n"
        "@define-color view_bg_color %s;\n"
        "@define-color view_fg_color %s;\n"
        "@define-color headerbar_bg_color %s;\n"
        "@define-color headerbar_fg_color %s;\n"
        "@define-color headerbar_border_color %s;\n"
        "@define-color headerbar_backdrop_color %s;\n"
        "@define-color sidebar_bg_color %s;\n"
        "@define-color sidebar_fg_color %s;\n"
        "@define-color sidebar_backdrop_color %s;\n"
        "@define-color card_bg_color %s;\n"
        "@define-color card_fg_color %s;\n"
        "@define-color popover_bg_color %s;\n"
        "@define-color popover_fg_color %s;\n"
        "@define-color dialog_bg_color %s;\n"
        "@define-color dialog_fg_color %s;\n"
        "@define-color destructive_color %s;\n"
        "@define-color error_color %s;\n"
        "@define-color success_color %s;\n"
        "@define-color warning_color %s;\n",
        pal->accent1, pal->accent1, pal->bg_deep, pal->bg_deep, pal->fg_main,
        pal->bg_bar, pal->fg_main, pal->bg_bar, pal->fg_main, pal->bg_border,
        pal->bg_deep, pal->bg_bar, pal->fg_main, pal->bg_deep, pal->bg_card,
        pal->fg_main, pal->bg_card, pal->fg_main, pal->bg_card, pal->fg_main,
        pal->ansi_red, pal->ansi_red, pal->ansi_green, pal->ansi_yellow);
    g_file_set_contents(cpath, css, -1, NULL);
    g_free(css);

    char *gpath = g_build_filename(dir, "gtk.css", NULL);
    ensure_line_prefix(gpath, "umbriel-wallpicker-colors.css",
                       "@import \"umbriel-wallpicker-colors.css\";",
                       "@import \"umbriel-wallpicker-colors.css\";\n");
    g_free(gpath);
    g_free(cpath);
    g_free(dir);
  }

  // Force already-open GTK3 and GTK4 windows to reload CSS live via gsettings toggle
  char *cmd[] = {
      "sh", "-c",
      "if command -v gsettings >/dev/null 2>&1; then "
      "th=$(gsettings get org.gnome.desktop.interface gtk-theme 2>/dev/null | tr -d \"'\"); "
      "if [ -n \"$th\" ]; then "
      "tmp=Adwaita; [ \"$th\" = Adwaita ] && tmp=HighContrast; "
      "gsettings set org.gnome.desktop.interface gtk-theme \"$tmp\" >/dev/null 2>&1; "
      "gsettings set org.gnome.desktop.interface gtk-theme \"$th\" >/dev/null 2>&1; "
      "fi; "
      "cs=$(gsettings get org.gnome.desktop.interface color-scheme 2>/dev/null | tr -d \"'\"); "
      "if [ -n \"$cs\" ]; then "
      "tmp=prefer-light; [ \"$cs\" = prefer-light ] && tmp=prefer-dark; "
      "gsettings set org.gnome.desktop.interface color-scheme \"$tmp\" >/dev/null 2>&1; "
      "gsettings set org.gnome.desktop.interface color-scheme \"$cs\" >/dev/null 2>&1; "
      "fi; "
      "fi",
      NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static void apply_target_ghostty(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/ghostty", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *tpath = g_build_filename(dir, "umbriel-wallpicker-colors", NULL);
  char *conf = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Ghostty Colors\n"
      "background = %s\n"
      "foreground = %s\n"
      "cursor-color = %s\n"
      "selection-background = %s\n"
      "selection-foreground = %s\n"
      "palette = 0=%s\npalette = 1=%s\npalette = 2=%s\npalette = 3=%s\n"
      "palette = 4=%s\npalette = 5=%s\npalette = 6=%s\npalette = 7=%s\n"
      "palette = 8=%s\npalette = 9=%s\npalette = 10=%s\npalette = 11=%s\n"
      "palette = 12=%s\npalette = 13=%s\npalette = 14=%s\npalette = 15=%s\n",
      pal->bg_deep, pal->fg_main, pal->accent1, pal->bg_elevated, pal->fg_main,
      pal->bg_card, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan, pal->fg_muted2,
      pal->bg_elevated, pal->ansi_red, pal->ansi_green, pal->ansi_yellow,
      pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan, pal->fg_main);
  g_file_set_contents(tpath, conf, -1, NULL);
  g_free(conf);
  g_free(tpath);

  char *cfg1 = g_build_filename(dir, "config.ghostty", NULL);
  char *cfg2 = g_build_filename(dir, "config", NULL);
  gboolean ghostty_cfg = FALSE;
  if (g_file_test(cfg1, G_FILE_TEST_EXISTS)) {
    ensure_line_at_end(cfg1, "umbriel-wallpicker-colors",
                       "config-file = ?umbriel-wallpicker-colors");
    touch_file(cfg1);
    ghostty_cfg = TRUE;
  }
  if (g_file_test(cfg2, G_FILE_TEST_EXISTS)) {
    ensure_line_at_end(cfg2, "umbriel-wallpicker-colors",
                       "config-file = ?umbriel-wallpicker-colors");
    touch_file(cfg2);
    ghostty_cfg = TRUE;
  }
  if (!ghostty_cfg && is_writable_or_new(cfg2)) {
    g_file_set_contents(cfg2, "config-file = ?umbriel-wallpicker-colors\n", -1, NULL);
  }
  g_free(cfg1);
  g_free(cfg2);
  g_free(dir);

  // Ghostty reloads its whole configuration on SIGUSR2.
  signal_proc_like("ghostty", SIGUSR2);
}

static void apply_target_alacritty(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/alacritty", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *tpath = g_build_filename(dir, "umbriel-wallpicker-colors.toml", NULL);
  char *toml = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Alacritty Colors\n"
      "[colors.primary]\n"
      "background = \"%s\"\n"
      "foreground = \"%s\"\n\n"
      "[colors.cursor]\n"
      "text = \"%s\"\n"
      "cursor = \"%s\"\n\n"
      "[colors.selection]\n"
      "text = \"%s\"\n"
      "background = \"%s\"\n\n"
      "[colors.normal]\n"
      "black = \"%s\"\nred = \"%s\"\ngreen = \"%s\"\nyellow = \"%s\"\n"
      "blue = \"%s\"\nmagenta = \"%s\"\ncyan = \"%s\"\nwhite = \"%s\"\n\n"
      "[colors.bright]\n"
      "black = \"%s\"\nred = \"%s\"\ngreen = \"%s\"\nyellow = \"%s\"\n"
      "blue = \"%s\"\nmagenta = \"%s\"\ncyan = \"%s\"\nwhite = \"%s\"\n",
      pal->bg_deep, pal->fg_main, pal->bg_deep, pal->accent1, pal->fg_main,
      pal->bg_elevated, pal->bg_card, pal->ansi_red, pal->ansi_green,
      pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan,
      pal->fg_muted2, pal->bg_elevated, pal->ansi_red, pal->ansi_green,
      pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan,
      pal->fg_main);
  g_file_set_contents(tpath, toml, -1, NULL);
  g_free(toml);
  g_free(tpath);

  char *cfg = g_build_filename(dir, "alacritty.toml", NULL);
  char *legacy_yml = g_build_filename(dir, "alacritty.yml", NULL);
  char *legacy_yaml = g_build_filename(dir, "alacritty.yaml", NULL);
  char *txt = NULL;
  if (!g_file_test(cfg, G_FILE_TEST_EXISTS) &&
      !g_file_test(legacy_yml, G_FILE_TEST_EXISTS) &&
      !g_file_test(legacy_yaml, G_FILE_TEST_EXISTS) &&
      is_writable_or_new(cfg)) {
    const char *starter =
        "[general]\n"
        "import = [\"~/.config/alacritty/umbriel-wallpicker-colors.toml\"]\n";
    g_file_set_contents(cfg, starter, -1, NULL);
  }
  g_free(legacy_yml);
  g_free(legacy_yaml);
  if (g_file_get_contents(cfg, &txt, NULL, NULL)) {
    if (!strstr(txt, "umbriel-wallpicker-colors.toml") && is_writable_or_new(cfg)) {
      char *bak = g_strdup_printf("%s.bak_umbriel-wallpicker", cfg);
      if (!g_file_test(bak, G_FILE_TEST_EXISTS))
        g_file_set_contents(bak, txt, -1, NULL);
      g_free(bak);

      const char *imp_line = "\"~/.config/alacritty/umbriel-wallpicker-colors.toml\"";
      char *gen = strstr(txt, "[general]");
      char *updated = NULL;
      if (gen) {
        char *imp = strstr(gen, "import");
        char *next_sec = strstr(gen + 9, "\n[");
        if (imp && (!next_sec || imp < next_sec)) {
          char *br = strchr(imp, '[');
          if (br && (!next_sec || br < next_sec)) {
            size_t pre = (size_t)(br + 1 - txt);
            updated = g_strdup_printf("%.*s%s, %s", (int)pre, txt, imp_line,
                                      br + 1);
          }
        }
        if (!updated) {
          char *nl = strchr(gen, '\n');
          if (nl) {
            size_t pre = (size_t)(nl + 1 - txt);
            updated = g_strdup_printf("%.*simport = [%s]\n%s", (int)pre, txt,
                                      imp_line, nl + 1);
          }
        }
      }
      if (!updated) {
        updated = g_strdup_printf("[general]\nimport = [%s]\n\n%s", imp_line,
                                  txt);
      }
      g_file_set_contents(cfg, updated, -1, NULL);
      g_free(updated);
    }
    g_free(txt);
  }
  touch_file(cfg);
  g_free(cfg);
  g_free(dir);
}

static void apply_target_wezterm(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/wezterm", NULL);
  char *cdir = g_build_filename(dir, "colors", NULL);
  g_mkdir_with_parents(cdir, 0755);

  char *tpath = g_build_filename(cdir, "umbriel-wallpicker.toml", NULL);
  char *toml = g_strdup_printf(
      "# UmbrielWallpicker Dynamic WezTerm Theme\n"
      "[colors]\n"
      "foreground = \"%s\"\n"
      "background = \"%s\"\n"
      "cursor_bg = \"%s\"\n"
      "cursor_fg = \"%s\"\n"
      "cursor_border = \"%s\"\n"
      "selection_fg = \"%s\"\n"
      "selection_bg = \"%s\"\n"
      "ansi = [\"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\"]\n"
      "brights = [\"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\"]\n",
      pal->fg_main, pal->bg_deep, pal->accent1, pal->bg_deep, pal->accent1,
      pal->fg_main, pal->bg_elevated, pal->bg_card, pal->ansi_red,
      pal->ansi_green, pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta,
      pal->ansi_cyan, pal->fg_muted2, pal->bg_elevated, pal->ansi_red,
      pal->ansi_green, pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta,
      pal->ansi_cyan, pal->fg_main);
  g_file_set_contents(tpath, toml, -1, NULL);
  g_free(toml);
  g_free(tpath);

  char *lpath = g_build_filename(dir, "umbriel-wallpicker-colors.lua", NULL);
  char *lua = g_strdup_printf(
      "-- UmbrielWallpicker Dynamic WezTerm Colors\n"
      "return {\n"
      "  foreground = \"%s\",\n"
      "  background = \"%s\",\n"
      "  cursor_bg = \"%s\",\n"
      "  cursor_fg = \"%s\",\n"
      "  selection_fg = \"%s\",\n"
      "  selection_bg = \"%s\",\n"
      "  ansi = { \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\" },\n"
      "  brights = { \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\", \"%s\" },\n"
      "}\n",
      pal->fg_main, pal->bg_deep, pal->accent1, pal->bg_deep, pal->fg_main,
      pal->bg_elevated, pal->bg_card, pal->ansi_red, pal->ansi_green,
      pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan,
      pal->fg_muted2, pal->bg_elevated, pal->ansi_red, pal->ansi_green,
      pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta, pal->ansi_cyan,
      pal->fg_main);
  g_file_set_contents(lpath, lua, -1, NULL);
  g_free(lua);
  g_free(lpath);

  char *wlua = g_build_filename(dir, "wezterm.lua", NULL);
  char *wtoml = g_build_filename(dir, "wezterm.toml", NULL);
  if (!g_file_test(wlua, G_FILE_TEST_EXISTS) &&
      !g_file_test(wtoml, G_FILE_TEST_EXISTS) && is_writable_or_new(wlua)) {
    g_file_set_contents(
        wlua,
        "local colors = require('umbriel-wallpicker-colors')\n"
        "return { colors = colors }\n",
        -1, NULL);
  }
  g_free(wtoml);
  touch_file(wlua);
  g_free(wlua);
  g_free(cdir);
  g_free(dir);
}

static void apply_target_niri(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/niri", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *kpath = g_build_filename(dir, "umbriel-wallpicker-colors.kdl", NULL);
  char *kdl = g_strdup_printf(
      "// UmbrielWallpicker Dynamic Niri Colors\n"
      "layout {\n"
      "    focus-ring {\n"
      "        active-color \"%s\"\n"
      "        inactive-color \"%s\"\n"
      "        urgent-color \"%s\"\n"
      "    }\n"
      "    border {\n"
      "        active-color \"%s\"\n"
      "        inactive-color \"%s\"\n"
      "        urgent-color \"%s\"\n"
      "    }\n"
      "}\n",
      pal->accent1, pal->bg_elevated, pal->ansi_red, pal->accent1,
      pal->bg_elevated, pal->ansi_red);
  g_file_set_contents(kpath, kdl, -1, NULL);
  g_free(kdl);
  g_free(kpath);

  char *cfg = g_build_filename(dir, "config.kdl", NULL);
  if (g_file_test(cfg, G_FILE_TEST_EXISTS)) {
    ensure_line_at_end(cfg, "umbriel-wallpicker-colors.kdl",
                       "include \"umbriel-wallpicker-colors.kdl\"");
    touch_file(cfg);
  }
  g_free(cfg);
  g_free(dir);
}

static void apply_target_sway(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/sway", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *spath = g_build_filename(dir, "umbriel-wallpicker-colors", NULL);
  char *sway = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Sway Borders\n"
      "client.focused          %s %s %s %s %s\n"
      "client.focused_inactive %s %s %s %s %s\n"
      "client.unfocused        %s %s %s %s %s\n"
      "client.urgent           %s %s %s %s %s\n",
      pal->accent1, pal->bg_bar, pal->fg_main, pal->accent2, pal->accent1,
      pal->bg_border, pal->bg_deep, pal->fg_muted2, pal->bg_elevated,
      pal->bg_border, pal->bg_border, pal->bg_deep, pal->fg_muted1,
      pal->bg_elevated, pal->bg_border, pal->ansi_red, pal->bg_card,
      pal->fg_main, pal->ansi_red, pal->ansi_red);
  g_file_set_contents(spath, sway, -1, NULL);
  g_free(sway);
  g_free(spath);

  char *cfg = g_build_filename(dir, "config", NULL);
  if (g_file_test(cfg, G_FILE_TEST_EXISTS))
    ensure_line_at_end(cfg, "umbriel-wallpicker-colors",
                       "include ~/.config/sway/umbriel-wallpicker-colors");
  g_free(cfg);
  g_free(dir);

  char *cmd[] = {"sh", "-c", "swaymsg reload >/dev/null 2>&1 || true", NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static void apply_target_pywalfox(const Palette *pal) {
  char *wdir = g_build_filename(g_get_home_dir(), ".cache/wal", NULL);
  g_mkdir_with_parents(wdir, 0755);

  char *last_file = g_build_filename(g_get_user_config_dir(),
                                     "umbriel-wallpicker", "last_wallpaper", NULL);
  char *wp = NULL;
  if (g_file_get_contents(last_file, &wp, NULL, NULL))
    g_strstrip(wp);
  g_free(last_file);

  char *jpath = g_build_filename(wdir, "colors.json", NULL);
  GString *js = g_string_new("{\n  \"wallpaper\": \"");
  append_json_escaped(js, wp ? wp : "");
  g_string_append_printf(
      js,
      "\",\n"
      "  \"alpha\": \"100\",\n"
      "  \"special\": {\n"
      "    \"background\": \"%s\",\n"
      "    \"foreground\": \"%s\",\n"
      "    \"cursor\": \"%s\"\n"
      "  },\n"
      "  \"colors\": {\n"
      "    \"color0\": \"%s\",\n    \"color1\": \"%s\",\n"
      "    \"color2\": \"%s\",\n    \"color3\": \"%s\",\n"
      "    \"color4\": \"%s\",\n    \"color5\": \"%s\",\n"
      "    \"color6\": \"%s\",\n    \"color7\": \"%s\",\n"
      "    \"color8\": \"%s\",\n    \"color9\": \"%s\",\n"
      "    \"color10\": \"%s\",\n   \"color11\": \"%s\",\n"
      "    \"color12\": \"%s\",\n   \"color13\": \"%s\",\n"
      "    \"color14\": \"%s\",\n   \"color15\": \"%s\"\n"
      "  }\n}\n",
      pal->bg_deep, pal->fg_main, pal->accent1, pal->bg_card, pal->ansi_red,
      pal->ansi_green, pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta,
      pal->ansi_cyan, pal->fg_muted2, pal->bg_elevated, pal->ansi_red,
      pal->ansi_green, pal->ansi_yellow, pal->ansi_blue, pal->ansi_magenta,
      pal->ansi_cyan, pal->fg_main);
  g_file_set_contents(jpath, js->str, -1, NULL);
  g_string_free(js, TRUE);
  g_free(jpath);
  g_free(wp);
  g_free(wdir);

  char *cmd[] = {"sh", "-c", "pywalfox update >/dev/null 2>&1 || true", NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static void apply_target_neovim(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/nvim/colors", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *lpath = g_build_filename(dir, "umbriel-wallpicker.lua", NULL);
  char *lua = g_strdup_printf(
      "-- UmbrielWallpicker Dynamic Neovim Colorscheme\n"
      "vim.cmd('hi clear')\n"
      "if vim.fn.exists('syntax_on') == 1 then vim.cmd('syntax reset') end\n"
      "vim.g.colors_name = 'umbriel-wallpicker'\n"
      "local hl = function(g, opts) vim.api.nvim_set_hl(0, g, opts) end\n"
      "hl('Normal',       { fg = '%s', bg = '%s' })\n"
      "hl('NormalFloat',  { fg = '%s', bg = '%s' })\n"
      "hl('FloatBorder',  { fg = '%s', bg = '%s' })\n"
      "hl('CursorLine',   { bg = '%s' })\n"
      "hl('Visual',       { bg = '%s' })\n"
      "hl('LineNr',       { fg = '%s' })\n"
      "hl('CursorLineNr', { fg = '%s', bold = true })\n"
      "hl('Comment',      { fg = '%s', italic = true })\n"
      "hl('StatusLine',   { fg = '%s', bg = '%s' })\n"
      "hl('StatusLineNC', { fg = '%s', bg = '%s' })\n"
      "hl('Pmenu',        { fg = '%s', bg = '%s' })\n"
      "hl('PmenuSel',     { fg = '%s', bg = '%s', bold = true })\n"
      "hl('Search',       { fg = '%s', bg = '%s' })\n"
      "hl('Statement',    { fg = '%s' })\n"
      "hl('Keyword',      { fg = '%s' })\n"
      "hl('Function',     { fg = '%s' })\n"
      "hl('Identifier',   { fg = '%s' })\n"
      "hl('String',       { fg = '%s' })\n"
      "hl('Number',       { fg = '%s' })\n"
      "hl('Type',         { fg = '%s' })\n"
      "hl('Constant',     { fg = '%s' })\n"
      "hl('Error',        { fg = '%s' })\n"
      "hl('WarningMsg',   { fg = '%s' })\n",
      pal->fg_main, pal->bg_deep, pal->fg_main, pal->bg_bar, pal->bg_border,
      pal->bg_bar, pal->bg_card, pal->bg_elevated, pal->fg_muted1, pal->accent1,
      pal->fg_muted1, pal->fg_main, pal->bg_card, pal->fg_muted1, pal->bg_bar,
      pal->fg_main, pal->bg_card, pal->bg_deep, pal->accent1, pal->bg_deep,
      pal->accent2, pal->accent1, pal->ansi_magenta, pal->ansi_blue,
      pal->fg_main, pal->ansi_green, pal->ansi_yellow, pal->ansi_cyan,
      pal->accent2, pal->ansi_red, pal->ansi_yellow);
  g_file_set_contents(lpath, lua, -1, NULL);
  g_free(lua);
  g_free(lpath);
  g_free(dir);

  char *cmd[] = {
      "sh", "-c",
      "for s in \"${XDG_RUNTIME_DIR:-/run/user/$(id -u)}\"/nvim.*.0; do "
      "[ -S \"$s\" ] && nvim --server \"$s\" --remote-send "
      "'<Cmd>colorscheme umbriel-wallpicker<CR>' >/dev/null 2>&1 & "
      "done",
      NULL};
  g_spawn_async(NULL, cmd, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static void apply_target_btop(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/btop/themes", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *tpath = g_build_filename(dir, "umbriel-wallpicker.theme", NULL);
  char *theme = g_strdup_printf(
      "# UmbrielWallpicker Dynamic btop Theme\n"
      "theme[main_bg]=\"%s\"\n"
      "theme[main_fg]=\"%s\"\n"
      "theme[title]=\"%s\"\n"
      "theme[hi_fg]=\"%s\"\n"
      "theme[selected_bg]=\"%s\"\n"
      "theme[selected_fg]=\"%s\"\n"
      "theme[inactive_fg]=\"%s\"\n"
      "theme[graph_text]=\"%s\"\n"
      "theme[meter_bg]=\"%s\"\n"
      "theme[proc_misc]=\"%s\"\n"
      "theme[cpu_box]=\"%s\"\n"
      "theme[mem_box]=\"%s\"\n"
      "theme[net_box]=\"%s\"\n"
      "theme[proc_box]=\"%s\"\n"
      "theme[div_line]=\"%s\"\n"
      "theme[temp_start]=\"%s\"\ntheme[temp_mid]=\"%s\"\ntheme[temp_end]=\"%s\"\n"
      "theme[cpu_start]=\"%s\"\ntheme[cpu_mid]=\"%s\"\ntheme[cpu_end]=\"%s\"\n"
      "theme[free_start]=\"%s\"\ntheme[free_mid]=\"%s\"\ntheme[free_end]=\"%s\"\n"
      "theme[cached_start]=\"%s\"\ntheme[cached_mid]=\"%s\"\ntheme[cached_end]=\"%s\"\n"
      "theme[available_start]=\"%s\"\ntheme[available_mid]=\"%s\"\ntheme[available_end]=\"%s\"\n"
      "theme[used_start]=\"%s\"\ntheme[used_mid]=\"%s\"\ntheme[used_end]=\"%s\"\n"
      "theme[download_start]=\"%s\"\ntheme[download_mid]=\"%s\"\ntheme[download_end]=\"%s\"\n"
      "theme[upload_start]=\"%s\"\ntheme[upload_mid]=\"%s\"\ntheme[upload_end]=\"%s\"\n"
      "theme[process_start]=\"%s\"\ntheme[process_mid]=\"%s\"\ntheme[process_end]=\"%s\"\n",
      pal->bg_deep, pal->fg_main, pal->accent1, pal->accent1, pal->bg_elevated,
      pal->accent1, pal->fg_muted1, pal->fg_muted2, pal->bg_card, pal->accent2,
      pal->bg_border, pal->bg_border, pal->bg_border, pal->bg_border,
      pal->bg_border, pal->ansi_green, pal->ansi_yellow, pal->ansi_red,
      pal->accent1, pal->accent2, pal->ansi_red, pal->ansi_green, pal->accent2,
      pal->accent1, pal->ansi_cyan, pal->ansi_blue, pal->accent1,
      pal->ansi_yellow, pal->accent2, pal->ansi_red, pal->accent1,
      pal->ansi_yellow, pal->ansi_red, pal->ansi_cyan, pal->accent1,
      pal->accent2, pal->ansi_magenta, pal->accent2, pal->ansi_red,
      pal->ansi_green, pal->accent1, pal->ansi_red);
  g_file_set_contents(tpath, theme, -1, NULL);
  g_free(theme);

  char *cfg = g_build_filename(g_get_home_dir(), ".config/btop/btop.conf", NULL);
  char *txt = NULL;
  if (g_file_get_contents(cfg, &txt, NULL, NULL) && is_writable_or_new(cfg)) {
    GString *out = g_string_new("");
    char **lines = g_strsplit(txt, "\n", -1);
    gboolean replaced = FALSE;
    for (int i = 0; lines[i]; i++) {
      if (g_str_has_prefix(lines[i], "color_theme =")) {
        g_string_append_printf(out, "color_theme = \"%s\"\n", tpath);
        replaced = TRUE;
      } else {
        g_string_append(out, lines[i]);
        g_string_append_c(out, '\n');
      }
    }
    g_strfreev(lines);
    if (!replaced)
      g_string_append_printf(out, "color_theme = \"%s\"\n", tpath);
    g_file_set_contents(cfg, out->str, -1, NULL);
    g_string_free(out, TRUE);
  }
  g_free(txt);
  g_free(cfg);
  g_free(tpath);
  g_free(dir);

  signal_proc_like("btop", SIGUSR2);
}

static void apply_target_yazi(const Palette *pal) {
  char *fdir = g_build_filename(g_get_home_dir(),
                                ".config/yazi/flavors/umbriel-wallpicker.yazi", NULL);
  g_mkdir_with_parents(fdir, 0755);
  char *fpath = g_build_filename(fdir, "flavor.toml", NULL);
  char *toml = g_strdup_printf(
      "# UmbrielWallpicker Dynamic Yazi Flavor\n"
      "[mgr]\n"
      "cwd = { fg = \"%s\" }\n"
      "hovered = { fg = \"%s\", bg = \"%s\", bold = true }\n"
      "preview_hovered = { underline = true }\n"
      "find_keyword = { fg = \"%s\", bold = true, italic = true }\n"
      "find_position = { fg = \"%s\", bg = \"reset\", italic = true }\n"
      "marker_copied = { fg = \"%s\", bg = \"%s\" }\n"
      "marker_cut = { fg = \"%s\", bg = \"%s\" }\n"
      "marker_selected = { fg = \"%s\", bg = \"%s\" }\n"
      "border_symbol = \"│\"\n"
      "border_style = { fg = \"%s\" }\n\n"
      "[tabs]\n"
      "active = { fg = \"%s\", bg = \"%s\", bold = true }\n"
      "inactive = { fg = \"%s\", bg = \"%s\" }\n\n"
      "[mode]\n"
      "normal_main = { fg = \"%s\", bg = \"%s\", bold = true }\n"
      "normal_alt = { fg = \"%s\", bg = \"%s\" }\n"
      "select_main = { fg = \"%s\", bg = \"%s\", bold = true }\n"
      "select_alt = { fg = \"%s\", bg = \"%s\" }\n"
      "unset_main = { fg = \"%s\", bg = \"%s\", bold = true }\n"
      "unset_alt = { fg = \"%s\", bg = \"%s\" }\n\n"
      "[status]\n"
      "overall = { fg = \"%s\", bg = \"%s\" }\n"
      "progress_label = { fg = \"%s\", bold = true }\n"
      "progress_normal = { fg = \"%s\", bg = \"%s\" }\n\n"
      "[input]\n"
      "border = { fg = \"%s\" }\n"
      "title = { fg = \"%s\" }\n"
      "value = { fg = \"%s\" }\n"
      "selected = { reversed = true }\n",
      pal->accent1, pal->bg_deep, pal->accent1, pal->ansi_yellow, pal->accent2,
      pal->ansi_green, pal->ansi_green, pal->ansi_red, pal->ansi_red,
      pal->accent1, pal->accent1, pal->bg_border, pal->bg_deep, pal->accent1,
      pal->fg_muted2, pal->bg_card, pal->bg_deep, pal->accent1, pal->accent1,
      pal->bg_card, pal->bg_deep, pal->accent2, pal->accent2, pal->bg_card,
      pal->bg_deep, pal->ansi_red, pal->ansi_red, pal->bg_card, pal->fg_main,
      pal->bg_bar, pal->fg_main, pal->accent1, pal->bg_elevated, pal->accent1,
      pal->fg_main, pal->fg_main);
  g_file_set_contents(fpath, toml, -1, NULL);
  g_free(toml);
  g_free(fpath);
  g_free(fdir);

  char *tpath =
      g_build_filename(g_get_home_dir(), ".config/yazi/theme.toml", NULL);
  char *txt = NULL;
  if (!g_file_get_contents(tpath, &txt, NULL, NULL)) {
    if (is_writable_or_new(tpath)) {
      g_file_set_contents(
          tpath, "[flavor]\ndark = \"umbriel-wallpicker\"\nlight = \"umbriel-wallpicker\"\n",
          -1, NULL);
    }
  } else {
    if (!strstr(txt, "[flavor]") && is_writable_or_new(tpath)) {
      char *upd = g_strdup_printf(
          "[flavor]\ndark = \"umbriel-wallpicker\"\nlight = \"umbriel-wallpicker\"\n\n%s",
          txt);
      g_file_set_contents(tpath, upd, -1, NULL);
      g_free(upd);
    }
    g_free(txt);
  }
  g_free(tpath);
}

static void apply_target_cava(const Palette *pal) {
  char *dir = g_build_filename(g_get_home_dir(), ".config/cava", NULL);
  g_mkdir_with_parents(dir, 0755);
  char *cpath = g_build_filename(dir, "config", NULL);
  if (is_writable_or_new(cpath)) {
    char *txt = NULL;
    gboolean exists = g_file_get_contents(cpath, &txt, NULL, NULL);
    GString *out = g_string_new("");
    gboolean has_color_sec = FALSE;
    gboolean wrote_blk = FALSE;

    char *blk = g_strdup_printf(
        "# >>> UmbrielWallpicker >>>\n"
        "gradient = 1\n"
        "gradient_count = 3\n"
        "gradient_color_1 = '%s'\n"
        "gradient_color_2 = '%s'\n"
        "gradient_color_3 = '%s'\n"
        "# <<< UmbrielWallpicker <<<\n",
        pal->accent1, pal->accent2, pal->accent3);

    if (exists) {
      char **lines = g_strsplit(txt, "\n", -1);
      gboolean in_color = FALSE;
      gboolean in_rp = FALSE;
      for (int i = 0; lines[i]; i++) {
        const char *ln = lines[i];
        if (!in_rp && g_str_has_prefix(ln, "# >>> UmbrielWallpicker >>>")) {
          in_rp = TRUE;
          continue;
        }
        if (in_rp) {
          if (g_str_has_prefix(ln, "# <<< UmbrielWallpicker <<<"))
            in_rp = FALSE;
          continue;
        }
        if (ln[0] == '[') {
          if (in_color && !wrote_blk) {
            g_string_append(out, blk);
            wrote_blk = TRUE;
          }
          in_color = (g_str_has_prefix(ln, "[color]"));
          if (in_color)
            has_color_sec = TRUE;
        } else if (in_color && (g_str_has_prefix(ln, "gradient") ||
                                g_str_has_prefix(ln, "; gradient"))) {
          continue;
        }
        g_string_append(out, ln);
        g_string_append_c(out, '\n');
      }
      g_strfreev(lines);
      g_free(txt);
    }
    if (!has_color_sec) {
      g_string_append(out, "\n[color]\n");
      g_string_append(out, blk);
    } else if (!wrote_blk) {
      g_string_append(out, blk);
    }
    g_file_set_contents(cpath, out->str, -1, NULL);
    g_free(blk);
    g_string_free(out, TRUE);
  }
  g_free(cpath);
  g_free(dir);

  signal_proc_like("cava", SIGUSR1);
}

static void pal_to_hex11(const Palette *pal, char out_h[11][8]) {
  memcpy(out_h[0], pal->bg_deep, 8);
  memcpy(out_h[1], pal->bg_bar, 8);
  memcpy(out_h[2], pal->bg_card, 8);
  memcpy(out_h[3], pal->bg_elevated, 8);
  memcpy(out_h[4], pal->bg_border, 8);
  memcpy(out_h[5], pal->fg_main, 8);
  memcpy(out_h[6], pal->fg_muted1, 8);
  memcpy(out_h[7], pal->fg_muted2, 8);
  memcpy(out_h[8], pal->accent1, 8);
  memcpy(out_h[9], pal->accent2, 8);
  memcpy(out_h[10], pal->accent3, 8);
}

static void read_target_palette(const char *tag, char out_old[11][8]) {
  read_saved_palette(NULL, out_old);
  if (!tag)
    return;
  char *fname = g_strdup_printf("theme-state_%s", tag);
  char *path =
      g_build_filename(g_get_user_config_dir(), "umbriel-wallpicker", fname, NULL);
  g_free(fname);
  char *txt = NULL;
  if (g_file_get_contents(path, &txt, NULL, NULL)) {
    char *line = txt;
    int idx = 0;
    while (line && idx < 11) {
      char *nl = strchr(line, '\n');
      if (nl)
        *nl = '\0';
      if (line[0] == '#' && strlen(line) >= 7) {
        memcpy(out_old[idx], line, 7);
        out_old[idx][7] = '\0';
        idx++;
      }
      line = nl ? nl + 1 : NULL;
    }
    g_free(txt);
  }
  g_free(path);
}

static void save_target_palette(const char *tag, char new_h[11][8]) {
  if (!tag)
    return;
  char *fname = g_strdup_printf("theme-state_%s", tag);
  char *path =
      g_build_filename(g_get_user_config_dir(), "umbriel-wallpicker", fname, NULL);
  g_free(fname);
  GString *st = g_string_new("");
  for (int i = 0; i < 11; i++)
    g_string_append_printf(st, "%s\n", new_h[i]);
  g_file_set_contents(path, st->str, -1, NULL);
  g_string_free(st, TRUE);
  g_free(path);
}

static void sync_all_themes_impl(const Palette *pal) {
  char old_h[11][8];
  char new_h[11][8];
  pal_to_hex11(pal, new_h);

  if (g_cfg.quickshell) {
    read_target_palette("quickshell", old_h);
    if (apply_target_quickshell(pal, old_h, new_h))
      save_target_palette("quickshell", new_h);
  }
  if (g_cfg.waybar) {
    read_target_palette("waybar", old_h);
    apply_target_waybar(pal, old_h, new_h);
    save_target_palette("waybar", new_h);
  }
  if (g_cfg.hyprpanel)
    apply_target_hyprpanel(pal);
  if (g_cfg.ags) {
    read_target_palette("ags", old_h);
    apply_target_scss_bar(
        ".config/ags", "style.scss", "@import './umbriel-wallpicker-colors.scss';",
        "command -v ags >/dev/null 2>&1 && (ags -q; nohup ags >/dev/null 2>&1 &) || true",
        pal, old_h, new_h);
    save_target_palette("ags", new_h);
  }
  if (g_cfg.eww) {
    read_target_palette("eww", old_h);
    apply_target_scss_bar(
        ".config/eww", "eww.scss", "@import \"./umbriel-wallpicker-colors.scss\";",
        "eww reload >/dev/null 2>&1 || true", pal, old_h, new_h);
    save_target_palette("eww", new_h);
  }
  if (g_cfg.polybar) {
    read_target_palette("polybar", old_h);
    apply_target_polybar(pal, old_h, new_h);
    save_target_palette("polybar", new_h);
  }
  if (g_cfg.swaync) {
    read_target_palette("swaync", old_h);
    apply_target_swaync(pal, old_h, new_h);
    save_target_palette("swaync", new_h);
  }
  if (g_cfg.kitty)
    apply_target_kitty(pal);
  if (g_cfg.foot)
    apply_target_foot(pal);
  if (g_cfg.ghostty)
    apply_target_ghostty(pal);
  if (g_cfg.alacritty)
    apply_target_alacritty(pal);
  if (g_cfg.wezterm)
    apply_target_wezterm(pal);
  if (g_cfg.starship) {
    read_target_palette("starship", old_h);
    if (apply_target_starship(old_h, new_h))
      save_target_palette("starship", new_h);
  }
  if (g_cfg.hyprland)
    apply_target_hyprland(pal);
  if (g_cfg.niri)
    apply_target_niri(pal);
  if (g_cfg.sway)
    apply_target_sway(pal);
  if (g_cfg.rofi)
    apply_target_rofi(pal);
  if (g_cfg.wofi)
    apply_target_wofi(pal);
  if (g_cfg.fuzzel)
    apply_target_fuzzel(pal);
  if (g_cfg.hyprlock)
    apply_target_hyprlock(pal);
  if (g_cfg.notif)
    apply_target_notif(pal);
  if (g_cfg.gtk34)
    apply_target_gtk34(pal);
  if (g_cfg.pywalfox)
    apply_target_pywalfox(pal);
  if (g_cfg.neovim)
    apply_target_neovim(pal);
  if (g_cfg.btop)
    apply_target_btop(pal);
  if (g_cfg.yazi)
    apply_target_yazi(pal);
  if (g_cfg.cava)
    apply_target_cava(pal);
  if (g_cfg.vesktop)
    apply_target_vesktop(pal);
  if (g_cfg.discord_clients)
    apply_target_discord_clients(pal);

  export_universal_palette(pal);

  char *state_dir = g_build_filename(g_get_user_config_dir(), "umbriel-wallpicker", NULL);
  g_mkdir_with_parents(state_dir, 0755);
  g_free(state_dir);
  char *state_path = g_build_filename(g_get_user_config_dir(),
                                      "umbriel-wallpicker", "palette.state", NULL);
  GString *st_out = g_string_new("");
  for (int i = 0; i < 11; i++)
    g_string_append_printf(st_out, "%s\n", new_h[i]);
  g_file_set_contents(state_path, st_out->str, -1, NULL);
  g_string_free(st_out, TRUE);
  g_free(state_path);
}

static void get_active_palette_impl(Palette *pal) {
  char *last_file = g_build_filename(g_get_user_config_dir(),
                                     "umbriel-wallpicker", "last_wallpaper", NULL);
  char *wp = NULL;
  if (g_file_get_contents(last_file, &wp, NULL, NULL)) {
    g_strstrip(wp);
    if (wp[0] != '\0' && g_file_test(wp, G_FILE_TEST_EXISTS)) {
      char ext[16] = {0};
      gboolean vid = has_ext(wp, VID_EXTS, ext, sizeof(ext));
      char *hash = g_compute_checksum_for_string(G_CHECKSUM_MD5, wp, -1);
      char *thumb = g_strdup_printf("%s/umbriel-wallpicker/theme-thumbs/v6-%s.jpg",
                                    g_get_user_cache_dir(), hash);
      extract_palette(wp, thumb, vid, pal);
      g_free(thumb);
      g_free(hash);
      g_free(wp);
      g_free(last_file);
      return;
    }
    g_free(wp);
  }
  g_free(last_file);

  char dummy[11][8];
  read_saved_palette(pal, dummy);
}

static gboolean tool_available(const char *name) {
  char *p = g_find_program_in_path(name);
  if (!p)
    return FALSE;
  g_free(p);
  return TRUE;
}
static gboolean path_is_gif(const char *path) {
  if (!path)
    return FALSE;
  const char *dot = strrchr(path, '.');
  return dot && strcasecmp(dot, ".gif") == 0;
}

static char *build_transition_args(const char **out_wait_sec) {
  const char *t = sanitize_transition(g_cfg.transition);
  if (strcmp(t, "grow") == 0) {
    if (out_wait_sec)
      *out_wait_sec = "0.65";
    return g_strdup(
        "--transition-type grow --transition-pos center "
        "--transition-step 16 --transition-duration 0.65 "
        "--transition-bezier 0.22,1,0.36,1 --transition-fps 60");
  }
  if (strcmp(t, "wipe") == 0) {
    if (out_wait_sec)
      *out_wait_sec = "0.60";
    return g_strdup(
        "--transition-type wipe --transition-angle 30 "
        "--transition-step 16 --transition-duration 0.60 "
        "--transition-bezier 0.22,1,0.36,1 --transition-fps 60");
  }
  if (strcmp(t, "outer") == 0) {
    if (out_wait_sec)
      *out_wait_sec = "0.65";
    return g_strdup(
        "--transition-type outer --transition-pos center "
        "--transition-step 16 --transition-duration 0.65 "
        "--transition-bezier 0.22,1,0.36,1 --transition-fps 60");
  }
  if (strcmp(t, "fade") == 0) {
    if (out_wait_sec)
      *out_wait_sec = "0.55";
    return g_strdup(
        "--transition-type fade --transition-step 14 "
        "--transition-duration 0.55 --transition-bezier 0.22,1,0.36,1 "
        "--transition-fps 60");
  }
  if (strcmp(t, "random") == 0) {
    if (out_wait_sec)
      *out_wait_sec = "0.65";
    return g_strdup(
        "--transition-type random --transition-step 18 "
        "--transition-duration 0.65 --transition-bezier 0.22,1,0.36,1 "
        "--transition-fps 60");
  }
  if (out_wait_sec)
    *out_wait_sec = "0.68";
  return g_strdup(
      "--transition-type wave --transition-angle 30 --transition-wave 24,12 "
      "--transition-step 18 --transition-duration 0.68 "
      "--transition-bezier 0.22,1,0.36,1 --transition-fps 60");
}

// Prefer DankMaterialShell (dms) for changing the wallpaper. awww/swww stay as
// fallbacks for systems where DMS is not installed or its shell is not running.
static gboolean dms_set_wallpaper(const char *path) {
  if (!path || !tool_available("dms"))
    return FALSE;

  gchar *argv[] = {"dms", "ipc", "call", "wallpaper", "set", (gchar *)path,
                   NULL};
  gchar *out = NULL;
  gint wait_status = 0;
  gboolean spawned = g_spawn_sync(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL,
                                  NULL, &out, NULL, &wait_status, NULL);
  gboolean success = FALSE;
  if (spawned && out) {
    // dms always exits 0, so check its confirmation message instead.
    success = strstr(out, "SUCCESS") != NULL;
  }
  g_free(out);
  return success;
}

static void apply_wallpaper_media(const char *path, const char *thumb_path,
                                  gboolean is_video, gboolean sync_colors) {
  char *last_file = g_build_filename(g_get_user_config_dir(),
                                     "umbriel-wallpicker", "last_wallpaper", NULL);
  g_file_set_contents(last_file, path, -1, NULL);
  g_free(last_file);

  gboolean had_mpv =
      proc_is_running("mpvpaper") || proc_is_running("mpvpaper-holder");
  gboolean had_other =
      proc_is_running("hyprpaper") || proc_is_running("swaybg");
  if (had_mpv) {
    kill_proc_like("mpvpaper");
    kill_proc_like("mpvpaper-holder");
  }
  if (had_other) {
    kill_proc_like("hyprpaper");
    kill_proc_like("swaybg");
  }
  if (had_mpv || had_other)
    usleep(45000);

  gboolean has_daemon = tool_available("awww") || tool_available("swww");
  gboolean dms_active = tool_available("dms");
  gboolean use_mpv_for_gif =
      !is_video && path_is_gif(path) && !has_daemon &&
      tool_available("mpvpaper");

  // On DankMaterialShell setups DMS is the wallpaper switcher. Let it change the
  // background and skip awww/swww entirely instead of running both.
  if (!is_video && dms_active && dms_set_wallpaper(path)) {
    if (sync_colors) {
      Palette pal;
      extract_palette(path, thumb_path, is_video, &pal);
      sync_all_themes_impl(&pal);
    }
    return;
  }

  const char *wait_sec = "0.68";
  char *targs = build_transition_args(&wait_sec);
  char *q = g_shell_quote(path);
  char *qt = thumb_path ? g_shell_quote(thumb_path) : g_strdup("''");
  char *cmd = NULL;

  const char *mpv_opts =
      "no-audio loop panscan=1.0 hwdec=auto scale=bilinear cscale=bilinear "
      "dscale=bilinear interpolation=no";
  const char *awww_start = proc_is_running("awww-daemon")
                               ? ""
                               : "(nohup awww-daemon >/dev/null 2>&1 &); ";
  const char *swww_start = proc_is_running("swww-daemon")
                               ? ""
                               : "(nohup swww-daemon >/dev/null 2>&1 &); ";

  if (is_video) {
    if (dms_active) {
      // DMS handles the still frame; awww/swww are intentionally not used.
      cmd = g_strdup_printf(
          "vf=\"/tmp/umbriel-wallpicker-vidframe.jpg\"; "
          "ffmpeg -y -loglevel error -noaccurate_seek -ss 0 -i %s -frames:v 1 "
          "-q:v 4 \"$vf\" >/dev/null 2>&1 || vf=%s; "
          "if [ -n \"$vf\" ] && [ -s \"$vf\" ]; then "
          "dms ipc call wallpaper set \"$vf\" >/dev/null 2>&1 && sleep %s; "
          "fi; "
          "nohup mpvpaper -o \"%s\" \"*\" %s >/tmp/umbriel-wallpicker-wp.log 2>&1 &",
          q, qt, wait_sec, mpv_opts, q);
    } else if (has_daemon) {
      cmd = g_strdup_printf(
          "vf=\"/tmp/umbriel-wallpicker-vidframe.jpg\"; "
          "ffmpeg -y -loglevel error -noaccurate_seek -ss 0 -i %s -frames:v 1 "
          "-q:v 4 \"$vf\" >/dev/null 2>&1 || vf=%s; "
          "if [ -n \"$vf\" ] && [ -s \"$vf\" ]; then "
          "if command -v awww >/dev/null 2>&1; then "
          "%si=0; while [ $i -lt 25 ]; do awww query >/dev/null 2>&1 && break; "
          "sleep 0.05; i=$((i+1)); done; "
          "awww img \"$vf\" %s >/dev/null 2>&1 && sleep %s; "
          "elif command -v swww >/dev/null 2>&1; then "
          "%si=0; while [ $i -lt 25 ]; do swww query >/dev/null 2>&1 && break; "
          "sleep 0.05; i=$((i+1)); done; "
          "swww img \"$vf\" %s >/dev/null 2>&1 && sleep %s; "
          "fi; "
          "fi; "
          "nohup mpvpaper -o \"%s\" \"*\" %s >/tmp/umbriel-wallpicker-wp.log 2>&1 &",
          q, qt, awww_start, targs, wait_sec, swww_start, targs, wait_sec,
          mpv_opts, q);
    } else {
      cmd = g_strdup_printf(
          "nohup mpvpaper -o \"%s\" \"*\" %s >/tmp/umbriel-wallpicker-wp.log 2>&1 &",
          mpv_opts, q);
    }
  } else if (use_mpv_for_gif) {
    kill_proc_like("awww-daemon");
    kill_proc_like("swww-daemon");
    usleep(70000);
    cmd = g_strdup_printf(
        "nohup mpvpaper -o \"%s\" \"*\" %s >/tmp/umbriel-wallpicker-wp.log 2>&1 &",
        mpv_opts, q);
  } else {
    cmd = g_strdup_printf(
        "if command -v awww >/dev/null 2>&1; then "
        "%si=0; while [ $i -lt 30 ]; do awww query >/dev/null 2>&1 && break; "
        "sleep 0.05; i=$((i+1)); done; "
        "awww img %s %s || nohup mpvpaper -o \"%s\" \"*\" %s "
        ">/tmp/umbriel-wallpicker-wp.log 2>&1 & "
        "elif command -v swww >/dev/null 2>&1; then "
        "%si=0; while [ $i -lt 30 ]; do swww query >/dev/null 2>&1 && break; "
        "sleep 0.05; i=$((i+1)); done; "
        "swww img %s %s || nohup mpvpaper -o \"%s\" \"*\" %s "
        ">/tmp/umbriel-wallpicker-wp.log 2>&1 & "
        "elif command -v hyprpaper >/dev/null 2>&1; then "
        "(nohup hyprpaper >/dev/null 2>&1 &); sleep 0.4; "
        "hyprctl hyprpaper unload all >/dev/null 2>&1; "
        "hyprctl hyprpaper preload %s >/dev/null 2>&1; "
        "hyprctl hyprpaper wallpaper \",%s\" >/dev/null 2>&1; "
        "elif command -v swaybg >/dev/null 2>&1; then "
        "(nohup swaybg -i %s -m fill >/dev/null 2>&1 &); "
        "else "
        "nohup mpvpaper -o \"%s\" \"*\" %s >/tmp/umbriel-wallpicker-wp.log 2>&1 & "
        "fi",
        awww_start, q, targs, mpv_opts, q, swww_start, q, targs, mpv_opts, q,
        q, q, q, mpv_opts, q);
  }
  g_free(targs);
  g_free(qt);
  g_free(q);

  char *argv[] = {"sh", "-c", cmd, NULL};
  g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
  g_free(cmd);

  if (sync_colors) {
    Palette pal;
    extract_palette(path, thumb_path, is_video, &pal);
    sync_all_themes_impl(&pal);
  }
}


void umb_theme_init(void){
    umb_theme_load_settings();
}

void umb_theme_apply_wallpaper(const char *path, gboolean is_video, gboolean sync_colors){
    if(!path || !*path) return;
    char *hash = g_compute_checksum_for_string(G_CHECKSUM_MD5, path, -1);
    char *thumb = g_strdup_printf("%s/umbriel-wallpicker/theme-thumbs/v6-%s.jpg",
                                  g_get_user_cache_dir(), hash);
    char *tdir = g_build_filename(g_get_user_cache_dir(), "umbriel-wallpicker", "theme-thumbs", NULL);
    g_mkdir_with_parents(tdir, 0755);
    g_free(tdir);

    apply_wallpaper_media(path, thumb, is_video, sync_colors);

    g_free(thumb);
    g_free(hash);
}

gboolean umb_theme_extract_palette(const char *media_path, UmbPalette *pal){
    if(!media_path || !pal) return FALSE;
    char *hash = g_compute_checksum_for_string(G_CHECKSUM_MD5, media_path, -1);
    char *thumb = g_strdup_printf("%s/umbriel-wallpicker/theme-thumbs/v6-%s.jpg",
                                  g_get_user_cache_dir(), hash);
    char ext[16] = {0};
    gboolean vid = has_ext(media_path, VID_EXTS, ext, sizeof(ext));
    extract_palette(media_path, thumb, vid, (Palette*)pal);
    g_free(thumb);
    g_free(hash);
    return TRUE;
}

void umb_theme_sync_all_themes(const UmbPalette *pal){
    if(pal) sync_all_themes_impl((const Palette*)pal);
}

void umb_theme_get_active_palette(UmbPalette *pal){
    if(pal) get_active_palette_impl((Palette*)pal);
}

const char *umb_theme_sanitize_transition(const char *t){
    return sanitize_transition(t);
}
