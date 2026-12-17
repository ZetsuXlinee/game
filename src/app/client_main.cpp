#include "core/config.hpp"
#include "sim/match.hpp"
#include <SDL.h>
#include <algorithm>
#include <cmath>

namespace {
constexpr int kWindowW = 1280;
constexpr int kWindowH = 720;
constexpr float kScale = 0.25f; // pixels per metre

void drawCircle(SDL_Renderer* r, float cx, float cy, float radius, int segments) {
    float px = cx + radius;
    float py = cy;
    for (int i = 1; i <= segments; ++i) {
        const float a = (float)i / (float)segments * 6.2831853f;
        const float nx = cx + std::cos(a) * radius;
        const float ny = cy + std::sin(a) * radius;
        SDL_RenderDrawLine(r, (int)px, (int)py, (int)nx, (int)ny);
        px = nx;
        py = ny;
    }
}
} // namespace

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("ZERO ISLE - debug client",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, kWindowW, kWindowH, SDL_WINDOW_SHOWN);
    if (!window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    iz::MatchConfig cfg;
    iz::Match match(cfg);
    match.init();

    const float dt = 1.f / (float)cfg.tickRate;
    float accumulator = 0.f;
    Uint32 last = SDL_GetTicks();
    bool running = true;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (ev.key.keysym.sym == SDLK_r) {
                    match.init();
                    accumulator = 0.f;
                }
            }
        }

        const Uint32 now = SDL_GetTicks();
        float frame = (float)(now - last) / 1000.f;
        last = now;
        if (frame > 0.25f) frame = 0.25f;

        if (!match.finished()) {
            accumulator += frame;
            int guard = 0;
            while (accumulator >= dt && guard++ < 8) {
                match.tick();
                accumulator -= dt;
            }
        }

        const iz::Player* local = match.playerById(0);
        const iz::Vec2 cam = local ? local->pos : iz::Vec2{ 0.f, 0.f };
        auto toScreen = [&](const iz::Vec2& w) {
            return iz::Vec2{ (w.x - cam.x) * kScale + kWindowW * 0.5f,
                             (w.y - cam.y) * kScale + kWindowH * 0.5f };
        };

        SDL_SetRenderDrawColor(renderer, 18, 20, 24, 255);
        SDL_RenderClear(renderer);

        // loot
        SDL_SetRenderDrawColor(renderer, 90, 90, 90, 255);
        for (const auto& l : match.loot) {
            if (l.taken) continue;
            const iz::Vec2 s = toScreen(l.pos);
            SDL_Rect r{ (int)s.x, (int)s.y, 2, 2 };
            SDL_RenderFillRect(renderer, &r);
        }

        // vehicles
        SDL_SetRenderDrawColor(renderer, 200, 170, 60, 255);
        for (const auto& v : match.vehicles) {
            const iz::Vec2 s = toScreen(v.pos);
            SDL_Rect r{ (int)s.x - 4, (int)s.y - 3, 8, 6 };
            SDL_RenderFillRect(renderer, &r);
        }

        // zone border
        SDL_SetRenderDrawColor(renderer, 80, 160, 255, 255);
        const iz::Vec2 zc = toScreen(match.zone.center());
        drawCircle(renderer, zc.x, zc.y, match.zone.radius() * kScale, 96);

        // players
        for (const auto& p : match.players) {
            if (p.state != iz::PlayerState::Alive) continue;
            const iz::Vec2 s = toScreen(p.pos);
            if (p.id == 0) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            } else {
                const Uint8 r = (Uint8)((p.team * 67u) % 255u);
                const Uint8 g = (Uint8)((p.team * 131u) % 255u);
                const Uint8 b = (Uint8)((p.team * 197u) % 255u);
                SDL_SetRenderDrawColor(renderer, r, g, b, 255);
            }
            SDL_Rect pr{ (int)s.x - 3, (int)s.y - 3, 6, 6 };
            SDL_RenderFillRect(renderer, &pr);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(1);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
