#include "space_invaders/space_invaders.h"
#include "mobile_context.h"
#include "ui/button_helpers.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;

namespace si
{
    namespace
    {
        const int SHIP_W = 44;
        const int SHIP_H = 28;
        const float SHIP_Y = 584.0f;
        const int PLAY_LEFT = 25;
        const int PLAY_RIGHT = FIELD_W - 25;
        const float PLAYER_SPEED = 430.0f;
        const float SPEED_BOOST_MULT = 1.65f;
        const float FIRE_COOLDOWN = 0.32f;
        const float PLAYER_LASER_SPEED = 520.0f;
        const int MAX_AMMO = 30;
        const float RELOAD_TIME = 1.5f;
        const int OBSTACLE_Y = 462;
        const int BOSS_MAX_HP = 60;
        const int BOSS_MINION_CAP = 5;
        const float POWERUP_FALL_SPEED = 150.0f;
        const int POWERUP_SIZE = 38;
        const float REVIVE_DROP_INTERVAL = 5.0f;

        const Rectangle BACK_BTN = {20, 20, 110, 40};
        const Rectangle PAUSE_BTN = {140, 20, 130, 40};

        // 3x3 block shield shape from the reference Space Invaders project.
        const int OBSTACLE_PATTERN[13][23] = {
            {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
            {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
            {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
            {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1}};

        const LevelConfig LEVELS[MAX_LEVEL] = {
            // level, name, shields, rows, cols, speed, drop, fireInterval, laserSpeed, drop%, mysteryMin, mysteryMax, armored, boss
            // The first two levels are warm-ups: the formation holds position
            // (speed 0), and only starts marching from level 3 onwards. In hidden
            // loops the same 5 levels replay faster and those warm-up formations
            // also start moving.
            {1, "PATROL DUTY", 3, 5, 11, 0.0f, 0.0f, 1.05f, 220.0f, 16, 11.0f, 19.0f, false, false},
            {2, "TWO SHIELDS", 2, 5, 11, 0.0f, 0.0f, 0.95f, 230.0f, 18, 10.0f, 17.0f, false, false},
            {3, "LAST SHIELD", 1, 5, 11, 42.0f, 8.0f, 1.05f, 235.0f, 18, 10.0f, 17.0f, true, false},
            {4, "NO SHIELDS", 0, 6, 11, 50.0f, 10.0f, 0.95f, 250.0f, 20, 9.0f, 16.0f, true, false},
            {5, "BOSS LEVEL", 2, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 25, 9.0f, 15.0f, true, true}};

        // 11x7 ship silhouette (the reference spaceship sprite downsampled to
        // its 4x4 pixel units). Drawn in white and tinted with the chosen
        // ship colour so every menu colour works cleanly.
        const int SHIP_PATTERN[7][11] = {
            {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};

        Font gRetroFont = {};
        int gRetroFontState = 0; // 0 = not tried, 1 = failed, 2 = loaded

        void UpdateGameMusic()
        {
            if (!IsMusicValid(bgm))
                return;
            UpdateMusicStream(bgm);
            if (mutedBGm)
                PauseMusicStream(bgm);
            else
                ResumeMusicStream(bgm);
        }

        int ClampInt(int value, int lo, int hi)
        {
            return value < lo ? lo : (value > hi ? hi : value);
        }
    } // namespace

    Font &GetRetroFont()
    {
        if (gRetroFontState == 0)
        {
            gRetroFont = LoadFontEx("assets/space_invaders/monogram.ttf", 64, 0, 0);
            if (IsFontValid(gRetroFont))
            {
                SetTextureFilter(gRetroFont.texture, TEXTURE_FILTER_POINT);
                gRetroFontState = 2;
            }
            else
            {
                gRetroFontState = 1;
            }
        }
        return gRetroFont;
    }

    bool HasRetroFont()
    {
        GetRetroFont();
        return gRetroFontState == 2;
    }

    void UnloadRetroFont()
    {
        if (gRetroFontState == 2 && IsFontValid(gRetroFont))
            UnloadFont(gRetroFont);
        gRetroFont = {};
        gRetroFontState = 0;
    }

    void DrawRetro(const char *text, float x, float y, float size, Color color, float spacing)
    {
        if (HasRetroFont())
            DrawTextEx(gRetroFont, text, {x, y}, size, spacing, color);
        else
            DrawText(text, (int)x, (int)y, (int)size, color);
    }

    Vector2 MeasureRetro(const char *text, float size, float spacing)
    {
        if (HasRetroFont())
            return MeasureTextEx(gRetroFont, text, size, spacing);
        return {(float)MeasureText(text, (int)size), size};
    }

    void DrawShip(float x, float y, float unit, Color color)
    {
        for (int row = 0; row < 7; row++)
        {
            for (int col = 0; col < 11; col++)
            {
                if (SHIP_PATTERN[row][col])
                {
                    DrawRectangle((int)(x + col * unit), (int)(y + row * unit),
                                  (int)ceilf(unit), (int)ceilf(unit), color);
                }
            }
        }
    }

    const char *PowerUpName(PowerUpType type)
    {
        switch (type)
        {
        case PowerUpType::DoubleDamage:
            return "2X DAMAGE";
        case PowerUpType::DoubleShot:
            return "DOUBLE SHOT";
        case PowerUpType::SpeedBoost:
            return "SPEED BOOST";
        case PowerUpType::ExtraLife:
            return "EXTRA LIFE";
        case PowerUpType::Shield:
            return "SHIELD";
        case PowerUpType::Revive:
            return "REVIVE";
        default:
            return "";
        }
    }

    const char *PowerUpShort(PowerUpType type)
    {
        switch (type)
        {
        case PowerUpType::DoubleDamage:
            return "2X";
        case PowerUpType::DoubleShot:
            return "2B";
        case PowerUpType::SpeedBoost:
            return ">>";
        case PowerUpType::ExtraLife:
            return "1UP";
        case PowerUpType::Shield:
            return "SH";
        case PowerUpType::Revive:
            return "REV";
        default:
            return "";
        }
    }

    const char *PowerUpDescription(PowerUpType type)
    {
        switch (type)
        {
        case PowerUpType::DoubleDamage:
            return "Double laser damage";
        case PowerUpType::DoubleShot:
            return "Fire two lasers";
        case PowerUpType::SpeedBoost:
            return "Move ship faster";
        case PowerUpType::ExtraLife:
            return "At 1 life: +1 ship";
        case PowerUpType::Shield:
            return "Temporary force field";
        case PowerUpType::Revive:
            return "Revive a fallen teammate";
        default:
            return "";
        }
    }

    Color PowerUpColor(PowerUpType type)
    {
        switch (type)
        {
        case PowerUpType::DoubleDamage:
            return orangeRed;
        case PowerUpType::DoubleShot:
            return alienBlue;
        case PowerUpType::SpeedBoost:
            return cyan;
        case PowerUpType::ExtraLife:
            return GREEN;
        case PowerUpType::Shield:
            return SKYBLUE;
        case PowerUpType::Revive:
            return GREEN;
        default:
            return yellow;
        }
    }

    const LevelConfig &GetLevelConfig(int level)
    {
        return LEVELS[ClampInt(level - 1, 0, MAX_LEVEL - 1)];
    }

    Game::Game(const std::string &playerName, Color shipColor, bool coop,
               const std::string &player2Name, Color player2Color)
        : playerCount(coop ? 2 : 1), coop(coop), texturesLoaded(false), currentLevel(1), hiddenLoop(0), cfg(&LEVELS[0]),
          score(0), highScore(0), shieldDropTriggered(false),
          alienDirection(1), initialAlienCount(0), alienFireTimer(1.0f), elapsedTime(0), mysterySpeed(0),
          mysteryTimer(0), mysteryAlive(false), bossActive(false), bossHp(0), bossMaxHp(BOSS_MAX_HP), bossDir(1),
          bossFireTimer(1.5f), bossSpawnTimer(0.0f), bossHitFlash(0), bossBob(0), bossPhase(0), introTimer(0), endPhase(0),
          endTimer(0), hitFlashScreen(0), paused(false), reviveSpawnTimer(REVIVE_DROP_INTERVAL), combo(0), comboTimer(0.0f)
    {
        for (int i = 0; i < MAX_PLAYERS; i++)
        {
            autoFire[i] = false;
            Ship &s = ships[i];
            if (i == 0)
            {
                s.name = playerName;
                s.color = shipColor;
            }
            else
            {
                s.name = player2Name.empty() ? "PLAYER 2" : player2Name;
                s.color = player2Color;
            }
            s.x = 0.0f;
            s.y = SHIP_Y;
            s.fireCooldown = 0.0f;
            s.invulnTimer = 0.0f;
            s.shieldTimer = 0.0f;
            for (int j = 0; j < 3; j++)
                s.powerTimers[j] = 0.0f;
            s.lives = 3;
            s.active = i < playerCount;
            s.ammo = MAX_AMMO;
            s.reloadTimer = 0.0f;
            s.reloading = false;
        }
        for (int i = 0; i < 4; i++)
            soundsLoaded[i] = false;
        for (int i = 0; i < 3; i++)
            alienTex[i] = {};
        mysteryTex = {};
        shootSound = {};
        explosionSound = {};
        powerupSound = {};
        clearSound = {};
        mysteryPos = {0, 0};
        bossPos = {0, 0};

        LoadAssets();
    }

    Game::~Game()
    {
        UnloadAssets();
    }

    void Game::LoadAssets()
    {
        alienTex[0] = LoadTexture("assets/space_invaders/alien_1.png");
        alienTex[1] = LoadTexture("assets/space_invaders/alien_2.png");
        alienTex[2] = LoadTexture("assets/space_invaders/alien_3.png");
        mysteryTex = LoadTexture("assets/space_invaders/mystery.png");
        texturesLoaded = alienTex[0].id != 0 && alienTex[1].id != 0 &&
                         alienTex[2].id != 0 && mysteryTex.id != 0;

        if (IsAudioDeviceReady())
        {
            shootSound = LoadSound("assets/sounds/space_laser.ogg");
            explosionSound = LoadSound("assets/sounds/space_explosion.ogg");
            powerupSound = LoadSound("assets/sounds/eat.ogg");
            clearSound = LoadSound("assets/sounds/tetris_clear.mp3");
            soundsLoaded[0] = IsSoundValid(shootSound);
            soundsLoaded[1] = IsSoundValid(explosionSound);
            soundsLoaded[2] = IsSoundValid(powerupSound);
            soundsLoaded[3] = IsSoundValid(clearSound);
        }
    }

    void Game::UnloadAssets()
    {
        if (texturesLoaded)
        {
            for (int i = 0; i < 3; i++)
                UnloadTexture(alienTex[i]);
            UnloadTexture(mysteryTex);
        }
        if (soundsLoaded[0])
            UnloadSound(shootSound);
        if (soundsLoaded[1])
            UnloadSound(explosionSound);
        if (soundsLoaded[2])
            UnloadSound(powerupSound);
        if (soundsLoaded[3])
            UnloadSound(clearSound);
    }

    void Game::PlaySfx(int index, float volume)
    {
        if (mutedBGm || index < 0 || index >= 4 || !soundsLoaded[index])
            return;
        switch (index)
        {
        case 0:
            SetSoundVolume(shootSound, volume);
            PlaySound(shootSound);
            break;
        case 1:
            SetSoundVolume(explosionSound, volume);
            PlaySound(explosionSound);
            break;
        case 2:
            SetSoundVolume(powerupSound, volume);
            PlaySound(powerupSound);
            break;
        case 3:
            SetSoundVolume(clearSound, volume);
            PlaySound(clearSound);
            break;
        }
    }

    int Game::AlienWidth(int type) const
    {
        int idx = ClampInt(type - 1, 0, 2);
        if (alienTex[idx].id != 0 && alienTex[idx].width > 0)
            return alienTex[idx].width;
        static const int fallback[3] = {38, 44, 41};
        return fallback[idx];
    }

    int Game::AlienHeight(int type) const
    {
        int idx = ClampInt(type - 1, 0, 2);
        if (alienTex[idx].id != 0 && alienTex[idx].height > 0)
            return alienTex[idx].height;
        static const int fallback[3] = {34, 34, 40};
        return fallback[idx];
    }

    Rectangle Game::AlienRect(const Alien &a) const
    {
        return {a.position.x, a.position.y, (float)AlienWidth(a.type), (float)AlienHeight(a.type)};
    }

    Rectangle Game::BossRect() const
    {
        return {bossPos.x, bossPos.y, AlienWidth(3) * 2.5f, AlienHeight(3) * 2.5f};
    }

    Rectangle Game::MinionRect(const Minion &m) const
    {
        return {m.pos.x, m.pos.y, (float)AlienWidth(1), (float)AlienHeight(1)};
    }

    Rectangle Game::PowerUpRect(const PowerUp &p) const
    {
        return {p.pos.x, p.pos.y, (float)POWERUP_SIZE, (float)POWERUP_SIZE};
    }

    int Game::BossPhaseForHp() const
    {
        if (bossHp <= bossMaxHp / 3)
            return 2;
        if (bossHp <= (bossMaxHp * 2) / 3)
            return 1;
        return 0;
    }

    float Game::SpeedScale() const
    {
        if (hiddenLoop <= 0)
            return 1.0f;
        // Hidden loop 1 = 1.25x, loop 2 = 1.50x, ... capped at 4x so the
        // game keeps getting faster without becoming impossible to render.
        return std::min(4.0f, 1.0f + 0.25f * (float)hiddenLoop);
    }

    float Game::HiddenSpeedMultiplier() const
    {
        return SpeedScale();
    }

    float Game::EffectiveAlienSpeed() const
    {
        float base = cfg->alienSpeed;
        // The normal warm-up levels 1-2 stay still; hidden loops make them
        // march too so every hidden level is faster.
        if (base <= 0.0f && hiddenLoop > 0)
            base = 28.0f;
        return base * SpeedScale();
    }

    float Game::EffectiveAlienDrop() const
    {
        float drop = cfg->alienDrop;
        if (drop <= 0.0f && hiddenLoop > 0)
            drop = 6.0f;
        return drop * SpeedScale();
    }

    float Game::CurrentAlienSpeed() const
    {
        float base = EffectiveAlienSpeed();
        if (initialAlienCount <= 0)
            return base;
        int alive = 0;
        for (const auto &a : aliens)
            if (a.alive)
                alive++;
        float cleared = 1.0f - (float)alive / (float)initialAlienCount;
        return base * (1.0f + 1.2f * cleared);
    }

    int Game::LivesLeft() const
    {
        int best = 0;
        for (int i = 0; i < playerCount; i++)
            best = std::max(best, ships[i].lives);
        return best;
    }

    int Game::ActiveShipCount() const
    {
        int count = 0;
        for (int i = 0; i < playerCount; i++)
            if (ships[i].active && ships[i].lives > 0)
                count++;
        return count;
    }

    int Game::PickTargetShip() const
    {
        int active[MAX_PLAYERS];
        int count = 0;
        for (int i = 0; i < playerCount; i++)
            if (ships[i].active && ships[i].lives > 0)
                active[count++] = i;
        if (count == 0)
            return -1;
        return active[GetRandomValue(0, count - 1)];
    }

    int Game::FindFallenTeammate(int catcherIndex) const
    {
        if (!coop)
            return -1;
        for (int i = 0; i < playerCount; i++)
            if (i != catcherIndex && !ships[i].active && ships[i].lives <= 0)
                return i;
        return -1;
    }

    bool Game::AnyShipOnLastLife() const
    {
        for (int i = 0; i < playerCount; i++)
            if (ships[i].active && ships[i].lives > 0 && ships[i].lives <= 1)
                return true;
        return false;
    }

    bool Game::AnyShipWithoutShield() const
    {
        for (int i = 0; i < playerCount; i++)
            if (ships[i].active && ships[i].lives > 0 && ships[i].shieldTimer <= 0.0f)
                return true;
        return false;
    }

    // Case-insensitive check for the special "kamolia" player.
    bool Game::IsKamolia(int index) const
    {
        if (index < 0 || index >= playerCount)
            return false;
        std::string lower = ships[index].name;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c)
                       { return (char)std::tolower(c); });
        return lower == "kamolia";
    }

    // Same easter egg as Snake: a player named "kamolia" scores x50.
    int Game::ScoreMultiplier() const
    {
        for (int i = 0; i < playerCount; i++)
            if (IsKamolia(i))
                return 50;
        return 1;
    }

    bool Game::BunkerShieldsDown() const
    {
        for (const auto &obstacle : obstacles)
            if (!obstacle.blocks.empty())
                return false;
        return true;
    }

    void Game::ResetLevel(int level, int &scoreRef, int startingHigh, int startingLives,
                          bool freshStart, int loop, bool preserveLives)
    {
        currentLevel = level;
        hiddenLoop = loop;
        cfg = &GetLevelConfig(level);
        score = scoreRef;
        highScore = std::max(startingHigh, score);
        shieldDropTriggered = false;

        // Co-op: a fallen pilot stays out across rounds. Only catching a REV
        // capsule (or starting a fresh run after game over) brings them back.
        bool anyAlive = false;
        for (int i = 0; i < playerCount; i++)
            if (!coop || freshStart || (ships[i].active && ships[i].lives > 0))
                anyAlive = true;

        bool hasFallen = false;
        for (int i = 0; i < MAX_PLAYERS; i++)
        {
            Ship &s = ships[i];
            bool keepFallen = (i < playerCount) && coop && !freshStart && anyAlive &&
                              !(s.active && s.lives > 0);
            s.active = (i < playerCount) && !keepFallen;
            int carriedLives = preserveLives && !freshStart ? s.lives : startingLives;
            s.lives = keepFallen ? 0 : std::max(1, carriedLives);
            if (keepFallen)
                hasFallen = true;
            if (playerCount == 1)
                s.x = (FIELD_W - SHIP_W) / 2.0f;
            else
                s.x = (i == 0) ? (FIELD_W / 2.0f - SHIP_W - 14.0f) : (FIELD_W / 2.0f + 14.0f);
            s.y = SHIP_Y;
            s.fireCooldown = 0.0f;
            s.invulnTimer = 0.0f;
            s.shieldTimer = 0.0f;
            for (int j = 0; j < 3; j++)
                s.powerTimers[j] = 0.0f;
            s.ammo = MAX_AMMO;
            s.reloadTimer = 0.0f;
            s.reloading = false;
        }
        if (freshStart || currentLevel < 3)
        {
            combo = 0;
            comboTimer = 0.0f;
        }
        reviveSpawnTimer = hasFallen ? 2.0f : REVIVE_DROP_INTERVAL;

        aliens.clear();
        playerLasers.clear();
        enemyLasers.clear();
        obstacles.clear();
        powerups.clear();
        particles.clear();
        floatingTexts.clear();
        minions.clear();

        alienDirection = 1;
        initialAlienCount = 0;
        alienFireTimer = 1.0f;
        elapsedTime = 0.0f;

        mysteryPos = {0, 0};
        mysterySpeed = 0.0f;
        mysteryAlive = false;
        mysteryTimer = cfg->mysteryMin * 0.55f;

        bossActive = false;
        bossPos = {0, 0};
        bossHp = 0;
        bossMaxHp = BOSS_MAX_HP;
        bossDir = 1.0f;
        bossFireTimer = 1.4f / SpeedScale();
        bossSpawnTimer = 6.5f / SpeedScale();
        bossHitFlash = 0.0f;
        bossBob = 0.0f;
        bossPhase = 0;

        introTimer = 1.2f;
        endPhase = 0;
        endTimer = 0.0f;
        hitFlashScreen = 0.0f;
        paused = false;

        // Shields: level 1 = 3, level 2 = 2, level 3 = 1, level 4 = 0,
        // boss level = 2.
        int shieldCount = cfg->shields;
        if (shieldCount > 0)
        {
            const float block = 3.0f;
            const float obstacleW = 23 * block;
            float gap = (FIELD_W - shieldCount * obstacleW) / (shieldCount + 1);
            for (int i = 0; i < shieldCount; i++)
            {
                Obstacle obstacle;
                obstacle.position = {gap + i * (obstacleW + gap), (float)OBSTACLE_Y};
                for (int row = 0; row < 13; row++)
                {
                    for (int col = 0; col < 23; col++)
                    {
                        if (OBSTACLE_PATTERN[row][col])
                        {
                            obstacle.blocks.push_back({obstacle.position.x + col * block,
                                                       obstacle.position.y + row * block});
                        }
                    }
                }
                obstacles.push_back(obstacle);
            }
        }

        if (cfg->bossLevel)
        {
            bossActive = true;
            bossHp = bossMaxHp;
            Vector2 size = {AlienWidth(3) * 2.5f, AlienHeight(3) * 2.5f};
            bossPos = {(FIELD_W - size.x) / 2.0f, 112.0f};
        }
        else
        {
            int rows = cfg->rows;
            int cols = cfg->cols;
            const float spacingX = 54.0f;
            float span = (cols - 1) * spacingX + 44.0f;
            float startX = (FIELD_W - span) / 2.0f;
            float startY = rows >= 6 ? 94.0f : 102.0f;
            // Levels 1 and 2 are stationary, so bring their formation a bit
            // further down the playfield instead of leaving a large gap.
            if (currentLevel <= 2)
                startY += 34.0f;
            float spacingY = rows >= 6 ? 47.0f : 50.0f;

            for (int row = 0; row < rows; row++)
            {
                for (int col = 0; col < cols; col++)
                {
                    int type = (row == 0) ? 3 : (row <= rows / 2 ? 2 : 1);
                    Alien alien;
                    alien.type = type;
                    alien.col = col;
                    alien.row = row;
                    alien.position = {startX + col * spacingX, startY + row * spacingY};
                    alien.hp = (cfg->armored && (type == 2 || type == 3)) ? 2 : 1;
                    alien.maxHp = alien.hp;
                    alien.alive = true;
                    alien.hitFlash = 0.0f;
                    aliens.push_back(alien);
                }
            }
            initialAlienCount = (int)aliens.size();
        }
    }

    LevelOutcome Game::runLevel(int level, int &scoreRef, int startingHighScore, int startingLives,
                                bool freshStart, int hiddenLoop, bool preserveLives)
    {
        ResetLevel(level, scoreRef, startingHighScore, startingLives, freshStart, hiddenLoop, preserveLives);
        LevelOutcome outcome = LevelOutcome::ExitToMenu;

        while (!WindowShouldClose())
        {
            UpdateGameMusic();

            bool togglePause = IsKeyPressed(KEY_P);
            if (IsKeyPressed(KEY_F))
                autoFire[0] = !autoFire[0];
            if (coop && IsKeyPressed(KEY_L))
                autoFire[1] = !autoFire[1];
            if (IsKeyPressed(KEY_ESCAPE))
            {
                outcome = LevelOutcome::ExitToMenu;
                break;
            }

            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
            {
                Vector2 mouse = GetMousePosition();
                if (CheckCollisionPointRec(mouse, mute_btn))
                    ToggleMute();
                if (CheckCollisionPointRec(mouse, BACK_BTN))
                {
                    outcome = LevelOutcome::ExitToMenu;
                    break;
                }
                if (CheckCollisionPointRec(mouse, PAUSE_BTN) && endPhase == 0)
                    togglePause = !togglePause;
            }

            if (togglePause && endPhase == 0)
                paused = !paused;

            float dt = GetFrameTime();
            if (dt > 0.05f)
                dt = 0.05f;

            if (!paused)
            {
                if (introTimer > 0.0f)
                    introTimer -= dt;
                else
                    Update(dt);
            }

            if (endPhase != 0 && endTimer <= 0.0f)
            {
                outcome = (endPhase == 1) ? LevelOutcome::LevelComplete : LevelOutcome::GameOver;
                break;
            }

            BeginDrawing();
            Draw();
            EndDrawing();
        }

        if (WindowShouldClose())
            outcome = LevelOutcome::ExitToMenu;

        scoreRef = score;
        return outcome;
    }

    void Game::Update(float dt)
    {
        elapsedTime += dt;
        if (hitFlashScreen > 0.0f)
            hitFlashScreen -= dt;
        if (comboTimer > 0.0f)
        {
            comboTimer -= dt;
            if (comboTimer <= 0.0f)
            {
                comboTimer = 0.0f;
                combo = 0;
            }
        }

        if (endPhase != 0)
        {
            endTimer -= dt;
            UpdateParticles(dt);
            return;
        }

        for (int p = 0; p < playerCount; p++)
        {
            Ship &s = ships[p];
            if (!s.active)
                continue;
            for (int i = 0; i < (int)PowerUpType::TimedCount; i++)
            {
                if (s.powerTimers[i] > 0.0f)
                {
                    s.powerTimers[i] -= dt;
                    if (s.powerTimers[i] < 0.0f)
                        s.powerTimers[i] = 0.0f;
                }
            }
            if (s.shieldTimer > 0.0f)
            {
                s.shieldTimer -= dt;
                if (s.shieldTimer < 0.0f)
                    s.shieldTimer = 0.0f;
            }
        }

        // Levels 4 and 5: once the bunker shields are down, send a guaranteed
        // Shield capsule so the player can earn a temporary force field.
        if (currentLevel >= 4 && !shieldDropTriggered && BunkerShieldsDown())
        {
            shieldDropTriggered = true;
            SpawnPowerUp({FIELD_W / 2.0f, 104.0f}, (int)PowerUpType::Shield);
            AddFloatingText({FIELD_W / 2.0f, 178.0f}, "SHIELD INCOMING!", SKYBLUE);
        }

        // Co-op: keep dropping REV capsules while a teammate is out so the
        // survivor gets repeated chances to bring them back.
        if (coop)
        {
            bool fallen = false;
            for (int i = 0; i < playerCount; i++)
                if (!ships[i].active && ships[i].lives <= 0)
                    fallen = true;

            if (fallen && ActiveShipCount() > 0)
            {
                reviveSpawnTimer -= dt;
                if (reviveSpawnTimer <= 0.0f)
                {
                    bool reviveOnScreen = false;
                    for (const auto &p : powerups)
                    {
                        if (p.active && p.type == PowerUpType::Revive)
                        {
                            reviveOnScreen = true;
                            break;
                        }
                    }
                    if (!reviveOnScreen)
                    {
                        SpawnReviveDrop();
                        reviveSpawnTimer = REVIVE_DROP_INTERVAL;
                    }
                }
            }
            else
            {
                reviveSpawnTimer = REVIVE_DROP_INTERVAL;
            }
        }

        UpdatePlayer(dt);
        UpdatePowerUps(dt);
        if (endPhase != 0)
            return;

        UpdateAliens(dt);
        if (endPhase != 0)
            return;

        UpdateBoss(dt);
        UpdateMinions(dt);
        UpdateEnemyShooting(dt);
        UpdateMystery(dt);

        UpdateLasers(dt);
        CheckCollisions();
        if (endPhase != 0)
            return;

        UpdateParticles(dt);

        if (cfg->bossLevel)
        {
            if (!bossActive)
                TriggerLevelClear();
        }
        else
        {
            bool anyAlive = false;
            for (const auto &a : aliens)
            {
                if (a.alive)
                {
                    anyAlive = true;
                    break;
                }
            }
            if (!anyAlive)
                TriggerLevelClear();
        }
    }

    void Game::UpdatePlayer(float dt)
    {
        for (int p = 0; p < playerCount; p++)
        {
            Ship &s = ships[p];
            if (!s.active)
                continue;

            bool left = false, right = false, fire = false;
            if (playerCount == 1)
            {
                left = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A);
                right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
                fire = IsKeyDown(KEY_W) || IsKeyDown(KEY_SPACE);
            }
            else if (p == 0)
            {
                // Co-op Player 1: A / D move, W shoots.
                left = IsKeyDown(KEY_A);
                right = IsKeyDown(KEY_D);
                fire = IsKeyDown(KEY_W);
            }
            else
            {
                // Co-op Player 2: Left / Right move, Up or Enter shoots.
                left = IsKeyDown(KEY_LEFT);
                right = IsKeyDown(KEY_RIGHT);
                fire = IsKeyDown(KEY_UP) || IsKeyDown(KEY_ENTER);
            }

            float speed = PLAYER_SPEED * (s.powerTimers[(int)PowerUpType::SpeedBoost] > 0.0f ? SPEED_BOOST_MULT : 1.0f);
            if (left && !right)
                s.x -= speed * dt;
            if (right && !left)
                s.x += speed * dt;
            s.x = std::max((float)PLAY_LEFT, std::min((float)(PLAY_RIGHT - SHIP_W), s.x));

            if (s.invulnTimer > 0.0f)
                s.invulnTimer -= dt;
            // Reload (Speed Boost makes reload faster).
            float reloadMult = (s.powerTimers[(int)PowerUpType::SpeedBoost] > 0.0f) ? SPEED_BOOST_MULT : 1.0f;
            bool manualReload = (p == 0) ? IsKeyPressed(KEY_R) : IsKeyPressed(KEY_RIGHT_SHIFT);
            if (manualReload && !s.reloading && s.ammo < MAX_AMMO)
            {
                s.reloading = true;
                s.reloadTimer = RELOAD_TIME;
            }
            if (s.reloading)
            {
                s.reloadTimer -= dt * reloadMult;
                if (s.reloadTimer <= 0.0f)
                {
                    s.reloading = false;
                    s.reloadTimer = 0.0f;
                    s.ammo = MAX_AMMO;
                }
            }

            if (s.fireCooldown > 0.0f)
                s.fireCooldown -= dt;

            bool wantsFire = fire || autoFire[p];
            if (wantsFire && s.fireCooldown <= 0.0f)
            {
                if (s.reloading)
                {
                    // wait
                }
                else if (s.ammo <= 0)
                {
                    s.reloading = true;
                    s.reloadTimer = RELOAD_TIME;
                }
                else
                {
                    FirePlayerLaser(p);
                    s.ammo--;
                    if (s.ammo <= 0)
                    {
                        s.reloading = true;
                        s.reloadTimer = RELOAD_TIME;
                    }
                }
            }
        }
    }

    void Game::FirePlayerLaser(int index)
    {
        if (index < 0 || index >= playerCount)
            return;
        Ship &s = ships[index];
        if (!s.active)
            return;

        int damage = s.powerTimers[(int)PowerUpType::DoubleDamage] > 0.0f ? 2 : 1;
        float cx = s.x + SHIP_W / 2.0f;
        float y = s.y - 10.0f;

        auto spawn = [&](float x)
        {
            Laser laser;
            laser.pos = {x, y};
            laser.vel = {0.0f, -PLAYER_LASER_SPEED};
            laser.damage = damage;
            laser.owner = index;
            laser.fromPlayer = true;
            laser.active = true;
            playerLasers.push_back(laser);
        };

        if (s.powerTimers[(int)PowerUpType::DoubleShot] > 0.0f)
        {
            spawn(cx - 11.0f);
            spawn(cx + 11.0f);
        }
        else
        {
            spawn(cx);
        }

        s.fireCooldown = FIRE_COOLDOWN;
        PlaySfx(0, 0.55f);
    }

    void Game::UpdateAliens(float dt)
    {
        if (aliens.empty())
            return;

        // Levels 1 and 2: aliens stay put (they still flash when hit).
        // Hidden loops make every level move (EffectiveAlienSpeed > 0).
        if (EffectiveAlienSpeed() <= 0.0f)
        {
            for (auto &a : aliens)
                if (a.hitFlash > 0.0f)
                    a.hitFlash -= dt;
            return;
        }

        float speed = CurrentAlienSpeed();
        float minX = 1e9f;
        float maxX = -1e9f;

        for (auto &a : aliens)
        {
            if (!a.alive)
                continue;
            if (a.hitFlash > 0.0f)
                a.hitFlash -= dt;
            a.position.x += alienDirection * speed * dt;
            minX = std::min(minX, a.position.x);
            maxX = std::max(maxX, a.position.x + AlienWidth(a.type));
        }

        bool hitEdge = (alienDirection > 0 && maxX >= PLAY_RIGHT) ||
                       (alienDirection < 0 && minX <= PLAY_LEFT);
        if (hitEdge)
        {
            float overshoot = alienDirection > 0 ? (maxX - PLAY_RIGHT) : (PLAY_LEFT - minX);
            for (auto &a : aliens)
                if (a.alive)
                    a.position.x -= alienDirection * overshoot;
            alienDirection *= -1;
            MoveAliensDown(EffectiveAlienDrop());
        }
    }

    void Game::MoveAliensDown(float dy)
    {
        for (auto &a : aliens)
        {
            if (!a.alive)
                continue;
            a.position.y += dy;
            if (a.position.y + AlienHeight(a.type) >= 604.0f)
            {
                if (ScoreMultiplier() > 1)
                {
                    // Kamolia cannot die: stop the alien at the bottom
                    // instead of triggering game over.
                    a.position.y = 604.0f - AlienHeight(a.type);
                }
                else
                {
                    TriggerGameOver();
                    return;
                }
            }
        }
    }

    void Game::SpawnBossMinion(int phase)
    {
        int slot = (int)minions.size();
        bool fromLeft = (slot % 2 == 0);
        float w = (float)AlienWidth(1);
        Minion m;
        m.pos = {fromLeft ? 70.0f : (FIELD_W - 70.0f - w), 0.0f};
        m.baseY = 150.0f + (slot % 3) * 36.0f;
        m.pos.y = m.baseY;
        m.hp = 1;
        m.maxHp = 1;
        m.dir = fromLeft ? 1.0f : -1.0f;
        m.speed = (85.0f + phase * 12.0f) * SpeedScale();
        m.fireTimer = (1.5f + (slot % 3) * 0.4f + GetRandomValue(0, 30) / 100.0f) / SpeedScale();
        m.hitFlash = 0.0f;
        m.wobble = slot * 1.3f;
        m.alive = true;
        minions.push_back(m);
    }

    void Game::UpdateBoss(float dt)
    {
        if (!bossActive)
            return;

        if (bossHitFlash > 0.0f)
            bossHitFlash -= dt;

        auto aliveMinions = [&]()
        {
            int count = 0;
            for (const auto &m : minions)
                if (m.alive)
                    count++;
            return count;
        };

        int phase = BossPhaseForHp();
        if (phase > bossPhase)
        {
            bossPhase = phase;
            // Escort minions appear at each phase change.
            int room = BOSS_MINION_CAP - aliveMinions();
            for (int i = 0; i < 2 && room > 0; i++, room--)
                SpawnBossMinion(phase);
            // Guaranteed power-up drop when the boss changes phase.
            Rectangle br = BossRect();
            SpawnPowerUp({br.x + br.width / 2.0f, br.y + br.height / 2.0f}, -1);
        }

        // The boss keeps calling in fresh escorts throughout the fight.
        bossSpawnTimer -= dt;
        if (bossSpawnTimer <= 0.0f)
        {
            int room = BOSS_MINION_CAP - aliveMinions();
            int toSpawn = std::min(2, room);
            for (int i = 0; i < toSpawn; i++)
                SpawnBossMinion(phase);
            bossSpawnTimer = std::max(2.0f, (6.5f - phase * 0.8f) / SpeedScale());
        }

        float speed = (62.0f + phase * 18.0f) * SpeedScale();
        Rectangle br = BossRect();
        bossPos.x += bossDir * speed * dt;
        float leftLimit = 40.0f;
        float rightLimit = FIELD_W - 40.0f - br.width;
        if (bossPos.x <= leftLimit)
        {
            bossPos.x = leftLimit;
            bossDir = 1.0f;
        }
        else if (bossPos.x >= rightLimit)
        {
            bossPos.x = rightLimit;
            bossDir = -1.0f;
        }

        bossBob += dt;
        bossPos.y = 112.0f + sinf(bossBob * 1.6f) * 8.0f;

        bossFireTimer -= dt;
        if (bossFireTimer <= 0.0f)
        {
            int targetShip = PickTargetShip();
            if (targetShip < 0)
            {
                bossFireTimer = 0.2f;
                return;
            }
            const Ship &targetPlayer = ships[targetShip];
            Rectangle current = BossRect();
            Vector2 origin = {current.x + current.width / 2.0f, current.y + current.height - 12.0f};
            Vector2 target = {targetPlayer.x + SHIP_W / 2.0f, targetPlayer.y + 6.0f};
            float baseAngle = atan2f(target.y - origin.y, target.x - origin.x);
            int shots = phase == 0 ? 1 : 3;
            float spread = 0.26f;
            float bulletSpeed = (215.0f + phase * 15.0f) * SpeedScale();
            for (int i = 0; i < shots; i++)
            {
                float angle = baseAngle + (i - (shots - 1) / 2.0f) * spread;
                Vector2 vel = {cosf(angle) * bulletSpeed, sinf(angle) * bulletSpeed};
                SpawnEnemyLaser(origin, vel);
            }
            bossFireTimer = (phase == 0 ? 1.10f : (phase == 1 ? 1.00f : 0.90f)) / SpeedScale();
            PlaySfx(0, 0.25f);
        }
    }

    void Game::UpdateMinions(float dt)
    {
        for (auto &m : minions)
        {
            if (!m.alive)
                continue;
            if (m.hitFlash > 0.0f)
                m.hitFlash -= dt;

            float w = (float)AlienWidth(1);
            m.wobble += dt * 3.0f;
            m.pos.x += m.dir * m.speed * dt;
            if (m.pos.x <= PLAY_LEFT)
            {
                m.pos.x = PLAY_LEFT;
                m.dir = 1.0f;
            }
            else if (m.pos.x + w >= PLAY_RIGHT)
            {
                m.pos.x = PLAY_RIGHT - w;
                m.dir = -1.0f;
            }
            m.pos.y = m.baseY + sinf(m.wobble) * 10.0f;

            m.fireTimer -= dt;
            if (m.fireTimer <= 0.0f)
            {
                SpawnEnemyLaser({m.pos.x + w / 2.0f, m.pos.y + AlienHeight(1)},
                                {0.0f, (195.0f + bossPhase * 12.0f) * SpeedScale()});
                m.fireTimer = std::max(0.25f,
                    (2.3f - bossPhase * 0.15f + GetRandomValue(0, 50) / 100.0f) / SpeedScale());
            }
        }
    }

    void Game::UpdateEnemyShooting(float dt)
    {
        if (cfg->bossLevel || aliens.empty())
            return;

        alienFireTimer -= dt;
        if (alienFireTimer > 0.0f)
            return;

        std::vector<int> bottomIdx(cfg->cols > 0 ? cfg->cols : 11, -1);
        for (size_t i = 0; i < aliens.size(); i++)
        {
            const Alien &a = aliens[i];
            if (!a.alive)
                continue;
            int col = ClampInt(a.col, 0, (int)bottomIdx.size() - 1);
            if (bottomIdx[col] == -1 || a.position.y > aliens[bottomIdx[col]].position.y)
                bottomIdx[col] = (int)i;
        }

        std::vector<int> candidates;
        for (int idx : bottomIdx)
            if (idx >= 0)
                candidates.push_back(idx);

        if (!candidates.empty())
        {
            int chosen = candidates[GetRandomValue(0, (int)candidates.size() - 1)];
            const Alien &shooter = aliens[chosen];
            Vector2 pos = {shooter.position.x + AlienWidth(shooter.type) / 2.0f,
                           shooter.position.y + AlienHeight(shooter.type)};
            SpawnEnemyLaser(pos, {0.0f, cfg->enemyLaserSpeed * SpeedScale()});
            PlaySfx(0, 0.18f);
        }

        alienFireTimer = (cfg->alienFireInterval / SpeedScale()) *
                         (0.78f + GetRandomValue(0, 50) / 100.0f);
        if (alienFireTimer < 0.16f)
            alienFireTimer = 0.16f;
    }

    void Game::UpdateMystery(float dt)
    {
        float w = mysteryTex.id != 0 ? (float)mysteryTex.width : 58.0f;
        if (mysteryAlive)
        {
            mysteryPos.x += mysterySpeed * dt;
            if (mysterySpeed > 0.0f && mysteryPos.x > FIELD_W - 25.0f)
                mysteryAlive = false;
            else if (mysterySpeed < 0.0f && mysteryPos.x + w < 25.0f)
                mysteryAlive = false;
            return;
        }

        mysteryTimer -= dt;
        if (mysteryTimer <= 0.0f)
        {
            mysteryAlive = true;
            mysteryPos.y = 92.0f;
            if (GetRandomValue(0, 1) == 0)
            {
                mysteryPos.x = 25.0f;
                mysterySpeed = 150.0f * SpeedScale();
            }
            else
            {
                mysteryPos.x = FIELD_W - 25.0f - w;
                mysterySpeed = -150.0f * SpeedScale();
            }
            mysteryTimer = cfg->mysteryMin + GetRandomValue(0, 100) / 100.0f * (cfg->mysteryMax - cfg->mysteryMin);
        }
    }

    void Game::SpawnEnemyLaser(Vector2 pos, Vector2 vel)
    {
        Laser laser;
        laser.pos = pos;
        laser.vel = vel;
        laser.damage = 1;
        laser.owner = -1;
        laser.fromPlayer = false;
        laser.active = true;
        enemyLasers.push_back(laser);
    }

    void Game::UpdateLasers(float dt)
    {
        for (auto &laser : playerLasers)
        {
            if (!laser.active)
                continue;
            laser.pos.x += laser.vel.x * dt;
            laser.pos.y += laser.vel.y * dt;
            if (laser.pos.y < 82.0f)
                laser.active = false;
        }

        for (auto &laser : enemyLasers)
        {
            if (!laser.active)
                continue;
            laser.pos.x += laser.vel.x * dt;
            laser.pos.y += laser.vel.y * dt;
            if (laser.pos.y > BOTTOM_BAR_Y + 12.0f || laser.pos.y < 82.0f ||
                laser.pos.x < -10.0f || laser.pos.x > FIELD_W + 10.0f)
                laser.active = false;
        }
    }

    void Game::SpawnPowerUp(Vector2 center, int forcedType)
    {
        // Random drops: timed power-ups are always possible. Extra Life only
        // joins the pool on the last life, and Shield only in levels 4-5 once
        // the bunker shields are down (and no force field is active).
        int type = forcedType;
        if (type < 0)
        {
            std::vector<int> pool = {(int)PowerUpType::DoubleDamage,
                                     (int)PowerUpType::DoubleShot,
                                     (int)PowerUpType::SpeedBoost};
            if (AnyShipOnLastLife())
                pool.push_back((int)PowerUpType::ExtraLife);
            if (currentLevel >= 4 && BunkerShieldsDown() && AnyShipWithoutShield())
                pool.push_back((int)PowerUpType::Shield);
            type = pool[GetRandomValue(0, (int)pool.size() - 1)];
        }
        PowerUp p;
        p.type = (PowerUpType)ClampInt(type, 0, (int)PowerUpType::Count - 1);
        p.pos.x = center.x - POWERUP_SIZE / 2.0f;
        p.pos.y = center.y - POWERUP_SIZE / 2.0f;
        p.pos.x = std::max(28.0f, std::min((float)(FIELD_W - 28 - POWERUP_SIZE), p.pos.x));
        p.pos.y = std::max(88.0f, p.pos.y);
        p.active = true;
        p.phase = elapsedTime;
        powerups.push_back(p);
    }

    void Game::SpawnReviveDrop()
    {
        int x = GetRandomValue(190, FIELD_W - 190);
        SpawnPowerUp({(float)x, 104.0f}, (int)PowerUpType::Revive);
        AddFloatingText({(float)x, 178.0f}, "REVIVE DROP - CATCH IT!", GREEN);
    }

    void Game::UpdatePowerUps(float dt)
    {
        for (auto &p : powerups)
        {
            if (!p.active)
                continue;
            p.pos.y += POWERUP_FALL_SPEED * SpeedScale() * dt;
            if (p.pos.y > BOTTOM_BAR_Y + 10.0f)
            {
                p.active = false;
                continue;
            }

            for (int i = 0; i < playerCount; i++)
            {
                Ship &s = ships[i];
                if (!s.active)
                    continue;
                Rectangle shipRect = {s.x, s.y, (float)SHIP_W, (float)SHIP_H};
                if (!CheckCollisionRecs(PowerUpRect(p), shipRect))
                    continue;

                p.active = false;
                if (p.type == PowerUpType::ExtraLife)
                {
                    s.lives = std::min(5, s.lives + 1);
                }
                else if (p.type == PowerUpType::Revive)
                {
                    int fallenIndex = FindFallenTeammate(i);
                    if (fallenIndex >= 0)
                    {
                        Ship &fallen = ships[fallenIndex];
                        fallen.active = true;
                        fallen.lives = 1;
                        fallen.invulnTimer = 2.5f;
                        fallen.shieldTimer = 0.0f;
                        fallen.fireCooldown = 0.0f;
                        for (int k = 0; k < 3; k++)
                            fallen.powerTimers[k] = 0.0f;
                        fallen.y = SHIP_Y;
                        fallen.x = (fallenIndex == 0)
                                       ? (FIELD_W / 2.0f - SHIP_W - 14.0f)
                                       : (FIELD_W / 2.0f + 14.0f);
                        AddFloatingText({fallen.x + SHIP_W / 2.0f, fallen.y - 16.0f}, "REVIVED!", GREEN);
                        SpawnExplosion({fallen.x + SHIP_W / 2.0f, fallen.y + SHIP_H / 2.0f},
                                       GREEN, 16, 160.0f);
                    }
                    else
                    {
                        // Safety net: if both pilots are somehow up, grant a life.
                        s.lives = std::min(5, s.lives + 1);
                    }
                }
                else if (p.type == PowerUpType::Shield)
                {
                    s.shieldTimer = POWERUP_DURATION;
                }
                else
                {
                    int idx = (int)p.type;
                    s.powerTimers[idx] = POWERUP_DURATION;
                }
                AddFloatingText({s.x + SHIP_W / 2.0f, s.y - 16.0f},
                                TextFormat("%s!", PowerUpName(p.type)), PowerUpColor(p.type));
                SpawnExplosion({p.pos.x + POWERUP_SIZE / 2.0f, p.pos.y + POWERUP_SIZE / 2.0f},
                               PowerUpColor(p.type), 10, 130.0f);
                PlaySfx(2, 0.8f);
                break;
            }
        }

        powerups.erase(std::remove_if(powerups.begin(), powerups.end(),
                                      [](const PowerUp &p)
                                      { return !p.active; }),
                       powerups.end());
    }

    void Game::UpdateParticles(float dt)
    {
        for (auto &p : particles)
        {
            p.pos.x += p.vel.x * dt;
            p.pos.y += p.vel.y * dt;
            p.vel.y += 160.0f * dt;
            p.life -= dt;
        }
        particles.erase(std::remove_if(particles.begin(), particles.end(),
                                       [](const Particle &p)
                                       { return p.life <= 0.0f; }),
                        particles.end());

        for (auto &t : floatingTexts)
        {
            t.pos.y -= 28.0f * dt;
            t.life -= dt;
        }
        floatingTexts.erase(std::remove_if(floatingTexts.begin(), floatingTexts.end(),
                                           [](const FloatingText &t)
                                           { return t.life <= 0.0f; }),
                            floatingTexts.end());
    }

    void Game::SpawnExplosion(Vector2 center, Color color, int count, float speed)
    {
        for (int i = 0; i < count; i++)
        {
            Particle p;
            float angle = GetRandomValue(0, 360) * DEG2RAD;
            float s = speed * (0.35f + GetRandomValue(0, 100) / 160.0f);
            p.pos = center;
            p.vel = {cosf(angle) * s, sinf(angle) * s};
            p.color = (GetRandomValue(0, 3) == 0) ? WHITE : color;
            p.size = (float)GetRandomValue(2, 5);
            p.maxLife = 0.35f + GetRandomValue(0, 30) / 100.0f;
            p.life = p.maxLife;
            particles.push_back(p);
        }
    }

    void Game::AddFloatingText(Vector2 pos, const char *text, Color color)
    {
        FloatingText t;
        t.pos = pos;
        t.text = text;
        t.color = color;
        t.maxLife = 1.1f;
        t.life = t.maxLife;
        floatingTexts.push_back(t);
    }

    void Game::DamageAlien(size_t index, int damage)
    {
        if (index >= aliens.size() || !aliens[index].alive)
            return;
        Alien &a = aliens[index];
        a.hp -= damage;
        a.hitFlash = 0.12f;
        if (a.hp <= 0)
            KillAlien(index);
        else
            SpawnExplosion({a.position.x + AlienWidth(a.type) / 2.0f, a.position.y + AlienHeight(a.type) / 2.0f},
                           WHITE, 4, 90.0f);
    }

    void Game::KillAlien(size_t index)
    {
        Alien &a = aliens[index];
        if (!a.alive)
            return;
        a.alive = false;

        int points = a.type == 1 ? 100 : (a.type == 2 ? 200 : 300);
        int comboMult = 1;
        if (currentLevel >= 3)
        {
            combo++; comboTimer = 2.0f;
            comboMult = 1 + std::min(combo, 20) / 5;
        }
        score += points * ScoreMultiplier() * comboMult;
        if (score > highScore)
            highScore = score;

        Vector2 center = {a.position.x + AlienWidth(a.type) / 2.0f,
                          a.position.y + AlienHeight(a.type) / 2.0f};
        Color color = a.type == 1 ? alienBlue : yellow;
        SpawnExplosion(center, color, 14, 210.0f);
        PlaySfx(1, 0.5f);

        if (GetRandomValue(1, 100) <= cfg->dropPercent)
            SpawnPowerUp(center, -1);
    }

    void Game::DamageBoss(int damage)
    {
        if (!bossActive)
            return;
        bossHp -= damage;
        bossHitFlash = 0.1f;
        Rectangle br = BossRect();
        Vector2 hit = {br.x + br.width / 2.0f, br.y + br.height / 2.0f};
        SpawnExplosion(hit, orangeRed, 3, 100.0f);

        if (bossHp <= 0)
        {
            bossHp = 0;
            bossActive = false;
            int comboMult = 1;
            if (currentLevel >= 3)
            {
                combo++; comboTimer = 2.0f;
                comboMult = 1 + std::min(combo, 20) / 5;
            }
            int gained = 2000 * ScoreMultiplier() * comboMult;
            score += gained;
            if (score > highScore)
                highScore = score;
            SpawnExplosion(hit, orangeRed, 60, 320.0f);
            SpawnExplosion(hit, yellow, 40, 240.0f);
            AddFloatingText({FIELD_W / 2.0f, 280.0f}, TextFormat("+%d", gained), yellow);
            PlaySfx(1, 1.0f);
            for (auto &m : minions)
            {
                if (m.alive)
                {
                    m.alive = false;
                    Rectangle mr = MinionRect(m);
                    SpawnExplosion({mr.x + mr.width / 2.0f, mr.y + mr.height / 2.0f}, alienBlue, 12, 180.0f);
                }
            }
            for (auto &laser : enemyLasers)
                laser.active = false;
            TriggerLevelClear();
        }
    }

    void Game::DamageMinion(size_t index, int damage)
    {
        if (index >= minions.size() || !minions[index].alive)
            return;
        Minion &m = minions[index];
        m.hp -= damage;
        m.hitFlash = 0.12f;
        if (m.hp > 0)
            return;

        m.alive = false;
        int comboMult = 1;
        if (currentLevel >= 3)
        {
            combo++; comboTimer = 2.0f;
            comboMult = 1 + std::min(combo, 20) / 5;
        }
        score += 150 * ScoreMultiplier() * comboMult;
        if (score > highScore)
            highScore = score;
        Rectangle mr = MinionRect(m);
        Vector2 center = {mr.x + mr.width / 2.0f, mr.y + mr.height / 2.0f};
        SpawnExplosion(center, alienBlue, 12, 190.0f);
        PlaySfx(1, 0.5f);
        if (GetRandomValue(1, 100) <= 20)
            SpawnPowerUp(center, -1);
    }

    void Game::HitPlayer(int index)
    {
        if (endPhase != 0 || index < 0 || index >= playerCount)
            return;
        Ship &s = ships[index];
        if (!s.active)
            return;
        // Easter egg: "kamolia" cannot die.
        if (IsKamolia(index))
            return;
        s.lives--;
        Vector2 center = {s.x + SHIP_W / 2.0f, s.y + SHIP_H / 2.0f};
        SpawnExplosion(center, s.color, 20, 240.0f);
        PlaySfx(1, 0.9f);
        hitFlashScreen = 0.25f;
        combo = 0;
        comboTimer = 0.0f;
        for (auto &laser : enemyLasers)
            laser.active = false;

        if (s.lives <= 0)
        {
            s.lives = 0;
            s.active = false;
            if (ActiveShipCount() == 0)
            {
                TriggerGameOver();
            }
            else if (coop)
            {
                // The surviving pilot can catch a REV capsule to bring the
                // fallen pilot back with one life. More drops follow while
                // they remain out.
                SpawnReviveDrop();
                reviveSpawnTimer = REVIVE_DROP_INTERVAL;
            }
        }
        else
        {
            s.invulnTimer = 2.0f;
            if (s.lives == 1)
            {
                // Last life: send a guaranteed Extra Life capsule down the
                // playfield so the player has a chance to earn a ship back.
                SpawnPowerUp({FIELD_W / 2.0f, 104.0f}, (int)PowerUpType::ExtraLife);
                AddFloatingText({FIELD_W / 2.0f, 170.0f}, "EXTRA LIFE INCOMING!", GREEN);
            }
        }
    }

    void Game::TriggerGameOver()
    {
        if (endPhase != 0)
            return;
        endPhase = 2;
        endTimer = 1.5f;
        for (auto &laser : enemyLasers)
            laser.active = false;
    }

    void Game::TriggerLevelClear()
    {
        if (endPhase != 0)
            return;
        endPhase = 1;
        endTimer = 1.3f;
        for (auto &laser : enemyLasers)
            laser.active = false;
        PlaySfx(3, 0.8f);
    }

    void Game::CheckCollisions()
    {
        auto laserRect = [](const Laser &l) -> Rectangle
        {
            return {l.pos.x - 2.0f, l.pos.y - 7.5f, 4.0f, 15.0f};
        };

        // Player lasers.
        for (auto &laser : playerLasers)
        {
            if (!laser.active)
                continue;
            Rectangle lr = laserRect(laser);
            bool consumed = false;

            for (size_t i = 0; i < aliens.size() && !consumed; i++)
            {
                if (aliens[i].alive && CheckCollisionRecs(lr, AlienRect(aliens[i])))
                {
                    laser.active = false;
                    consumed = true;
                    DamageAlien(i, laser.damage);
                }
            }
            if (consumed)
                continue;

            for (size_t i = 0; i < minions.size() && !consumed; i++)
            {
                if (minions[i].alive && CheckCollisionRecs(lr, MinionRect(minions[i])))
                {
                    laser.active = false;
                    consumed = true;
                    DamageMinion(i, laser.damage);
                }
            }
            if (consumed)
                continue;

            if (bossActive && CheckCollisionRecs(lr, BossRect()))
            {
                laser.active = false;
                DamageBoss(laser.damage);
                continue;
            }

            float mw = mysteryTex.id != 0 ? (float)mysteryTex.width : 58.0f;
            if (mysteryAlive && CheckCollisionRecs(lr, {mysteryPos.x, mysteryPos.y, mw, 25.0f}))
            {
                laser.active = false;
                mysteryAlive = false;
                int comboMult = 1;
                if (currentLevel >= 3)
                {
                    combo++; comboTimer = 2.0f;
                    comboMult = 1 + std::min(combo, 20) / 5;
                }
                int gained = 500 * ScoreMultiplier() * comboMult;
                score += gained;
                if (score > highScore)
                    highScore = score;
                Vector2 center = {mysteryPos.x + mw / 2.0f, mysteryPos.y + 12.0f};
                SpawnExplosion(center, orangeRed, 26, 250.0f);
                AddFloatingText({center.x, center.y + 20.0f}, TextFormat("+%d", gained), yellow);
                SpawnPowerUp(center, -1);
                PlaySfx(1, 0.7f);
                continue;
            }

            // Player lasers pass straight through the shields: shields only
            // stop enemy fire (handled below) and are crushed by aliens.
        }

        // Enemy lasers vs player ships and shields.
        for (auto &laser : enemyLasers)
        {
            if (!laser.active)
                continue;
            Rectangle lr = laserRect(laser);
            bool hitShip = false;
            for (int i = 0; i < playerCount; i++)
            {
                Ship &s = ships[i];
                if (!s.active)
                    continue;
                Rectangle shipRect = {s.x, s.y, (float)SHIP_W, (float)SHIP_H};
                if (!CheckCollisionRecs(lr, shipRect))
                    continue;

                laser.active = false;
                hitShip = true;
                if (s.shieldTimer > 0.0f)
                {
                    SpawnExplosion({s.x + SHIP_W / 2.0f, s.y + SHIP_H / 2.0f},
                                   SKYBLUE, 5, 80.0f);
                }
                else if (s.invulnTimer <= 0.0f && endPhase == 0)
                {
                    HitPlayer(i);
                }
                break;
            }
            if (hitShip)
            {
                if (endPhase != 0)
                    return;
                continue;
            }

            for (auto &obstacle : obstacles)
            {
                bool hitBlock = false;
                for (auto it = obstacle.blocks.begin(); it != obstacle.blocks.end();)
                {
                    Rectangle br = {it->x, it->y, 3.0f, 3.0f};
                    if (CheckCollisionRecs(lr, br))
                    {
                        SpawnExplosion({br.x + 1.5f, br.y + 1.5f}, orangeRed, 3, 70.0f);
                        it = obstacle.blocks.erase(it);
                        hitBlock = true;
                        break;
                    }
                    ++it;
                }
                if (hitBlock)
                {
                    laser.active = false;
                    break;
                }
            }
        }

        // Aliens crush shields and end the game if they reach the bottom
        // or any active ship.
        for (auto &a : aliens)
        {
            if (!a.alive)
                continue;
            Rectangle ar = AlienRect(a);
            if (ar.y + ar.height >= 604.0f && ScoreMultiplier() <= 1)
            {
                TriggerGameOver();
                return;
            }
            for (int i = 0; i < playerCount; i++)
            {
                const Ship &s = ships[i];
                if (!s.active)
                    continue;
                Rectangle shipRect = {s.x, s.y, (float)SHIP_W, (float)SHIP_H};
                if (CheckCollisionRecs(ar, shipRect) && !IsKamolia(i))
                {
                    TriggerGameOver();
                    return;
                }
            }
            if (ar.y + ar.height < OBSTACLE_Y - 2.0f)
                continue;
            for (auto &obstacle : obstacles)
            {
                for (auto it = obstacle.blocks.begin(); it != obstacle.blocks.end();)
                {
                    Rectangle br = {it->x, it->y, 3.0f, 3.0f};
                    if (CheckCollisionRecs(ar, br))
                        it = obstacle.blocks.erase(it);
                    else
                        ++it;
                }
            }
        }

        // Clean up inactive lasers.
        playerLasers.erase(std::remove_if(playerLasers.begin(), playerLasers.end(),
                                          [](const Laser &l)
                                          { return !l.active; }),
                           playerLasers.end());
        enemyLasers.erase(std::remove_if(enemyLasers.begin(), enemyLasers.end(),
                                         [](const Laser &l)
                                         { return !l.active; }),
                          enemyLasers.end());
    }

    void Game::Draw()
    {
        ClearBackground(bgGrey);
        DrawPlayfieldFrame();
        DrawWorld();
        DrawLeftPanel();
        DrawRightPanel();
        if (paused)
            DrawPauseOverlay();
        if (introTimer > 0.0f && endPhase == 0)
            DrawIntroOverlay();
        if (endPhase != 0)
            DrawEndOverlay();
        if (hitFlashScreen > 0.0f)
        {
            float alpha = 0.30f * (hitFlashScreen / 0.25f);
            DrawRectangle(FIELD_X, 0, FIELD_W, WINDOW_H, Fade(orangeRed, alpha));
        }

        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
    }

    void Game::DrawPlayfieldFrame()
    {
        DrawRectangleRoundedLinesEx({(float)(FIELD_X + BORDER_TOP), (float)BORDER_TOP,
                                     (float)BORDER_SIZE, (float)BORDER_SIZE},
                                    0.06f, 12, 2.0f, yellow);
        DrawLineEx({(float)(FIELD_X + 25), (float)BOTTOM_BAR_Y},
                   {(float)(FIELD_X + FIELD_W - 25), (float)BOTTOM_BAR_Y}, 3.0f, yellow);

        // Top HUD.
        DrawRetro("SCORE", (float)(FIELD_X + 25), 18.0f, 24.0f, yellow);
        std::string scoreText = TextFormat("%05d", score);
        DrawRetro(scoreText.c_str(), (float)(FIELD_X + 25), 44.0f, 28.0f, yellow);
        if (currentLevel >= 3 && combo > 1)
        {
            int comboMult = 1 + std::min(combo, 20) / 5;
            DrawRetro(TextFormat("COMBO x%d", comboMult), (float)(FIELD_X + 25), 74.0f, 18.0f, ORANGE);
        }

        if (coop)
        {
            const char *modeLabel = "CO-OP";
            Vector2 ml = MeasureRetro(modeLabel, 22.0f);
            DrawRetro(modeLabel, FIELD_X + (FIELD_W - ml.x) / 2.0f, 18.0f, 22.0f, cyan);
        }

        const char *highLabel = "HIGH-SCORE";
        Vector2 hl = MeasureRetro(highLabel, 24.0f);
        DrawRetro(highLabel, FIELD_X + FIELD_W - 25 - hl.x, 18.0f, 24.0f, yellow);
        std::string highText = TextFormat("%05d", std::max(highScore, score));
        Vector2 hv = MeasureRetro(highText.c_str(), 28.0f);
        DrawRetro(highText.c_str(), FIELD_X + FIELD_W - 25 - hv.x, 44.0f, 28.0f, yellow);

        if (cfg->bossLevel && bossActive)
        {
            const float barX = FIELD_X + 210.0f;
            const float barY = 78.0f;
            const float barW = 300.0f;
            const float barH = 10.0f;
            DrawRetro("BOSS", FIELD_X + 152.0f, 70.0f, 20.0f, orangeRed);
            DrawRectangleRec({barX, barY, barW, barH}, {60, 28, 22, 255});
            float ratio = bossMaxHp > 0 ? (float)bossHp / (float)bossMaxHp : 0.0f;
            DrawRectangleRec({barX, barY, barW * ratio, barH}, orangeRed);
            DrawRectangleLinesEx({barX, barY, barW, barH}, 1.5f, yellow);
        }

        // Bottom bar: remaining lives + level number.
        if (playerCount == 1)
        {
            const Ship &s = ships[0];
            for (int i = 0; i < s.lives; i++)
                DrawShip((float)(FIELD_X + 25 + i * 44), (float)(BOTTOM_BAR_Y + 16), 3.0f, s.color);
            DrawRetro(autoFire[0] ? "AUTO: ON (F)" : "AUTO: OFF (F)", (float)(FIELD_X + 220), (float)(BOTTOM_BAR_Y + 10), 14.0f, autoFire[0] ? LIME : GRAY);
            if (s.reloading)
            {
                float pct = 1.0f - (s.reloadTimer / (RELOAD_TIME / ((s.powerTimers[(int)PowerUpType::SpeedBoost] > 0.0f) ? SPEED_BOOST_MULT : 1.0f)));
                if (pct < 0) pct = 0; if (pct > 1) pct = 1;
                DrawRetro(TextFormat("RELOADING %.0f%% (R)", pct * 100.0f), (float)(FIELD_X + 220), (float)(BOTTOM_BAR_Y + 30), 14.0f, ORANGE);
            }
            else
            {
                DrawRetro(TextFormat("AMMO %d/%d (R)", s.ammo, MAX_AMMO), (float)(FIELD_X + 220), (float)(BOTTOM_BAR_Y + 30), 14.0f, s.ammo <= 5 ? RED : LIGHTGRAY);
            }
        }
        else
        {
            float x = (float)(FIELD_X + 25);
            for (int p = 0; p < playerCount; p++)
            {
                const Ship &s = ships[p];
                DrawRetro(p == 0 ? "P1" : "P2", x, (float)(BOTTOM_BAR_Y + 22), 18.0f,
                          s.active ? s.color : GRAY);
                x += 36.0f;
                for (int i = 0; i < s.lives; i++)
                {
                    DrawShip(x, (float)(BOTTOM_BAR_Y + 16), 2.2f, s.color);
                    x += 27.0f;
                }
                if (!s.active)
                {
                    DrawRetro("OUT", x, (float)(BOTTOM_BAR_Y + 22), 16.0f, GRAY);
                    x += 34.0f;
                }
                x += 24.0f;
            }
            DrawRetro(autoFire[0] ? "P1 AUTO:ON" : "P1 AUTO:OFF", (float)(FIELD_X + 430), (float)(BOTTOM_BAR_Y + 6), 12.0f, autoFire[0] ? LIME : GRAY);
            DrawRetro(autoFire[1] ? "P2 AUTO:ON" : "P2 AUTO:OFF", (float)(FIELD_X + 430), (float)(BOTTOM_BAR_Y + 22), 12.0f, autoFire[1] ? LIME : GRAY);
            const Ship &s1 = ships[0];
            const Ship &s2 = ships[1];
            DrawRetro(s1.reloading ? "P1 RLD" : TextFormat("P1 AMMO %d", s1.ammo), (float)(FIELD_X + 560), (float)(BOTTOM_BAR_Y + 6), 12.0f, s1.reloading ? ORANGE : LIGHTGRAY);
            DrawRetro(s2.reloading ? "P2 RLD" : TextFormat("P2 AMMO %d", s2.ammo), (float)(FIELD_X + 560), (float)(BOTTOM_BAR_Y + 22), 12.0f, s2.reloading ? ORANGE : LIGHTGRAY);
        }

        std::string levelText = hiddenLoop > 0
                                    ? TextFormat("LOOP %d  LV %02d", hiddenLoop, currentLevel)
                                    : TextFormat("LEVEL %02d", currentLevel);
        float levelSize = hiddenLoop > 0 ? 24.0f : 28.0f;
        Vector2 lv = MeasureRetro(levelText.c_str(), levelSize);
        DrawRetro(levelText.c_str(), FIELD_X + FIELD_W - 25 - lv.x,
                  (float)(BOTTOM_BAR_Y + 12 + (hiddenLoop > 0 ? 2.0f : 0.0f)), levelSize,
                  hiddenLoop > 0 ? cyan : yellow);
    }

    void Game::DrawWorld()
    {
        // Shields.
        for (const auto &obstacle : obstacles)
            for (const auto &b : obstacle.blocks)
                DrawRectangle((int)(FIELD_X + b.x), (int)b.y, 3, 3, yellow);

        // Aliens.
        for (const auto &a : aliens)
        {
            if (!a.alive)
                continue;
            Rectangle r = AlienRect(a);
            if (texturesLoaded)
            {
                Color tint = WHITE;
                if (a.hitFlash <= 0.0f && a.hp < a.maxHp)
                    tint = {160, 160, 160, 255};
                DrawTextureV(alienTex[a.type - 1], {FIELD_X + a.position.x, a.position.y}, tint);
            }
            else
            {
                Color c = a.type == 1 ? alienBlue : (a.type == 2 ? yellow : orangeRed);
                DrawRectangleRec({FIELD_X + r.x, r.y, r.width, r.height}, c);
            }
        }

        // Boss.
        if (bossActive)
        {
            Rectangle br = BossRect();
            if (texturesLoaded)
            {
                Color tint = bossHitFlash > 0.0f ? WHITE : orangeRed;
                DrawTexturePro(alienTex[2], {0, 0, (float)alienTex[2].width, (float)alienTex[2].height},
                               {FIELD_X + br.x, br.y, br.width, br.height}, {0, 0}, 0.0f, tint);
            }
            else
            {
                DrawRectangleRec({FIELD_X + br.x, br.y, br.width, br.height}, orangeRed);
            }
            DrawRectangleLinesEx({FIELD_X + br.x - 4, br.y - 4, br.width + 8, br.height + 8},
                                 1.5f, Fade(yellow, 0.35f + 0.25f * sinf(elapsedTime * 4.0f)));
        }

        // Boss escort minions.
        for (const auto &m : minions)
        {
            if (!m.alive)
                continue;
            Rectangle mr = MinionRect(m);
            if (texturesLoaded)
            {
                Color tint = (m.hitFlash <= 0.0f && m.hp < m.maxHp) ? Color{160, 160, 160, 255} : WHITE;
                DrawTextureV(alienTex[0], {FIELD_X + mr.x, mr.y}, tint);
            }
            else
            {
                DrawRectangleRec({FIELD_X + mr.x, mr.y, mr.width, mr.height}, alienBlue);
            }
        }

        // Mystery ship.
        if (mysteryAlive)
        {
            if (mysteryTex.id != 0)
                DrawTextureV(mysteryTex, {FIELD_X + mysteryPos.x, mysteryPos.y}, WHITE);
            else
                DrawRectangle((int)(FIELD_X + mysteryPos.x), (int)mysteryPos.y, 58, 25, orangeRed);
        }

        // Power-ups.
        for (const auto &p : powerups)
        {
            if (!p.active)
                continue;
            Color c = PowerUpColor(p.type);
            Rectangle r = {FIELD_X + p.pos.x, p.pos.y, (float)POWERUP_SIZE, (float)POWERUP_SIZE};
            DrawRectangleRounded(r, 0.28f, 8, c);
            DrawRectangleRoundedLinesEx(r, 0.28f, 8, 2.0f, WHITE);
            float pulse = 0.45f + 0.35f * sinf(elapsedTime * 6.0f + p.phase);
            DrawRectangleRoundedLinesEx({r.x - 3, r.y - 3, r.width + 6, r.height + 6},
                                        0.30f, 8, 1.5f, Fade(c, pulse));
            const char *shortLabel = PowerUpShort(p.type);
            Vector2 ts = MeasureRetro(shortLabel, 20.0f);
            Color textColor = (p.type == PowerUpType::SpeedBoost) ? bgGrey : WHITE;
            DrawRetro(shortLabel, r.x + (r.width - ts.x) / 2.0f, r.y + (r.height - ts.y) / 2.0f - 1.0f,
                      20.0f, textColor);
        }

        // Lasers.
        for (const auto &laser : playerLasers)
        {
            if (!laser.active)
                continue;
            float angle = atan2f(laser.vel.y, laser.vel.x) * RAD2DEG + 90.0f;
            DrawRectanglePro({FIELD_X + laser.pos.x, laser.pos.y, 4.0f, 15.0f}, {2.0f, 7.5f}, angle, yellow);
        }
        for (const auto &laser : enemyLasers)
        {
            if (!laser.active)
                continue;
            float angle = atan2f(laser.vel.y, laser.vel.x) * RAD2DEG + 90.0f;
            DrawRectanglePro({FIELD_X + laser.pos.x, laser.pos.y, 4.0f, 15.0f}, {2.0f, 7.5f}, angle, orangeRed);
        }

        // Player ships.
        if (endPhase != 2)
        {
            for (int i = 0; i < playerCount; i++)
            {
                const Ship &s = ships[i];
                if (!s.active)
                    continue;
                bool visible = s.invulnTimer <= 0.0f || fmod(s.invulnTimer * 10.0f, 2.0f) < 1.1f;
                if (visible)
                    DrawShip(FIELD_X + s.x, s.y, 4.0f, s.color);
                if (s.shieldTimer > 0.0f)
                {
                    float pulse = 0.65f + 0.35f * sinf(elapsedTime * 7.0f);
                    Vector2 center = {FIELD_X + s.x + SHIP_W / 2.0f, s.y + SHIP_H / 2.0f};
                    DrawRing(center, 28.0f, 32.0f, 0.0f, 360.0f, 32, Fade(SKYBLUE, pulse));
                }
            }
        }

        // Particles.
        for (const auto &p : particles)
        {
            float t = p.maxLife > 0.0f ? p.life / p.maxLife : 0.0f;
            DrawCircleV({FIELD_X + p.pos.x, p.pos.y}, p.size * t, Fade(p.color, t));
        }

        // Floating texts.
        for (const auto &t : floatingTexts)
        {
            float ratio = t.maxLife > 0.0f ? t.life / t.maxLife : 0.0f;
            Vector2 ts = MeasureRetro(t.text.c_str(), 20.0f);
            DrawRetro(t.text.c_str(), FIELD_X + t.pos.x - ts.x / 2.0f, t.pos.y, 20.0f,
                      Fade(t.color, ratio));
        }
    }

    void Game::DrawLeftPanel()
    {
        menu_ui::DrawMenuButton(BACK_BTN, "Back", 20);
        menu_ui::DrawMenuButton(PAUSE_BTN, menu_ui::PauseButtonLabel(), 20);

        const char *title1 = "SPACE";
        const char *title2 = "INVADERS";
        Vector2 m1 = MeasureRetro(title1, 38.0f);
        Vector2 m2 = MeasureRetro(title2, 38.0f);
        DrawRetro(title1, 20 + (240 - m1.x) / 2.0f, 84.0f, 38.0f, yellow);
        DrawRetro(title2, 20 + (240 - m2.x) / 2.0f, 124.0f, 38.0f, yellow);

        DrawText("Controls", 36, 196, 24, uiAccent);
        if (playerCount == 1)
        {
            DrawText("Left/Right or A/D: Move", 28, 236, 17, LIGHTGRAY);
            DrawText("W or Space: Shoot", 28, 266, 17, LIGHTGRAY);
            DrawText("P: Pause / Resume", 28, 296, 17, LIGHTGRAY);
            DrawText("Esc: Back to menu", 28, 326, 17, LIGHTGRAY);

            DrawText("PILOT", 36, 382, 20, uiAccent);
            DrawShip(36.0f, 418.0f, 2.5f, ships[0].color);
            DrawText(ships[0].name.c_str(), 82, 422, 20, WHITE);

            if (hiddenLoop > 0)
                DrawText(TextFormat("HIDDEN LOOP %d - LV %d", hiddenLoop, currentLevel), 36, 468, 18, cyan);
            else
                DrawText(TextFormat("Level %d of %d", currentLevel, MAX_LEVEL), 36, 468, 18, LIGHTGRAY);
            if (hiddenLoop > 0)
                DrawText(TextFormat("%s  x%.2f", cfg->name, SpeedScale()), 36, 494, 16, GRAY);
            else
                DrawText(cfg->name, 36, 494, 16, GRAY);
            if (ScoreMultiplier() > 1)
                DrawText(TextFormat("x%d score bonus!", ScoreMultiplier()), 36, 522, 16, yellow);
            return;
        }

        DrawText("P1: A/D move, W shoot", 28, 236, 16, LIGHTGRAY);
        DrawText("P2: LEFT/RIGHT move", 28, 262, 16, LIGHTGRAY);
        DrawText("    UP or ENTER shoot", 28, 284, 16, LIGHTGRAY);
        DrawText("P: Pause / Resume", 28, 314, 16, LIGHTGRAY);
        DrawText("Esc: Back to menu", 28, 340, 16, LIGHTGRAY);

        DrawText("PILOTS", 36, 382, 20, uiAccent);
        DrawShip(36.0f, 414.0f, 2.5f, ships[0].color);
        DrawText(ships[0].name.c_str(), 82, 417, 18, ships[0].active ? WHITE : GRAY);
        DrawShip(36.0f, 448.0f, 2.5f, ships[1].color);
        DrawText(ships[1].name.c_str(), 82, 451, 18, ships[1].active ? WHITE : GRAY);

        if (hiddenLoop > 0)
            DrawText(TextFormat("HIDDEN LOOP %d - LV %d", hiddenLoop, currentLevel), 36, 496, 18, cyan);
        else
            DrawText(TextFormat("Level %d of %d", currentLevel, MAX_LEVEL), 36, 496, 18, LIGHTGRAY);
        if (hiddenLoop > 0)
            DrawText(TextFormat("%s  x%.2f", cfg->name, SpeedScale()), 36, 522, 16, GRAY);
        else
            DrawText(cfg->name, 36, 522, 16, GRAY);
        if (ScoreMultiplier() > 1)
            DrawText(TextFormat("x%d score bonus!", ScoreMultiplier()), 36, 548, 16, yellow);
    }

    void Game::DrawRightPanel()
    {
        const int px = 1020;
        const int pw = 240;

        const char *title = "POWER-UPS";
        Vector2 tw = MeasureRetro(title, 24.0f);
        DrawRetro(title, px + (pw - tw.x) / 2.0f, 12.0f, 24.0f, yellow);

        for (int i = 0; i < (int)PowerUpType::Count; i++)
        {
            PowerUpType type = (PowerUpType)i;
            if (type == PowerUpType::Revive)
                continue;
            Color c = PowerUpColor(type);
            bool extraLife = (type == PowerUpType::ExtraLife);
            bool shield = (type == PowerUpType::Shield);
            int bx = px;
            int by = 44 + i * 70;
            int bw = pw;
            int bh = 64;

            if (playerCount == 1)
            {
                const Ship &s = ships[0];
                bool active = extraLife ? (s.lives <= 1)
                                        : (shield ? (s.shieldTimer > 0.0f) : (s.powerTimers[i] > 0.0f));

                DrawRectangleRounded({(float)bx, (float)by, (float)bw, (float)bh}, 0.12f, 8, {38, 38, 34, 255});
                DrawRectangleRoundedLinesEx({(float)bx, (float)by, (float)bw, (float)bh}, 0.12f, 8, 2.0f,
                                            active ? c : Color{85, 85, 75, 255});

                Rectangle icon = {(float)(bx + 10), (float)(by + 14), 36.0f, 36.0f};
                DrawRectangleRounded(icon, 0.25f, 8, active ? c : Fade(c, 0.45f));
                const char *shortLabel = PowerUpShort(type);
                Vector2 ts = MeasureRetro(shortLabel, 17.0f);
                Color labelColor = (type == PowerUpType::SpeedBoost) ? bgGrey : WHITE;
                if (!active)
                    labelColor = Fade(labelColor, 0.55f);
                DrawRetro(shortLabel, icon.x + (icon.width - ts.x) / 2.0f, icon.y + (icon.height - ts.y) / 2.0f - 1.0f,
                          17.0f, labelColor);

                DrawText(PowerUpName(type), bx + 54, by + 5, 15, active ? WHITE : LIGHTGRAY);
                DrawText(PowerUpDescription(type), bx + 54, by + 23, 12, GRAY);

                if (extraLife)
                {
                    if (active)
                        DrawText("READY - DROP NOW!", bx + 54, by + 43, 12, GREEN);
                    else
                        DrawText("AT 1 LIFE ONLY", bx + 54, by + 43, 12, {110, 110, 100, 255});
                    continue;
                }

                Rectangle barBg = {(float)(bx + 54), (float)(by + 43), 176.0f, 5.0f};
                DrawRectangleRec(barBg, {24, 24, 22, 255});
                if (shield)
                {
                    if (active)
                    {
                        float ratio = std::max(0.0f, std::min(1.0f, s.shieldTimer / POWERUP_DURATION));
                        DrawRectangleRec({barBg.x, barBg.y, barBg.width * ratio, barBg.height}, c);
                        DrawText(TextFormat("%.1fs left", s.shieldTimer), bx + 54, by + 50, 12, c);
                    }
                    else
                    {
                        DrawText("L4-5: SHIELDS DOWN", bx + 54, by + 50, 12, {110, 110, 100, 255});
                    }
                    continue;
                }

                if (active)
                {
                    float ratio = std::max(0.0f, std::min(1.0f, s.powerTimers[i] / POWERUP_DURATION));
                    DrawRectangleRec({barBg.x, barBg.y, barBg.width * ratio, barBg.height}, c);
                    DrawText(TextFormat("%.1fs left", s.powerTimers[i]), bx + 54, by + 50, 12, c);
                }
                else
                {
                    DrawText("INACTIVE", bx + 54, by + 50, 12, {110, 110, 100, 255});
                }
                continue;
            }

            // Co-op: show both pilots' own timers and lives on each card.
            bool anyActive = false;
            for (int p = 0; p < playerCount; p++)
            {
                const Ship &s = ships[p];
                if (!s.active)
                    continue;
                bool act = extraLife ? (s.lives <= 1)
                                     : (shield ? (s.shieldTimer > 0.0f) : (s.powerTimers[i] > 0.0f));
                anyActive = anyActive || act;
            }

            DrawRectangleRounded({(float)bx, (float)by, (float)bw, (float)bh}, 0.12f, 8, {38, 38, 34, 255});
            DrawRectangleRoundedLinesEx({(float)bx, (float)by, (float)bw, (float)bh}, 0.12f, 8, 2.0f,
                                        anyActive ? c : Color{85, 85, 75, 255});

            Rectangle icon = {(float)(bx + 10), (float)(by + 14), 36.0f, 36.0f};
            DrawRectangleRounded(icon, 0.25f, 8, anyActive ? c : Fade(c, 0.45f));
            const char *shortLabel = PowerUpShort(type);
            Vector2 ts = MeasureRetro(shortLabel, 17.0f);
            Color labelColor = (type == PowerUpType::SpeedBoost) ? bgGrey : WHITE;
            if (!anyActive)
                labelColor = Fade(labelColor, 0.55f);
            DrawRetro(shortLabel, icon.x + (icon.width - ts.x) / 2.0f, icon.y + (icon.height - ts.y) / 2.0f - 1.0f,
                      17.0f, labelColor);

            DrawText(PowerUpName(type), bx + 54, by + 3, 14, anyActive ? WHITE : LIGHTGRAY);
            for (int p = 0; p < playerCount; p++)
            {
                const Ship &s = ships[p];
                int lineY = by + (p == 0 ? 20 : 36);
                float ratio = 0.0f;
                std::string status = "--";
                if (!s.active)
                {
                    status = "OUT";
                }
                else if (extraLife)
                {
                    if (s.lives <= 1)
                    {
                        status = "READY";
                        ratio = 1.0f;
                    }
                    else
                    {
                        status = TextFormat("%d LIVES", s.lives);
                        ratio = std::min(1.0f, s.lives / 5.0f);
                    }
                }
                else if (shield)
                {
                    if (s.shieldTimer > 0.0f)
                    {
                        status = TextFormat("%.1fs", s.shieldTimer);
                        ratio = std::max(0.0f, std::min(1.0f, s.shieldTimer / POWERUP_DURATION));
                    }
                }
                else if (s.powerTimers[i] > 0.0f)
                {
                    status = TextFormat("%.1fs", s.powerTimers[i]);
                    ratio = std::max(0.0f, std::min(1.0f, s.powerTimers[i] / POWERUP_DURATION));
                }

                Color rowColor = s.active ? s.color : GRAY;
                DrawText(TextFormat("P%d %s", p + 1, status.c_str()), bx + 54, lineY, 12, rowColor);
                Rectangle barBg = {(float)(bx + 122), (float)(lineY + 4), 102.0f, 4.0f};
                DrawRectangleRec(barBg, {24, 24, 22, 255});
                if (ratio > 0.0f)
                    DrawRectangleRec({barBg.x, barBg.y, barBg.width * ratio, barBg.height}, c);
            }
        }

        int aliveCount = 0;
        for (const auto &a : aliens)
            if (a.alive)
                aliveCount++;

        const char *missionTitle = "MISSION";
        Vector2 mw = MeasureRetro(missionTitle, 22.0f);
        DrawRetro(missionTitle, px + (pw - mw.x) / 2.0f, 402.0f, 22.0f, yellow);
        DrawText(cfg->bossLevel ? "Destroy the boss!" : "Clear all aliens!",
                 px + 36, 430, 19, WHITE);
        if (cfg->bossLevel)
            DrawText(TextFormat("Boss HP: %d / %d", bossHp, bossMaxHp), px + 36, 456, 16, LIGHTGRAY);
        else
            DrawText(TextFormat("Aliens left: %d", aliveCount), px + 36, 456, 16, LIGHTGRAY);

        DrawText("Mystery ship = 500 pts", px + 24, 490, 16, LIGHTGRAY);
        DrawText("It always drops a power-up", px + 24, 512, 15, GRAY);
        DrawText("Kill aliens to make random", px + 24, 546, 15, GRAY);
        DrawText("drops fall - catch them!", px + 24, 568, 15, GRAY);
            if (coop)
            {
                DrawText("REV drops until caught", px + 24, 598, 15, GREEN);
                DrawText("Catch it to revive partner", px + 24, 615, 14, GREEN);
            }
            else
                DrawText("1UP only drops at 1 life", px + 24, 598, 15, GREEN);
            DrawText("Shield drops in L4-L5 when", px + 24, 634, 14, SKYBLUE);
            DrawText("the bunker shields are down", px + 24, 650, 14, SKYBLUE);
    }

    void Game::DrawPauseOverlay()
    {
        menu_ui::DrawPauseOverlay();
    }

    void Game::DrawIntroOverlay()
    {
        DrawRectangle(FIELD_X + 12, 12, 696, 676, Fade(bgGrey, 0.62f));
        std::string title = hiddenLoop > 0 ? TextFormat("HIDDEN LOOP %d", hiddenLoop)
                                           : TextFormat("LEVEL %02d", currentLevel);
        Vector2 tw = MeasureRetro(title.c_str(), 54.0f);
        DrawRetro(title.c_str(), FIELD_X + (FIELD_W - tw.x) / 2.0f, 286.0f, 54.0f, yellow);

        std::string sub = cfg->bossLevel
                              ? std::string("WARNING: BOSS INCOMING!")
                              : (hiddenLoop > 0
                                     ? TextFormat("LV %02d - %s", currentLevel, cfg->name)
                                     : std::string(cfg->name));
        Vector2 sw = MeasureRetro(sub.c_str(), 26.0f);
        DrawRetro(sub.c_str(), FIELD_X + (FIELD_W - sw.x) / 2.0f, 360.0f, 26.0f,
                  cfg->bossLevel ? orangeRed : WHITE);

        std::string ready = cfg->bossLevel
                                ? std::string("Brace yourself...")
                                : (hiddenLoop > 0
                                       ? TextFormat("Speed x%.2f - Get ready...", SpeedScale())
                                       : std::string("Get ready..."));
        Vector2 rw = MeasureRetro(ready.c_str(), 20.0f);
        DrawRetro(ready.c_str(), FIELD_X + (FIELD_W - rw.x) / 2.0f, 404.0f, 20.0f, LIGHTGRAY);

        if (coop)
        {
            const char *team = "2 SHIPS - SHARED SCORE";
            Vector2 tm = MeasureRetro(team, 18.0f);
            DrawRetro(team, FIELD_X + (FIELD_W - tm.x) / 2.0f, 436.0f, 18.0f, cyan);
        }
    }

    void Game::DrawEndOverlay()
    {
        DrawRectangle(FIELD_X + 12, 12, 696, 676, Fade(bgGrey, 0.62f));
        const char *text = endPhase == 1 ? "LEVEL CLEARED!" : "GAME OVER";
        Color color = endPhase == 1 ? yellow : orangeRed;
        Vector2 tw = MeasureRetro(text, 46.0f);
        DrawRetro(text, FIELD_X + (FIELD_W - tw.x) / 2.0f, 300.0f, 46.0f, color);
        if (endPhase == 2)
        {
            const char *sub = coop ? "CO-OP MISSION FAILED" : "No lives left";
            Vector2 sw = MeasureRetro(sub, 20.0f);
            DrawRetro(sub, FIELD_X + (FIELD_W - sw.x) / 2.0f, 366.0f, 20.0f, LIGHTGRAY);
        }
    }
} // namespace si
