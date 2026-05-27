// main.cpp - Bulletproof Asteroids in olcPixelGameEngine
// Compile: g++ -o my_game main.cpp -lX11 -lGL -lpthread -lpng -std=c++17 -O2 -march=native
#define OLC_PGE_APPLICATION
#include "GameEngine.h"
#include <cmath>
#include <random>
#include <vector>
#include <algorithm>
#include <array>

// ============================================================================
// UTILS: Math, RNG, Helpers (Zero-alloc fast paths where possible)
// ============================================================================
namespace util {
    struct Vec2 {
        float x = 0, y = 0;
        Vec2() = default;
        Vec2(float x_, float y_) : x(x_), y(y_) {}
        
        Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
        Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
        Vec2 operator*(float s) const { return {x * s, y * s}; }
        Vec2 operator-() const { return {-x, -y}; }
        Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
        
        float magnitude() const { return std::sqrt(x*x + y*y); }
        float magnitudeSq() const { return x*x + y*y; } // Faster for comparisons
        
        Vec2 normalized() const {
            float m = magnitude();
            return m > 0.001f ? Vec2(x/m, y/m) : Vec2(0,0);
        }
        
        Vec2 rotate(float angle) const {
            float c = std::cos(angle), s = std::sin(angle);
            return {x*c - y*s, x*s + y*c};
        }
    };

    inline bool circleCollision(const Vec2& a, float r1, const Vec2& b, float r2) {
        float dx = a.x - b.x, dy = a.y - b.y;
        float distSq = dx*dx + dy*dy;
        float radiusSum = r1 + r2;
        return distSq <= radiusSum * radiusSum;
    }

    inline Vec2 wrapPosition(const Vec2& pos, int width, int height) {
        Vec2 p = pos;
        if (p.x < 0) p.x += float(width);
        else if (p.x >= float(width)) p.x -= float(width);
        if (p.y < 0) p.y += float(height);
        else if (p.y >= float(height)) p.y -= float(height);
        return p;
    }

    class RNG {
    public:
        static RNG& instance() {
            static RNG inst;
            return inst;
        }
        float range(float min, float max) {
            return std::uniform_real_distribution<float>(min, max)(gen);
        }
        int range(int min, int max) {
            return std::uniform_int_distribution<int>(min, max)(gen);
        }
    private:
        RNG() { gen.seed(std::random_device{}()); }
        std::mt19937 gen;
    };
}

// ============================================================================
// ENTITIES: Base class + components
// ============================================================================
class Entity {
public:
    util::Vec2 position, velocity;
    float angle = 0;
    float radius = 8.0f;
    bool active = true;
    olc::Pixel color = olc::WHITE;

    virtual ~Entity() = default;
    
    virtual void update(float dt, int width, int height) {
        if (!active) return;
        position += velocity * dt;
        position = util::wrapPosition(position, width, height);
    }
    
    virtual void draw(olc::PixelGameEngine* pge) const = 0;
    
    virtual bool checkCollision(const Entity& other) const {
        if (!active || !other.active) return false;
        return util::circleCollision(position, radius, other.position, other.radius);
    }
};

// --- Particle for effects (pool-friendly) ---
class Particle : public Entity {
public:
    float lifetime = 1.0f;
    float age = 0.0f;
    olc::Pixel startColor, endColor;

    Particle() = default;
    Particle(util::Vec2 pos, util::Vec2 vel, float life, 
             olc::Pixel c1, olc::Pixel c2, float size) {
        position = pos; 
        velocity = vel; 
        lifetime = life;
        startColor = c1; 
        endColor = c2; 
        radius = size;
        active = true;
    }

    void reset(util::Vec2 pos, util::Vec2 vel, float life, 
               olc::Pixel c1, olc::Pixel c2, float size) {
        position = pos; velocity = vel; lifetime = life;
        startColor = c1; endColor = c2; radius = size;
        age = 0; active = true;
    }

    void update(float dt, int width, int height) override {
        if (!active) return;
        Entity::update(dt, width, height);
        age += dt;
        if (age >= lifetime) active = false;
    }

    void draw(olc::PixelGameEngine* pge) const override {
        if (!active) return;
        float t = age / lifetime;
        t = std::max(0.0f, std::min(1.0f, t)); // clamp
        olc::Pixel c(
            uint8_t(startColor.r + (endColor.r - startColor.r) * t),
            uint8_t(startColor.g + (endColor.g - startColor.g) * t),
            uint8_t(startColor.b + (endColor.b - startColor.b) * t)
        );
        pge->FillCircle(int(position.x), int(position.y), int(radius), c);
    }
};

// --- Asteroid Enemy ---
class Asteroid : public Entity {
public:
    enum Size { LARGE = 0, MEDIUM, SMALL, COUNT };
    Size size = LARGE;
    std::array<util::Vec2, 12> shapeVerts; // Fixed size to avoid heap alloc
    int shapeCount = 0;

    Asteroid() = default;
    
    void init(util::Vec2 pos, Size sz = LARGE) {
        position = pos;
        size = sz;
        active = true;
        
        switch(sz) {
            case LARGE:  radius = 30.0f; velocity = randomDir() * util::RNG::instance().range(20.0f, 40.0f); break;
            case MEDIUM: radius = 15.0f; velocity = randomDir() * util::RNG::instance().range(40.0f, 70.0f); break;
            case SMALL:  radius = 8.0f;  velocity = randomDir() * util::RNG::instance().range(60.0f, 100.0f); break;
            default: break;
        }
        color = olc::GREY;
        generateShape();
    }

    util::Vec2 randomDir() {
        float a = util::RNG::instance().range(0.0f, 6.28318f);
        return {std::cos(a), std::sin(a)};
    }

    void generateShape() {
        shapeCount = util::RNG::instance().range(8, 12);
        if (shapeCount > 12) shapeCount = 12;
        for (int i = 0; i < shapeCount; ++i) {
            float ang = (i / float(shapeCount)) * 6.28318f;
            float var = util::RNG::instance().range(0.7f, 1.3f);
            shapeVerts[i] = {std::cos(ang) * radius * var, std::sin(ang) * radius * var};
        }
    }

    void draw(olc::PixelGameEngine* pge) const override {
        if (!active || shapeCount < 3) return;
        for (int i = 0; i < shapeCount; ++i) {
            util::Vec2 a = position + shapeVerts[i];
            util::Vec2 b = position + shapeVerts[(i+1)%shapeCount];
            pge->DrawLine(int(a.x), int(a.y), int(b.x), int(b.y), olc::DARK_GREY);
        }
    }

    // Returns count of children spawned (0, 1, or 2)
    int split(Asteroid* outChildren, int maxChildren) {
        if (!active || maxChildren < 2) return 0;
        
        Size nextSize = (size == LARGE) ? MEDIUM : ((size == MEDIUM) ? SMALL : Size(COUNT));
        if (nextSize >= COUNT) return 0; // SMALL doesn't split
        
        int spawned = 0;
        for (int i = 0; i < 2 && spawned < maxChildren; ++i) {
            outChildren[spawned].init(position, nextSize);
            // Offset children to avoid immediate re-collision
            float offsetAng = util::RNG::instance().range(0.0f, 6.28318f);
            outChildren[spawned].position += util::Vec2(std::cos(offsetAng), std::sin(offsetAng)) * (radius * 0.5f);
            spawned++;
        }
        return spawned;
    }
};

// --- Player Ship ---
class Player : public Entity {
public:
    float thrustPower = 50.0f;
    float rotationSpeed = 3.0f;
    float fireCooldown = 0.0f;
    float fireDelay = 0.25f;
    bool thrusting = false;
    bool invincible = false;
    float invincibleTimer = 0.0f;

    Player() = default;
    
    void init(float sx, float sy) {
        position = {sx, sy};
        velocity = {0, 0};
        radius = 10.0f;
        color = olc::CYAN;
        angle = -1.5708f; // face up
        active = true;
        fireCooldown = 0;
        invincible = true;
        invincibleTimer = 2.0f; // 2 seconds of invincibility on spawn
    }

    void handleInput(olc::PixelGameEngine* pge, float dt) {
        if (!active || invincible) {
            // Still allow rotation for fun, but no thrust/fire
            if (pge->GetKey(olc::Key::LEFT).bHeld) angle -= rotationSpeed * dt;
            if (pge->GetKey(olc::Key::RIGHT).bHeld) angle += rotationSpeed * dt;
            return;
        }
        
        if (pge->GetKey(olc::Key::LEFT).bHeld) angle -= rotationSpeed * dt;
        if (pge->GetKey(olc::Key::RIGHT).bHeld) angle += rotationSpeed * dt;
        
        thrusting = pge->GetKey(olc::Key::UP).bHeld;
        if (thrusting) {
            velocity += util::Vec2(std::cos(angle), std::sin(angle)) * thrustPower * dt;
            if (velocity.magnitude() > 200.0f) 
                velocity = velocity.normalized() * 200.0f;
        } else {
            velocity = velocity * 0.99f; // slight damping
        }
        
        if (fireCooldown > 0) fireCooldown -= dt;
    }

    void update(float dt, int width, int height) override {
        if (invincible) {
            invincibleTimer -= dt;
            if (invincibleTimer <= 0) invincible = false;
        }
        Entity::update(dt, width, height);
    }

    void draw(olc::PixelGameEngine* pge) const override {
        if (!active) return;
        
        // Flash when invincible
        if (invincible && int(invincibleTimer * 10) % 2 == 0) {
            return; // skip drawing every other frame for blink effect
        }
        
        util::Vec2 fwd = util::Vec2(std::cos(angle), std::sin(angle));
        util::Vec2 right = fwd.rotate(1.5708f);
        
        // Triangle vertices in local space
        std::array<util::Vec2, 3> local = {{
            fwd * 12.0f,
            right * 8.0f - fwd * 6.0f,
            -right * 8.0f - fwd * 6.0f
        }};
        
        // Transform to world
        std::array<olc::vi2d, 3> world;
        for (int i = 0; i < 3; ++i) {
            util::Vec2 w = position + local[i];
            world[i] = {int(w.x), int(w.y)};
        }
        
        pge->FillTriangle(world[0].x, world[0].y, world[1].x, world[1].y, world[2].x, world[2].y, color);
        pge->DrawTriangle(world[0].x, world[0].y, world[1].x, world[1].y, world[2].x, world[2].y, olc::WHITE);
    }
    
    bool canFire() const {
        return active && !invincible && fireCooldown <= 0;
    }
    
    void fire(util::Vec2& outPos, util::Vec2& outVel) {
        util::Vec2 fwd = util::Vec2(std::cos(angle), std::sin(angle));
        outPos = position + fwd * 15.0f;
        outVel = fwd * 300.0f + velocity; // inherit momentum
        fireCooldown = fireDelay;
    }
};

// --- Projectile (simple struct) ---
struct Projectile {
    util::Vec2 position, velocity;
    float radius = 3.0f;
    float age = 0.0f;
    float lifetime = 1.0f;
    bool active = false;
    olc::Pixel color = olc::YELLOW;
    
    void init(util::Vec2 pos, util::Vec2 vel) {
        position = pos;
        velocity = vel;
        age = 0;
        active = true;
    }
    
    void update(float dt, int width, int height) {
        if (!active) return;
        position += velocity * dt;
        position = util::wrapPosition(position, width, height);
        age += dt;
        if (age >= lifetime) active = false;
    }
    
    void draw(olc::PixelGameEngine* pge) const {
        if (!active) return;
        pge->FillCircle(int(position.x), int(position.y), int(radius), color);
    }
    
    bool checkCollision(const util::Vec2& otherPos, float otherRadius) const {
        if (!active) return false;
        return util::circleCollision(position, radius, otherPos, otherRadius);
    }
};

// ============================================================================
// PARTICLE SYSTEM: Pre-allocated pool, zero runtime allocations
// ============================================================================
class ParticleSystem {
private:
    static constexpr int MAX_PARTICLES = 500;
    std::array<Particle, MAX_PARTICLES> pool;
    std::vector<size_t> freeIndices;
    
public:
    ParticleSystem() {
        // Initialize free list
        freeIndices.reserve(MAX_PARTICLES);
        for (int i = 0; i < MAX_PARTICLES; ++i) {
            freeIndices.push_back(i);
        }
    }
    
    // Emit particles - returns count actually emitted
    int emit(util::Vec2 pos, util::Vec2 baseVel, int count, float life, 
             olc::Pixel c1, olc::Pixel c2, float size) {
        int emitted = 0;
        for (int i = 0; i < count && !freeIndices.empty(); ++i) {
            size_t idx = freeIndices.back();
            freeIndices.pop_back();
            
            float ang = util::RNG::instance().range(0.0f, 6.28318f);
            float spd = util::RNG::instance().range(0.5f, 2.0f);
            util::Vec2 vel = baseVel + util::Vec2(std::cos(ang), std::sin(ang)) * spd;
            
            pool[idx].reset(pos, vel, life, c1, c2, size);
            emitted++;
        }
        return emitted;
    }
    
    void update(float dt, int width, int height) {
        for (size_t i = 0; i < pool.size(); ++i) {
            if (pool[i].active) {
                pool[i].update(dt, width, height);
                if (!pool[i].active) {
                    // Return to free list
                    freeIndices.push_back(i);
                }
            }
        }
    }
    
    void draw(olc::PixelGameEngine* pge) const {
        for (const auto& p : pool) {
            if (p.active) p.draw(pge);
        }
    }
    
    void clear() {
        freeIndices.clear();
        for (size_t i = 0; i < pool.size(); ++i) {
            pool[i].active = false;
            freeIndices.push_back(i);
        }
    }
};

// ============================================================================
// MAIN GAME CLASS: Bulletproof collision & state management
// ============================================================================
class AsteroidsGame : public olc::PixelGameEngine {
public:
    enum class State { MENU, PLAYING, PAUSED, GAME_OVER };

private:
    State gameState = State::MENU;
    
    // Entity pools (pre-allocated to avoid runtime new/delete)
    Player player;
    static constexpr int MAX_ASTEROIDS = 256;
    static constexpr int MAX_PROJECTILES = 128;
    std::array<Asteroid, MAX_ASTEROIDS> asteroidPool;
    std::array<Projectile, MAX_PROJECTILES> projectilePool;
    std::vector<size_t> activeAsteroids;
    std::vector<size_t> activeProjectiles;
    
    ParticleSystem particles;
    
    int score = 0;
    int lives = 3;
    int level = 1;
    float spawnTimer = 0.0f;
    float spawnInterval = 3.0f;
    std::array<util::Vec2, 100> stars; // Fixed starfield

    // Temporary buffers for collision processing (avoid alloc in hot path)
    std::vector<size_t> asteroidsToSplit;
    std::vector<size_t> asteroidsToRemove;
    std::vector<size_t> projectilesToRemove;
    std::array<Asteroid, 4> splitBuffer; // Max 2 splits * 2 children

public:
    bool OnUserCreate() override {
        // Initialize starfield
        for (int i = 0; i < 100; ++i) {
            stars[i] = {
                util::RNG::instance().range(0.0f, float(ScreenWidth())),
                util::RNG::instance().range(0.0f, float(ScreenHeight()))
            };
        }
        resetGame();
        return true;
    }

    void resetGame() {
        score = 0; 
        lives = 3; 
        level = 1;
        spawnInterval = 3.0f;
        
        player.init(float(ScreenWidth())/2.0f, float(ScreenHeight())/2.0f);
        
        // Clear pools
        activeAsteroids.clear();
        for (auto& a : asteroidPool) a.active = false;
        activeProjectiles.clear();
        for (auto& p : projectilePool) p.active = false;
        particles.clear();
        
        // Spawn initial asteroids
        spawnAsteroids(4);
        gameState = State::PLAYING;
    }

    void spawnAsteroidAt(util::Vec2 pos, Asteroid::Size size) {
        // Find free slot in pool
        for (size_t i = 0; i < asteroidPool.size(); ++i) {
            if (!asteroidPool[i].active) {
                asteroidPool[i].init(pos, size);
                activeAsteroids.push_back(i);
                return;
            }
        }
        // Pool exhausted - skip spawn (graceful degradation)
    }

    void spawnAsteroids(int count) {
        for (int i = 0; i < count; ++i) {
            util::Vec2 pos;
            // Spawn away from player
            int attempts = 0;
            do {
                pos = {
                    util::RNG::instance().range(0.0f, float(ScreenWidth())),
                    util::RNG::instance().range(0.0f, float(ScreenHeight()))
                };
                attempts++;
            } while (attempts < 50 && 
                     util::circleCollision(pos, 60.0f, player.position, player.radius + 30.0f));
            
            Asteroid::Size sz = static_cast<Asteroid::Size>(
                util::RNG::instance().range(0, int(Asteroid::Size::COUNT) - 1)
            );
            spawnAsteroidAt(pos, sz);
        }
    }

    void fireProjectile() {
        if (!player.canFire()) return;
        
        // Find free projectile slot
        for (size_t i = 0; i < projectilePool.size(); ++i) {
            if (!projectilePool[i].active) {
                util::Vec2 pos, vel;
                player.fire(pos, vel);
                projectilePool[i].init(pos, vel);
                activeProjectiles.push_back(i);
                
                // Muzzle flash particles
                particles.emit(pos, vel * 0.2f, 5, 0.2f, 
                              olc::YELLOW, olc::BLACK, 2.0f);
                return;
            }
        }
        // Pool exhausted - skip fire (graceful degradation)
    }

    void processCollisions() {
        // Clear temp buffers
        asteroidsToSplit.clear();
        asteroidsToRemove.clear();
        projectilesToRemove.clear();
        
        // Phase 1: Detect collisions (no modifications)
        for (size_t pi : activeProjectiles) {
            Projectile& proj = projectilePool[pi];
            if (!proj.active) continue;
            
            for (size_t ai : activeAsteroids) {
                Asteroid& ast = asteroidPool[ai];
                if (!ast.active) continue;
                
                if (proj.checkCollision(ast.position, ast.radius)) {
                    // Mark for removal/processing
                    projectilesToRemove.push_back(pi);
                    asteroidsToRemove.push_back(ai);
                    asteroidsToSplit.push_back(ai);
                    break; // One projectile hits one asteroid
                }
            }
        }
        
        // Player vs Asteroids (only if not invincible)
        if (player.active && !player.invincible) {
            for (size_t ai : activeAsteroids) {
                Asteroid& ast = asteroidPool[ai];
                if (!ast.active) continue;
                
                if (util::circleCollision(player.position, player.radius, 
                                         ast.position, ast.radius)) {
                    // Player hit!
                    player.active = false;
                    asteroidsToRemove.push_back(ai);
                    lives--;
                    
                    // Explosion particles
                    particles.emit(player.position, {0,0}, 40, 1.0f, 
                                  olc::Pixel(100,200,255), olc::BLACK, 4.0f);
                    
                    if (lives <= 0) {
                        gameState = State::GAME_OVER;
                    } else {
                        // Respawn player
                        player.init(float(ScreenWidth())/2.0f, float(ScreenHeight())/2.0f);
                    }
                    break; // Only one collision per frame
                }
            }
        }
        
        // Phase 2: Process results (safe modifications)
        // Remove hit projectiles
        for (size_t pi : projectilesToRemove) {
            if (pi < projectilePool.size()) {
                projectilePool[pi].active = false;
            }
        }
        
        // Process asteroid splits BEFORE removing them
        for (size_t ai : asteroidsToSplit) {
            if (ai >= asteroidPool.size()) continue;
            Asteroid& ast = asteroidPool[ai];
            if (!ast.active) continue;
            
            int spawned = ast.split(splitBuffer.data(), splitBuffer.size());
            ast.active = false; // Prevent double splitting if hit multiple times
            for (int i = 0; i < spawned; ++i) {
                spawnAsteroidAt(splitBuffer[i].position, splitBuffer[i].size);
            }
            
            // Score
            switch(ast.size) {
                case Asteroid::LARGE: score += 20; break;
                case Asteroid::MEDIUM: score += 50; break;
                case Asteroid::SMALL: score += 100; break;
                default: break;
            }
            
            // Explosion particles
            particles.emit(ast.position, {0,0}, 20, 0.6f, 
                          olc::Pixel(255,200,100), olc::BLACK, 3.0f);
        }
        
        // Remove hit asteroids
        for (size_t ai : asteroidsToRemove) {
            if (ai < asteroidPool.size()) {
                asteroidPool[ai].active = false;
            }
        }
        
        // Phase 3: Cleanup inactive from active lists (swap-erase pattern)
        auto cleanupList = [this](std::vector<size_t>& list, const auto& pool) {
            for (size_t i = 0; i < list.size(); ) {
                if (!pool[list[i]].active) {
                    list[i] = list.back();
                    list.pop_back();
                } else {
                    ++i;
                }
            }
        };
        cleanupList(activeAsteroids, asteroidPool);
        cleanupList(activeProjectiles, projectilePool);
    }

    void update(float dt) {
        if (gameState != State::PLAYING) return;
        
        // Input
        player.handleInput(this, dt);
        if (GetKey(olc::Key::SPACE).bPressed) fireProjectile();
        
        // Update entities
        player.update(dt, ScreenWidth(), ScreenHeight());
        
        for (size_t ai : activeAsteroids) {
            if (ai < asteroidPool.size()) {
                asteroidPool[ai].update(dt, ScreenWidth(), ScreenHeight());
            }
        }
        for (size_t pi : activeProjectiles) {
            if (pi < projectilePool.size()) {
                projectilePool[pi].update(dt, ScreenWidth(), ScreenHeight());
            }
        }
        particles.update(dt, ScreenWidth(), ScreenHeight());
        
        // Collision detection (two-phase, safe)
        processCollisions();
        
        // Level progression: spawn more when cleared
        if (activeAsteroids.empty()) {
            level++;
            spawnInterval = std::max(0.5f, spawnInterval - 0.3f);
            spawnAsteroids(3 + level);
        }
        
        // Periodic asteroid spawns (endless mode)
        spawnTimer += dt;
        if (spawnTimer >= spawnInterval) {
            spawnTimer = 0;
            if (activeAsteroids.size() < size_t(8 + level * 2)) {
                util::Vec2 pos;
                int attempts = 0;
                do {
                    pos = {
                        util::RNG::instance().range(0.0f, float(ScreenWidth())),
                        util::RNG::instance().range(0.0f, float(ScreenHeight()))
                    };
                    attempts++;
                } while (attempts < 30 && 
                         util::circleCollision(pos, 60.0f, player.position, player.radius + 20.0f));
                
                if (attempts < 30) {
                    Asteroid::Size sz = (util::RNG::instance().range(0,2) == 0) 
                        ? Asteroid::LARGE : Asteroid::MEDIUM;
                    spawnAsteroidAt(pos, sz);
                }
            }
        }
    }

    void draw() {
        Clear(olc::BLACK);
        
        // Starfield background
        for (const auto& s : stars) {
            Draw(int(s.x), int(s.y), olc::DARK_GREY);
        }
        
        if (gameState == State::PLAYING || gameState == State::GAME_OVER) {
            player.draw(this);
            
            for (size_t ai : activeAsteroids) {
                if (ai < asteroidPool.size() && asteroidPool[ai].active) {
                    asteroidPool[ai].draw(this);
                }
            }
            for (size_t pi : activeProjectiles) {
                if (pi < projectilePool.size() && projectilePool[pi].active) {
                    projectilePool[pi].draw(this);
                }
            }
            particles.draw(this);
            
            // HUD
            DrawString(10, 10, "Score: " + std::to_string(score), olc::WHITE, 2);
            DrawString(10, 30, "Lives: " + std::to_string(lives), olc::WHITE, 2);
            DrawString(10, 50, "Level: " + std::to_string(level), olc::WHITE, 2);
        }
        
        // Menu / Game Over overlays
        if (gameState == State::MENU) {
            DrawString(ScreenWidth()/2 - 80, ScreenHeight()/2 - 20, "ASTEROIDS", olc::CYAN, 3);
            DrawString(ScreenWidth()/2 - 100, ScreenHeight()/2 + 10, "Press SPACE to Start", olc::WHITE, 2);
            if (GetKey(olc::Key::SPACE).bPressed) resetGame();
        }
        else if (gameState == State::GAME_OVER) {
            DrawString(ScreenWidth()/2 - 60, ScreenHeight()/2 - 10, "GAME OVER", olc::RED, 3);
            DrawString(ScreenWidth()/2 - 80, ScreenHeight()/2 + 15, "Score: " + std::to_string(score), olc::WHITE, 2);
            DrawString(ScreenWidth()/2 - 100, ScreenHeight()/2 + 35, "Press R to Restart", olc::WHITE, 2);
            if (GetKey(olc::Key::R).bPressed) resetGame();
        }
        else if (gameState == State::PAUSED) {
            DrawString(ScreenWidth()/2 - 40, ScreenHeight()/2, "PAUSED", olc::YELLOW, 3);
        }
        
        // Pause toggle
        if (GetKey(olc::Key::ESCAPE).bPressed) {
            gameState = (gameState == State::PLAYING) ? State::PAUSED : State::PLAYING;
        }
    }

    bool OnUserUpdate(float fElapsedTime) override {
        update(fElapsedTime);
        draw();
        return true;
    }
};

// ============================================================================
// ENTRY POINT
// ============================================================================
int main() {
    AsteroidsGame game;
    if (game.Construct(640, 480, 2, 2)) {
        game.Start();
    }
    return 0;
}
