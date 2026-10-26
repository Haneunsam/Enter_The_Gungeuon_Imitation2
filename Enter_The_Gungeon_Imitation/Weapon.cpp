#include "GameClock.h"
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
        // 무한 탄약은 예비 탄약에만 적용하며 탄창은 프로필 크기로 제한
        ammoInMag = profile.magazineSize;
        reserveAmmo = 999; // 무한 예비 탄약용 값 (실제 장전·UI 수량에는 사용하지 않음)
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

    // 무한 예비 탄약 무기도 장전 시간이 지난 뒤 탄창 보충
    if (GameClock::Now() < reloadStartTime + static_cast<Uint32>(profile.reloadTimeMs)) return;

    const int need = profile.magazineSize - ammoInMag;

    // 무한 예비 탄약은 차감 없이 프로필의 탄창 크기까지 보충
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

    // 유한 탄약 무기는 예비 탄약이 있을 때만 장전 시작
    if (!profile.infiniteAmmo && reserveAmmo <= 0) return;

    isReloading = true;
    reloadStartTime = GameClock::Now();
}

bool Weapon::TryConsumeShot() {
    UpdateReload();

    if (isReloading) return false;

    // 모든 무기는 탄창을 소모하며, 비면 자동 장전 시작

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
        float progress = (GameClock::Now() - reloadStartTime) / (float)profile.reloadTimeMs;
        if (progress > 1.0f) progress = 1.0f;

        // 장전 중 총을 최대 3픽셀 내렸다가 원래 위치로 복귀
        float dipAmount = static_cast<float>(std::sin(progress * M_PI) * 3.0);
        renderRect.y += (int)dipAmount;

        // 전용 장전 프레임이 있으면 진행률에 맞춰 선택
        if (profile.hasReloadAnim && profile.reloadFrameCount > 0) {
            int frameIndex = (int)(progress * profile.reloadFrameCount);
            if (frameIndex >= profile.reloadFrameCount) frameIndex = profile.reloadFrameCount - 1;

            currentSrc = profile.reloadFrames[frameIndex];

            // 프레임 높이가 달라도 총의 세로 중심과 회전 중심 유지
            int defaultHeight = srcRect.h * profile.gunRenderScale;
            int currentHeight = currentSrc.h * profile.gunRenderScale;
            int heightDiff = currentHeight - defaultHeight;

            renderRect.w = currentSrc.w * profile.gunRenderScale;
            renderRect.h = currentHeight;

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

    // 총 위에 장전 진행률 표시
    if (isReloading && profile.reloadTimeMs > 0) {
        float progress = (GameClock::Now() - reloadStartTime) / (float)profile.reloadTimeMs;
        if (progress > 1.0f) progress = 1.0f;

        int barWidth = 40;
        int barHeight = 6;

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

        // 다음 렌더링에 영향을 주지 않도록 그리기 색상 복구
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    }
}

void Weapon::RenderUI(SDL_Renderer* ren, int screenX, int screenY) {
    // UI 무기 아이콘은 원본 크기의 4배로 표시
    SDL_Rect uiDest = { screenX, screenY, width * 4, height * 4 };

    // UI는 화면 좌표를 사용하므로 카메라 오프셋을 적용하지 않음
    SDL_RenderCopy(ren, objTexture, &srcRect, &uiDest);
}
