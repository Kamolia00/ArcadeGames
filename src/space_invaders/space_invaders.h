#ifndef SPACE_INVADERS_H
#define SPACE_INVADERS_H

#include "raylib.h"
#include <map>
#include <string>
#include <vector>

namespace si
{
    // Palette taken from the reference Space Invaders project (dark grey
    // background, yellow HUD/shields, blue/orange-red enemies) plus the
    // ArcadeGames menu palette used by the setup / post-game screens.
    static const Color bgGrey = {29, 29, 27, 255};
    static const Color yellow = {243, 216, 63, 255};
    static const Color alienBlue = {117, 122, 176, 255};
    static const Color orangeRed = {226, 70, 32, 255};
    static const Color cyan = {21, 204, 209, 255};
    static const Color uiBackground = {20, 20, 40, 255};
    static const Color uiPanel = {0, 0, 139, 255};
    static const Color uiAccent = {50, 150, 200, 255};

    constexpr int WINDOW_W = 1280;
    constexpr int WINDOW_H = 720;

    // Central playfield occupies x = 280..1000 in the 1280x720 window.
    // All in-game entities use playfield-local coordinates.
    constexpr int FIELD_X = 280;
    constexpr int FIELD_W = 720;
    constexpr int BORDER_TOP = 10;
    constexpr int BORDER_SIZE = 700;
    constexpr int BOTTOM_BAR_Y = 650;
    constexpr int MAX_LEVEL = 5;
    constexpr float POWERUP_DURATION = 12.0f;

    enum class LevelOutcome
    {
        GameOver,
        LevelComplete,
        ExitToMenu
    };

    enum class PowerUpType
    {
        DoubleDamage = 0,
        DoubleShot = 1,
        SpeedBoost = 2,
        ExtraLife = 3,
        Shield = 4,
        Revive = 5,
        TimedCount = 3,
        Count = 6
    };

    // Shared retro font + ship drawing helpers (implemented in game.cpp).
    Font &GetRetroFont();
    bool HasRetroFont();
    void UnloadRetroFont();
    void DrawRetro(const char *text, float x, float y, float size, Color color, float spacing = 2.0f);
    Vector2 MeasureRetro(const char *text, float size, float spacing = 2.0f);
    void DrawShip(float x, float y, float unit, Color color);

    const char *PowerUpName(PowerUpType type);
    const char *PowerUpShort(PowerUpType type);
    const char *PowerUpDescription(PowerUpType type);
    Color PowerUpColor(PowerUpType type);

    struct LevelConfig
    {
        int level;
        const char *name;
        int shields;
        int rows;
        int cols;
        float alienSpeed;
        float alienDrop;
        float alienFireInterval;
        float enemyLaserSpeed;
        int dropPercent;
        float mysteryMin;
        float mysteryMax;
        bool armored;
        bool bossLevel;
    };

    const LevelConfig &GetLevelConfig(int level);

    class Game
    {
    public:
        // `coop` adds a second ship. Both ships share the score but keep their
        // own lives, power-up timers and shields.
        Game(const std::string &playerName, Color shipColor,
             bool coop = false,
             const std::string &player2Name = "",
             Color player2Color = BLUE);
        ~Game();

        // Runs one level. `score` is cumulative across the campaign and is
        // updated in place. `startingHighScore` is used for the HUD only.
        // `freshStart` revives every pilot (used when restarting after a game over).
        // `hiddenLoop` > 0 selects the hidden loop number: each loop replays the
        // same 5 levels faster, and `preserveLives` carries each pilot's lives
        // across hidden levels without resetting them.
        LevelOutcome runLevel(int level, int &score, int startingHighScore, int startingLives = 3,
                              bool freshStart = false, int hiddenLoop = 0,
                              bool preserveLives = false);
        int LivesLeft() const;
        float HiddenSpeedMultiplier() const;

    private:
        static const int MAX_PLAYERS = 2;

        struct Ship
        {
            std::string name;
            Color color;
            float x;
            float y;
            float fireCooldown;
            float invulnTimer;
            float shieldTimer;
            float powerTimers[3];
            int lives;
            bool active;
            int ammo;
            float reloadTimer; // >0 while reloading
            bool reloading;
        };

        struct Alien
        {
            int type;
            int col;
            int row;
            Vector2 position;
            int hp;
            int maxHp;
            bool alive;
            float hitFlash;
        };

        struct Laser
        {
            Vector2 pos; // centre
            Vector2 vel;
            int damage;
            int owner; // 0/1 = player ship, -1 = enemy
            bool fromPlayer;
            bool active;
        };

        struct Obstacle
        {
            Vector2 position;
            std::vector<Vector2> blocks;
        };

        struct PowerUp
        {
            Vector2 pos; // top-left of 38x38 capsule
            PowerUpType type;
            bool active;
            float phase;
        };

        struct Particle
        {
            Vector2 pos;
            Vector2 vel;
            Color color;
            float size;
            float life;
            float maxLife;
        };

        struct FloatingText
        {
            Vector2 pos;
            std::string text;
            Color color;
            float life;
            float maxLife;
        };

        struct Minion
        {
            Vector2 pos;
            int hp;
            int maxHp;
            float dir;
            float speed;
            float fireTimer;
            float hitFlash;
            float baseY;
            float wobble;
            bool alive;
        };

        Ship ships[MAX_PLAYERS];
        int playerCount;
        bool coop;

        // Loaded assets.
        Texture2D alienTex[3];
        Texture2D mysteryTex;
        bool texturesLoaded;
        Sound shootSound;
        Sound explosionSound;
        Sound powerupSound;
        Sound clearSound;
        bool soundsLoaded[4];

        // Level state.
        int currentLevel;
        int hiddenLoop; // 0 = normal campaign, 1+ = hidden 5-level loop number
        const LevelConfig *cfg;
        int score;
        int highScore;
        bool shieldDropTriggered;

        std::vector<Alien> aliens;
        std::vector<Laser> playerLasers;
        std::vector<Laser> enemyLasers;
        std::vector<Obstacle> obstacles;
        std::vector<PowerUp> powerups;
        std::vector<Particle> particles;
        std::vector<FloatingText> floatingTexts;
        std::vector<Minion> minions;

        int alienDirection;
        int initialAlienCount;
        float alienFireTimer;
        float elapsedTime;

        // Mystery ship.
        Vector2 mysteryPos;
        float mysterySpeed;
        float mysteryTimer;
        bool mysteryAlive;

        // Boss state.
        bool bossActive;
        Vector2 bossPos;
        int bossHp;
        int bossMaxHp;
        float bossDir;
        float bossFireTimer;
        float bossSpawnTimer;
        float bossHitFlash;
        float bossBob;
        int bossPhase;

        // Round flow.
        float introTimer;
        int endPhase; // 0 = playing, 1 = level cleared, 2 = game over
        float endTimer;
        float hitFlashScreen;
        bool paused;
        bool autoFire[MAX_PLAYERS];
        float reviveSpawnTimer;
        int combo;
        float comboTimer;

        void LoadAssets();
        void UnloadAssets();
        void PlaySfx(int index, float volume = 1.0f);

        void ResetLevel(int level, int &scoreRef, int startingHigh, int startingLives,
                        bool freshStart, int loop, bool preserveLives);
        void Update(float dt);
        void UpdatePlayer(float dt);
        void UpdateAliens(float dt);
        void UpdateBoss(float dt);
        void SpawnBossMinion(int phase);
        void UpdateMinions(float dt);
        void UpdateEnemyShooting(float dt);
        void UpdateMystery(float dt);
        void UpdateLasers(float dt);
        void UpdatePowerUps(float dt);
        void UpdateParticles(float dt);
        void CheckCollisions();

        void FirePlayerLaser(int index);
        void MoveAliensDown(float dy);
        void KillAlien(size_t index);
        void DamageAlien(size_t index, int damage);
        void DamageBoss(int damage);
        void DamageMinion(size_t index, int damage);
        void HitPlayer(int index);
        void SpawnEnemyLaser(Vector2 pos, Vector2 vel);
        void SpawnPowerUp(Vector2 center, int forcedType = -1);
        void SpawnReviveDrop();
        void SpawnExplosion(Vector2 center, Color color, int count, float speed = 190.0f);
        void TriggerLevelClear();
        void TriggerGameOver();
        void AddFloatingText(Vector2 pos, const char *text, Color color);

        Rectangle AlienRect(const Alien &a) const;
        Rectangle BossRect() const;
        Rectangle MinionRect(const Minion &m) const;
        Rectangle PowerUpRect(const PowerUp &p) const;
        int AlienWidth(int type) const;
        int AlienHeight(int type) const;
        int BossPhaseForHp() const;
        float CurrentAlienSpeed() const;
        float SpeedScale() const;
        float EffectiveAlienSpeed() const;
        float EffectiveAlienDrop() const;
        int ScoreMultiplier() const;
        int ActiveShipCount() const;
        int PickTargetShip() const;
        int FindFallenTeammate(int catcherIndex) const;
        bool AnyShipOnLastLife() const;
        bool AnyShipWithoutShield() const;
        bool IsKamolia(int index) const;
        bool BunkerShieldsDown() const;

        void Draw();
        void DrawPlayfieldFrame();
        void DrawWorld();
        void DrawLeftPanel();
        void DrawRightPanel();
        void DrawPauseOverlay();
        void DrawIntroOverlay();
        void DrawEndOverlay();
    };
} // namespace si

void playSpaceInvaders();

#endif
