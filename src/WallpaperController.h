#pragma once

#include <QMutex>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QThreadPool>
#include <QTimer>
#include <QVariantList>
#include <QWindow>

extern "C" {
#include "theme_engine.h"
}

struct WallpickerConfig {
    QString wallpaperDir;
    bool notifications = false;
    bool animatedPreview = true;
    int transitionDurationMs = 900;
    double backdropOpacity = 0.12;
    QString applyCommand; // optional custom command, supports {path}
};

struct WallpaperItem {
    QString path;
    QString uri;
    QString thumb;
    QString thumbUri;
    QString preview;
    QString previewUri;
    QString title;
    QString filename;
    QString category;
    QString kind;
    bool isVideo = false;
    QString colorBucket;
    QString accent;
    qint64 mtime = 0;

    QVariantMap toVariantMap() const;
    QJsonObject toJson() const;
    static WallpaperItem fromJson(const QJsonObject &obj);
};

class WallpaperController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList wallpapers READ wallpapers NOTIFY wallpapersChanged)
    Q_PROPERTY(int wallpaperCount READ wallpaperCount NOTIFY wallpapersChanged)
    Q_PROPERTY(QStringList categories READ categories NOTIFY categoriesChanged)
    Q_PROPERTY(bool hasCategories READ hasCategories NOTIFY hasCategoriesChanged)
    Q_PROPERTY(QVariantList colorBuckets READ colorBuckets CONSTANT)
    Q_PROPERTY(QString wallpaperDir READ wallpaperDir NOTIFY wallpaperDirChanged)
    Q_PROPERTY(bool animatedPreviewEnabled READ animatedPreviewEnabled WRITE setAnimatedPreviewEnabled NOTIFY animatedPreviewChanged)
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled NOTIFY notificationsChanged)
    Q_PROPERTY(int transitionDurationMs READ transitionDurationMs WRITE setTransitionDurationMs NOTIFY transitionDurationChanged)
    Q_PROPERTY(double backdropOpacity READ backdropOpacity WRITE setBackdropOpacity NOTIFY backdropOpacityChanged)
    Q_PROPERTY(bool pickingFolder READ pickingFolder NOTIFY pickingFolderChanged)
    Q_PROPERTY(bool syncColorsEnabled READ syncColorsEnabled WRITE setSyncColorsEnabled NOTIFY syncColorsChanged)
    Q_PROPERTY(QString transition READ transition WRITE setTransition NOTIFY transitionChanged)
    Q_PROPERTY(bool lightMode READ lightMode WRITE setLightMode NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgQuickshell READ tgQuickshell WRITE setTgQuickshell NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgWaybar READ tgWaybar WRITE setTgWaybar NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgKitty READ tgKitty WRITE setTgKitty NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgFoot READ tgFoot WRITE setTgFoot NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgGhostty READ tgGhostty WRITE setTgGhostty NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgAlacritty READ tgAlacritty WRITE setTgAlacritty NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgStarship READ tgStarship WRITE setTgStarship NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgHyprland READ tgHyprland WRITE setTgHyprland NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgNiri READ tgNiri WRITE setTgNiri NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgGtk READ tgGtk WRITE setTgGtk NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgHyprlock READ tgHyprlock WRITE setTgHyprlock NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgDunst READ tgDunst WRITE setTgDunst NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgRofi READ tgRofi WRITE setTgRofi NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgBtop READ tgBtop WRITE setTgBtop NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgCava READ tgCava WRITE setTgCava NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgYazi READ tgYazi WRITE setTgYazi NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgPywalfox READ tgPywalfox WRITE setTgPywalfox NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgNeovim READ tgNeovim WRITE setTgNeovim NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgVesktop READ tgVesktop WRITE setTgVesktop NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgAgs READ tgAgs WRITE setTgAgs NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgEww READ tgEww WRITE setTgEww NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgPolybar READ tgPolybar WRITE setTgPolybar NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgSwaync READ tgSwaync WRITE setTgSwaync NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgWezterm READ tgWezterm WRITE setTgWezterm NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgDiscordClients READ tgDiscordClients WRITE setTgDiscordClients NOTIFY themeSettingsChanged)
    Q_PROPERTY(bool tgHook READ tgHook WRITE setTgHook NOTIFY themeSettingsChanged)
    Q_PROPERTY(QString selectedCategory READ selectedCategory WRITE setSelectedCategory NOTIFY selectedCategoryChanged)
    Q_PROPERTY(QString selectedColor READ selectedColor WRITE setSelectedColor NOTIFY selectedColorChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)

public:
    explicit WallpaperController(QObject *parent = nullptr);

    const QVariantList &wallpapers() const { return m_filteredCache; }
    int wallpaperCount() const { return static_cast<int>(m_filteredItems.size()); }
    Q_INVOKABLE QVariantMap itemAt(int index) const;
    QStringList categories() const { return m_categories; }
    bool hasCategories() const { return m_categories.size() > 1; }
    QVariantList colorBuckets() const { return m_colorBuckets; }
    QString wallpaperDir() const { return m_cfg.wallpaperDir; }
    bool animatedPreviewEnabled() const { return m_cfg.animatedPreview; }
    void setAnimatedPreviewEnabled(bool v);
    bool notificationsEnabled() const { return m_cfg.notifications; }
    void setNotificationsEnabled(bool v);
    int transitionDurationMs() const { return m_cfg.transitionDurationMs; }
    void setTransitionDurationMs(int v);
    double backdropOpacity() const { return m_cfg.backdropOpacity; }
    void setBackdropOpacity(double v);
    Q_INVOKABLE QString iconGlyph(const QString &name) const;
    bool pickingFolder() const { return m_pickingFolder; }

    bool syncColorsEnabled() const { return m_syncColors; }
    void setSyncColorsEnabled(bool v);
    QString transition() const;
    void setTransition(const QString &v);
    bool lightMode() const;
    void setLightMode(bool v);

    bool tgQuickshell() const; void setTgQuickshell(bool v);
    bool tgWaybar() const; void setTgWaybar(bool v);
    bool tgKitty() const; void setTgKitty(bool v);
    bool tgFoot() const; void setTgFoot(bool v);
    bool tgGhostty() const; void setTgGhostty(bool v);
    bool tgAlacritty() const; void setTgAlacritty(bool v);
    bool tgStarship() const; void setTgStarship(bool v);
    bool tgHyprland() const; void setTgHyprland(bool v);
    bool tgNiri() const; void setTgNiri(bool v);
    bool tgGtk() const; void setTgGtk(bool v);
    bool tgHyprlock() const; void setTgHyprlock(bool v);
    bool tgDunst() const; void setTgDunst(bool v);
    bool tgRofi() const; void setTgRofi(bool v);
    bool tgBtop() const; void setTgBtop(bool v);
    bool tgCava() const; void setTgCava(bool v);
    bool tgYazi() const; void setTgYazi(bool v);
    bool tgPywalfox() const; void setTgPywalfox(bool v);
    bool tgNeovim() const; void setTgNeovim(bool v);
    bool tgVesktop() const; void setTgVesktop(bool v);
    bool tgAgs() const; void setTgAgs(bool v);
    bool tgEww() const; void setTgEww(bool v);
    bool tgPolybar() const; void setTgPolybar(bool v);
    bool tgSwaync() const; void setTgSwaync(bool v);
    bool tgWezterm() const; void setTgWezterm(bool v);
    bool tgDiscordClients() const; void setTgDiscordClients(bool v);
    bool tgHook() const; void setTgHook(bool v);

    QString selectedCategory() const { return m_selectedCategory; }
    void setSelectedCategory(const QString &val);

    QString selectedColor() const { return m_selectedColor; }
    void setSelectedColor(const QString &val);

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &val);

    int currentIndex() const { return m_currentIndex; }
    void setCurrentIndex(int val);

    void triggerInitialPreview();

    Q_INVOKABLE void requestPreview(const QString &itemPath);
    Q_INVOKABLE void applyByIndex(int idx);
    Q_INVOKABLE void selectRandom();
    Q_INVOKABLE void chooseFolder();
    Q_INVOKABLE void clearPreviewCache();
    Q_INVOKABLE void closePicker();

signals:
    void wallpapersChanged();
    void categoriesChanged();
    void hasCategoriesChanged();
    void wallpaperDirChanged();
    void animatedPreviewChanged();
    void notificationsChanged();
    void transitionDurationChanged();
    void backdropOpacityChanged();
    void pickingFolderChanged();
    void syncColorsChanged();
    void transitionChanged();
    void themeSettingsChanged();
    void selectedCategoryChanged();
    void selectedColorChanged();
    void searchQueryChanged();
    void currentIndexChanged();
    void previewReady(const QString &path, const QString &uri);
    void requestClose();

private:
    void loadConfig();
    void saveConfig() const;
    void buildIndex();
    void rebuildCategories();
    void refilter();
    void triggerCurrentPreview();

    static QString cleanCategoryName(const QString &folderName);
    static QPair<QString, QString> classifyColor(const QString &imgPath);
    static bool generateThumbnail(const QString &src, const QString &dest, bool isVideo);
    static bool generateAnimatedPreview(const QString &src, const QString &dest);
    void applyWallpaper(const WallpaperItem &item) const;

    WallpickerConfig m_cfg;
    QList<WallpaperItem> m_allItems;
    QList<WallpaperItem> m_filteredItems;
    QVariantList m_filteredCache;
    QStringList m_categories;
    QVariantList m_colorBuckets;

    QString m_selectedCategory = QStringLiteral("Todos");
    QString m_selectedColor = QStringLiteral("all");
    QString m_searchQuery;
    int m_currentIndex = 0;
    bool m_pickingFolder = false;
    bool m_syncColors = true;

    QTimer m_previewTimer;
    QThreadPool m_previewPool;
    QMutex m_previewMutex;
    QSet<QString> m_previewInflight;
};
