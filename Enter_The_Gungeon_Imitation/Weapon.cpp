#include "Weapon.h"
#include "Game.h"
#include <algorithm>
#include <cmath>

Weapon::Weapon(const WeaponProfile& p, SDL_Renderer* ren)
    : GameObject(p.gunTexture, ren, 0, 0, p.gunKeyR, p.gunKeyG, p.gunKeyB)
    , profile(p)
    , angle(0.0)
    , ammoInMag(0)
    , reserveAmmo(0)
    , isReloading(false)
    , reloadStartTime(0)
{
    width = profile.gunSrc.w;
    height = profile.gunSrc.h;
    srcRect = profile.gunSrc;

    if (profile.infiniteAmmo) {
        // ★ 수정: 무한 탄약이어도 탄창 안의 총알(16발)은 정해진 대로 가집니다.
        ammoInMag = profile.magazineSize;
        reserveAmmo = 999; // 표시용 또는 무의미한 숫자
    }
    else {
        ammoInMag = profile.magazineSize;
        reserveAmmo = std::min(profile.startingReserve, profile.maxReserveAmmo);
    }

    pivot.x = 0;
    pivot.y = (height * profile.gunRenderScale) / 2;
}

void Weapon::UpdateReload() {
    if (!isReloading) return;

    // 무한 탄약이라고 즉시 취소하는 로직 삭제 (장전 시간을 기다려야 함!)
    if (SDL_GetTicks() < reloadStartTime + static_cast<Uint32>(profile.reloadTimeMs)) return;

    const int need = profile.magazineSize - ammoInMag;

    // ★ 수정: 예비 탄약이 무한이라면 무조건 16발을 꽉 채워줍니다.
    if (profile.infiniteAmmo) {
        ammoInMag += need;
    }
    else {
        const int take = std::min(need, reserveAmmo);
        ammoInMag += take;
        reserveAmmo -= take;
    }
    isReloading = false;
}

void Weapon::TryBeginReload() {
    if (isReloading) return;
    if (ammoInMag >= profile.magazineSize) return;

    // ★ 수정: 일반 총기인데 예비 탄약이 없으면 장전 불가 (무한 무기는 프리패스)
    if (!profile.infiniteAmmo && reserveAmmo <= 0) return;

    isReloading = true;
    reloadStartTime = SDL_GetTicks();
}

bool Weapon::TryConsumeShot() {
    UpdateReload();

    if (isReloading) return false;

    // ★ 수정: 이 부분이 삭제되었습니다. 무한 탄약이어도 총알을 소모해야 함!
    // if (profile.infiniteAmmo) return true; 

    if (ammoInMag <= 0) {
        TryBeginReload();
        return false;
    }

    ammoInMag--;
    if (ammoInMag <= 0) TryBeginReload();
    return true;
}

void Weapon::AddReserveAmmo(int amount) {
    if (profile.infiniteAmmo || amount <= 0) return;
    reserveAmmo = std::min(profile.maxReserveAmmo, reserveAmmo + amount);
}

void Weapon::UpdatePositionAndAngle(Vector2D holderCenter, Vector2D targetPos) {
    position.x = holderCenter.x - 16;
    position.y = holderCenter.y + 10;

    destRect.x = (int)position.x;
    destRect.y = (int)position.y;
    destRect.w = width * profile.gunRenderScale;
    destRect.h = height * profile.gunRenderScale;

    const float dx = targetPos.x - position.x;
    const float dy = targetPos.y - position.y;
    angle = atan2(dy, dx) * (180.0 / M_PI);

    if (targetPos.x < position.x) flip = SDL_FLIP_VERTICAL;
    else flip = SDL_FLIP_NONE;
}

void Weapon::Render(SDL_Renderer* ren) {
    SDL_Rect renderRect = destRect;
    renderRect.x -= Game::camera.x;
    renderRect.y -= Game::camera.y;

    double renderAngle = angle;
    SDL_Rect currentSrc = srcRect;
    SDL_Point currentPivot = pivot;

    if (isReloading && profile.reloadTimeMs > 0) {
        float progress = (SDL_GetTicks() - reloadStartTime) / (float)profile.reloadTimeMs;
        if (progress > 1.0f) progress = 1.0f;

        // -------------------------------------------------------------
        // ★ 수정 1: 반동(내려가는) 효과 줄이기 
        // 15.0f로 너무 깊이 내려가던 값을 3.0f~5.0f로 대폭 줄이거나 0으로 만드세요!
        // -------------------------------------------------------------
        float dipAmount = static_cast<float>(std::sin(progress * M_PI) * 3.0);
        renderRect.y += (int)dipAmount;

        // 1. 프로필에 장전 애니메이션이 있다면?
        if (profile.hasReloadAnim && profile.reloadFrameCount > 0) {
            int frameIndex = (int)(progress * profile.reloadFrameCount);
            if (frameIndex >= profile.reloadFrameCount) frameIndex = profile.reloadFrameCount - 1;

            currentSrc = profile.reloadFrames[frameIndex];

            // -------------------------------------------------------------
            // ★ 수정 2: 프레임 높이가 커질 때 쏠림 방지 (중앙 정렬 보정)
            // -------------------------------------------------------------
            int defaultHeight = srcRect.h * profile.gunRenderScale;    // 원래 높이 (6 * 3 = 18)
            int currentHeight = currentSrc.h * profile.gunRenderScale; // 현재 높이 (최대 21 * 3 = 63)
            int heightDiff = currentHeight - defaultHeight;            // 커진 만큼의 차이

            renderRect.w = currentSrc.w * profile.gunRenderScale;
            renderRect.h = currentHeight;

            // 핵심: 커진 높이의 절반만큼 Y좌표를 위로 빼서(올려서) 총이 아래로 길어지는 것을 막습니다!
            renderRect.y -= (heightDiff / 2);

            currentPivot.y = renderRect.h / 2;
        }
        else {
            if (flip == SDL_FLIP_VERTICAL) {
                renderAngle -= (360.0 * progress);
            }
            else {
                renderAngle += (360.0 * progress);
            }
        }
    }

    // 최종 그리기
    SDL_RenderCopyEx(ren, objTexture, &currentSrc, &renderRect, renderAngle, &currentPivot, flip);

    // -------------------------------------------------------------
    // ★ 장전 게이지 바 (시각적 피드백 유지)
    // -------------------------------------------------------------
    if (isReloading && profile.reloadTimeMs > 0) {
        float progress = (SDL_GetTicks() - reloadStartTime) / (float)profile.reloadTimeMs;
        if (progress > 1.0f) progress = 1.0f;

        int barWidth = 40;
        int barHeight = 6;

        // ★ 핵심 해결 2: 장전 바가 무조건 총기의 '정중앙' 위에 예쁘게 뜨도록 X좌표 보정!
        int barX = renderRect.x + (renderRect.w / 2) - (barWidth / 2);
        int barY = renderRect.y - 15;

        SDL_Rect bgRect = { barX, barY, barWidth, barHeight };
        SDL_Rect fgRect = { barX, barY, (int)(barWidth * progress), barHeight };

        // 바탕색 (어두운 회색)
        SDL_SetRenderDrawColor(ren, 50, 50, 50, 200);
        SDL_RenderFillRect(ren, &bgRect);

        // 차오르는 색 (건전 스타일 노란색)
        SDL_SetRenderDrawColor(ren, 255, 180, 0, 255);
        SDL_RenderFillRect(ren, &fgRect);

        // ★ 핵심 해결 3: 다른 것들이 노란색으로 물들지 않도록 붓 색깔을 흰색으로 복구!
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    }
}

void Weapon::RenderUI(SDL_Renderer* ren, int screenX, int screenY) {
    // UI용으로 크기를 적당히 뻥튀기합니다 (예: 원본의 4배)
    SDL_Rect uiDest = { screenX, screenY, width * 4, height * 4 };

    // ★ 핵심: Game::camera.x, y 를 빼지 않습니다!
    SDL_RenderCopy(ren, objTexture, &srcRect, &uiDest);
}
