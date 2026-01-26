#include <stdio.h>
#include <math.h>

#define DISTANCE_TO_COLLIDE 2300

typedef struct { float x,y; char isExploding; char inTunnel; char color; } Ball;
typedef struct { Ball balls[256]; int len; } BallChain;
typedef struct { float x,y; char color; } Bullet;

int Bullet_IsColliding(Bullet* bullet, Ball* ball) {
    float dx = bullet->x - ball->x;
    float dy = bullet->y - ball->y;
    float dist = dx*dx + dy*dy;
    return dist < DISTANCE_TO_COLLIDE ? 1 : 0;
}

int Bullet_IsCollidingWithGap(Bullet* bullet, BallChain* ballChain) {
    const float GAP_COLLIDE_DIST = DISTANCE_TO_COLLIDE / 4.0f;

    for (int i = 0; i < ballChain->len - 1; i++) {
        Ball* b1 = &ballChain->balls[i];
        Ball* b2 = &ballChain->balls[i+1];

        if (b1->isExploding || b2->isExploding || b1->inTunnel || b2->inTunnel)
            continue;

        if (Bullet_IsColliding(bullet, b1) || Bullet_IsColliding(bullet, b2))
            continue;

        float mx = (b1->x + b2->x) * 0.5f;
        float my = (b1->y + b2->y) * 0.5f;

        float dx = bullet->x - mx;
        float dy = bullet->y - my;
        float dist = dx*dx + dy*dy;
        if (dist < GAP_COLLIDE_DIST)
            return i + 1;
    }
    return -1;
}

void run_case(const char* name, BallChain* chain, Bullet* b) {
    int gap = Bullet_IsCollidingWithGap(b, chain);
    int coll0 = Bullet_IsColliding(b, &chain->balls[0]);
    int coll1 = (chain->len>1) ? Bullet_IsColliding(b, &chain->balls[1]) : 0;
    printf("%s\n", name);
    printf("  bullet=(%f,%f) color=%d\n", b->x, b->y, b->color);
    printf("  coll with ball0=%d ball1=%d gapIdx=%d\n", coll0, coll1, gap);
    /* Return values are reported via globals if needed; assertions handled by caller */
}

int expect(int actual, int expected, const char* caseName) {
    if (actual != expected) {
        printf("ASSERT FAIL (%s): actual=%d expected=%d\n", caseName, actual, expected);
        return 1;
    }
    return 0;
}

int main(void) {
    BallChain chain = {0};
    chain.len = 2;
    // place balls far enough so midpoint isn't within ball-collision threshold
    chain.balls[0].x = 100.0f; chain.balls[0].y = 100.0f; chain.balls[0].isExploding = 0; chain.balls[0].inTunnel = 0; chain.balls[0].color = 1;
    chain.balls[1].x = 320.0f; chain.balls[1].y = 100.0f; chain.balls[1].isExploding = 0; chain.balls[1].inTunnel = 0; chain.balls[1].color = 2;

    Bullet b;

    // Case: middle ball exploding -> gap should be ignored
    chain.balls[0].isExploding = 0;
    chain.balls[1].isExploding = 1;
    b.x = 210.0f; b.y = 100.0f; run_case("midpoint but ball1 exploding (expected none)", &chain, &b);
    int failures = 0;
    int gap = Bullet_IsCollidingWithGap(&b, &chain);
    failures += expect(gap, -1, "midpoint but ball1 exploding (gap)");

    // Case: middle ball in tunnel -> gap should be ignored
    chain.balls[1].isExploding = 0;
    chain.balls[1].inTunnel = 1;
    b.x = 210.0f; b.y = 100.0f; run_case("midpoint but ball1 inTunnel (expected none)", &chain, &b);
    gap = Bullet_IsCollidingWithGap(&b, &chain);
    failures += expect(gap, -1, "midpoint but ball1 inTunnel (gap)");

    /* reset tunnel flag for next tests */
    chain.balls[1].inTunnel = 0;

    // Bullet exactly in midpoint -> should detect gap
    b.x = 210.0f; b.y = 100.0f; b.color = 3;
    run_case("midpoint (expected gap)", &chain, &b);
    gap = Bullet_IsCollidingWithGap(&b, &chain);
    failures += expect(gap, 1, "midpoint (gap)");

    // Bullet slightly off midpoint but within threshold -> gap
    b.x = 212.0f; b.y = 102.0f; run_case("near midpoint (expected gap)", &chain, &b);
    gap = Bullet_IsCollidingWithGap(&b, &chain);
    failures += expect(gap, 1, "near midpoint (gap)");

    // Bullet close to ball0 -> collision with ball0, not gap
    b.x = 105.0f; b.y = 100.0f; run_case("near ball0 (expected coll0)", &chain, &b);
    int coll0 = Bullet_IsColliding(&b, &chain.balls[0]);
    failures += expect(coll0, 1, "near ball0 (coll0)");

    // Bullet far away -> no coll, no gap
    b.x = 300.0f; b.y = 300.0f; run_case("far away (expected none)", &chain, &b);
    gap = Bullet_IsCollidingWithGap(&b, &chain);
    failures += expect(gap, -1, "far away (gap)");

    // Add a third ball and test between ball1 and ball2
    chain.balls[2].x = 540.0f; chain.balls[2].y = 100.0f; chain.balls[2].isExploding = 0; chain.balls[2].inTunnel = 0; chain.balls[2].color = 4;
    chain.len = 3;
    b.x = 430.0f; b.y = 100.0f; run_case("between ball1 and ball2 (expected gap idx=2)", &chain, &b);
    gap = Bullet_IsCollidingWithGap(&b, &chain);
    failures += expect(gap, 2, "between ball1 and ball2 (gap)");

    if (failures) {
        printf("%d test(s) failed\n", failures);
        return 1;
    }
    printf("All tests passed\n");
    return 0;
}
