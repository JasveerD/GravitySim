#include <iostream>
#include <algorithm>
#include <memory>
#include <vector>
#include "raylib.h"
#include "raymath.h"

int WIDTH  = 1200;
int HEIGHT = 750;
float BIG_G = 1.0f; // gravitational constant

// trail point: position + age
struct TrailPoint {
    Vector2 pos;
    float alpha; // 255 -> 0
};

struct Particle {
    // fields
    Vector2 pos, vel, acc; // position, velocity, acceleration
    float radius, mass;
    Color color;
    bool is_active = true;
    bool is_sun    = false;
    float fixed_radius = 0.0f; // used by suns to keep radius constant
    std::vector<TrailPoint> trail;

    Particle(Vector2 pos, Vector2 vel, Vector2 acc, float radius, float mass, Color color)
        : pos(pos), vel(vel), acc(acc), radius(radius), mass(mass), color(color) {}

    void drawGlow(float r, Color c, int layers) {
		for (int i = layers; i >= 1; i--) {
			Color gc = c;
			gc.a = (unsigned char)(6 * i); // much lower alpha per layer
			float glowRadius = r + (float)(layers - i + 1) * 1.5f;
			DrawCircleV(pos, glowRadius, gc);
		}
		// bright inner halo
		Color innerGlow = c;
		innerGlow.a = 60;
		DrawCircleV(pos, r * 1.4f, innerGlow);
		// solid core
		DrawCircleV(pos, r, c);
}

    void draw() {
        if (!is_active) return;

        // draw trail
        for (auto& tp : trail) {
            Color tc = color;
            tc.a = (unsigned char)tp.alpha;
            DrawCircleV(tp.pos, radius * 0.4f, tc);
        }

        if (is_sun) {
            drawGlow(fixed_radius, color, 16);
        } else {
            DrawCircleV(pos, radius, color);
        }
    }

    virtual void applyVel() {
        if (!is_active) return;
        // add current pos to trail before moving
        trail.push_back({pos, 180.0f});
        if (trail.size() > 25) trail.erase(trail.begin()); // max trail length

        // fade trail
        for (auto& tp : trail) tp.alpha -= 10.0f;
        trail.erase(std::remove_if(trail.begin(), trail.end(),
            [](const TrailPoint& tp){ return tp.alpha <= 0; }), trail.end());

        pos = Vector2Add(pos, vel);
    }

    virtual ~Particle() {}
};

struct Sun : public Particle {
    Sun() : Particle({0,0}, {0,0}, {0,0}, 0.0f, 0.0f, WHITE) {
        is_sun = true;
    }
    void applyVel() override {} // suns don't move
};

void applyGravity(Particle& a, Particle& b) { // apply to particle a
    if (!a.is_active || !b.is_active) return;
    Vector2 direction = Vector2Subtract(b.pos, a.pos); // calculate direction of force
    float distSq = Vector2LengthSqr(direction);        // calculate distance squared
    if (distSq < 10.0f) distSq = 10.0f;
    // calculate magnitude
    float forceMag = BIG_G * a.mass * b.mass / distSq;
    Vector2 force = Vector2Scale(Vector2Normalize(direction), forceMag);
    Vector2 acceleration = Vector2Scale(force, 1.0f / a.mass);
    a.vel = Vector2Add(a.vel, acceleration);
}

bool is_colliding(Particle& a, Particle& b) {
    return CheckCollisionCircles(a.pos, a.radius, b.pos, b.radius);
}

void combine(Particle& a, Particle& b) {
    Particle& larger  = a.mass >= b.mass ? a : b;
    Particle& smaller = a.mass >= b.mass ? b : a;

    float totalMass   = a.mass + b.mass;
    // if larger is a sun, keep its fixed radius; otherwise grow normally
    float totalRadius = larger.is_sun
        ? larger.fixed_radius
        : 0.15f * smaller.radius + larger.radius;

    // conservation of momentum: v = (m1*v1 + m2*v2) / (m1+m2)
    Vector2 momentum = Vector2Add(
        Vector2Scale(a.vel, a.mass),
        Vector2Scale(b.vel, b.mass)
    );
    // suns don't inherit momentum — they stay still
    Vector2 newVel = larger.is_sun ? larger.vel : Vector2Scale(momentum, 1.0f / totalMass);

    larger.mass   = totalMass;
    larger.radius = totalRadius;
    larger.vel    = newVel;
    smaller.is_active = false;
}

void drawGrid() {
    Color gridColor = {255, 255, 255, 15}; // very faint white
    int spacing = 50;
    for (int x = 0; x < WIDTH; x += spacing)
        DrawLine(x, 0, x, HEIGHT, gridColor);
    for (int y = 0; y < HEIGHT; y += spacing)
        DrawLine(0, y, WIDTH, y, gridColor);
}

int main() {
    std::cout << "Test\n";
    SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    // create window context
    InitWindow(WIDTH, HEIGHT, "Planets");
    SetTargetFPS(60);

    std::vector<std::unique_ptr<Particle>> particles;

    for (int i = 0; i < 1000; i++) {
        particles.push_back(std::make_unique<Particle>(Particle{
            {(float)GetRandomValue(0, WIDTH), (float)GetRandomValue(0, HEIGHT)}, // giving random pos
            {(float)GetRandomValue(-1, 1),    (float)GetRandomValue(-1, 1)},     // giving random vel
            {0, 0},  // acc = 0
            1.0f,    // radius
            1.0f,    // mass
            RED
        }));
    }

    // anchor or sun 1
    auto sun1 = std::make_unique<Sun>();
    sun1->pos          = {WIDTH * 0.25f, (float)HEIGHT / 2};
    sun1->vel          = {0, 0};
    sun1->acc          = {0, 0};
    sun1->radius       = 12.0f;
    sun1->fixed_radius = 12.0f;
    sun1->mass         = 1000.0f;
    sun1->color        = YELLOW;
    particles.push_back(std::move(sun1));

    // anchor or sun 2
    auto sun2 = std::make_unique<Sun>();
    sun2->pos          = {WIDTH * 0.75f, (float)HEIGHT / 2};
    sun2->vel          = {0, 0};
    sun2->acc          = {0, 0};
    sun2->radius       = 10.0f;
    sun2->fixed_radius = 10.0f;
    sun2->mass         = 800.0f;
    sun2->color        = {100, 180, 255, 255}; // soft blue
    particles.push_back(std::move(sun2));

    // mouse spawn state
    bool isDragging  = false;
    Vector2 dragStart = {0, 0};

    while (!WindowShouldClose()) {
        // -- mouse input --
        Vector2 mousePos = GetMousePosition();

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            isDragging = true;
            dragStart  = mousePos;
        }

        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && isDragging) {
            isDragging = false;
            // velocity = drag vector scaled down
            Vector2 dragVel = Vector2Scale(Vector2Subtract(mousePos, dragStart), 0.05f);
            particles.push_back(std::make_unique<Particle>(Particle{
                dragStart,
                dragVel,
                {0, 0},
                2.0f,
                2.0f,
                GREEN
            }));
        }

        BeginDrawing();
        ClearBackground({8, 8, 18, 255}); // deep dark blue-black

        drawGrid();

        // draw drag preview
        if (isDragging) {
            DrawLineV(dragStart, mousePos, {255, 255, 255, 80});
            DrawCircleV(dragStart, 3.0f, GREEN);
            Vector2 dragVel = Vector2Scale(Vector2Subtract(mousePos, dragStart), 0.05f);
            Vector2 velEnd  = Vector2Add(dragStart, Vector2Scale(dragVel, 20.0f));
            DrawLineV(dragStart, velEnd, GREEN);
        }

        for (int i = 0; i < (int)particles.size(); i++) {
            for (int j = i + 1; j < (int)particles.size(); j++) {
                if (!particles[i]->is_active || !particles[j]->is_active) continue;
                if (is_colliding(*particles[i], *particles[j])) {
                    combine(*particles[i], *particles[j]);
                    continue;
                }
                applyGravity(*particles[i], *particles[j]);
                applyGravity(*particles[j], *particles[i]);
            }
        }

        for (auto& p : particles) {
            p->draw();
            p->applyVel();
        }

        particles.erase(
            std::remove_if(particles.begin(), particles.end(),
                [](const std::unique_ptr<Particle>& p) { return !p->is_active; }),
            particles.end()
        );

        DrawFPS(0, 0);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
