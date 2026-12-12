#include "CoinHUD.h"
#include "Resource/Sprite/Sprite.h"
#include "Resource/Sprite/SpriteCommon.h"
#include "Graphics/TextureManager.h"
#include "Graphics/CameraManager.h"
#include "Core/Utility/ParameterManager.h"
#include "Core/Utility/TransformFunctions.h"
#include "Game2D/Player/Player2D.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "Core/TimeManager.h"
#include "Core/MathConstants.h"

void CoinHUD::Initialize(SpriteCommon* spriteCommon) {
    spriteCommon_ = spriteCommon;
    if (!spriteCommon) return;

    coinTextureHandle_ = TextureManager::GetInstance()->Load("resources/Sprite/Original/UI/coin.png");
    numbersTextureHandle_ = TextureManager::GetInstance()->Load("resources/Sprite/Original/UI/numbers.png");

    coinSprite_ = std::make_unique<Sprite>();
    coinSprite_->Initialize(spriteCommon, coinTextureHandle_);
    coinSprite_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });

    numberSprites_.clear();
    for (int i = 0; i < 16; ++i) {
        auto numSprite = std::make_unique<Sprite>();
        numSprite->Initialize(spriteCommon, numbersTextureHandle_);
        numSprite->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
        numberSprites_.push_back(std::move(numSprite));
    }

    coinPopAnimTimer_ = 0.0f;
    currentAlpha_ = 1.0f;
    lastCollectedCoins_ = 0;
    currentCollectedCoins_ = 0;
    currentTotalCoins_ = 0;
}

void CoinHUD::Reset() {
    coinPopAnimTimer_ = 0.0f;
    currentAlpha_ = 1.0f;
    lastCollectedCoins_ = 0;
    currentCollectedCoins_ = 0;
    currentTotalCoins_ = 0;
}

void CoinHUD::SetCoinCounts(int collectedCoins, int totalCoins) {
    currentCollectedCoins_ = collectedCoins;
    currentTotalCoins_ = totalCoins;
    if (collectedCoins > lastCollectedCoins_) {
        coinPopAnimTimer_ = 0.35f;
    }
    lastCollectedCoins_ = collectedCoins;
}
void CoinHUD::Update() {
    float deltaTime = TimeManager::GetInstance().GetDeltaTime();
    if (coinPopAnimTimer_ > 0.0f) {
        coinPopAnimTimer_ -= deltaTime;
        if (coinPopAnimTimer_ < 0.0f) {
            coinPopAnimTimer_ = 0.0f;
        }
    }

    // プレイヤーとコインUIの重なり判定（重なったらUIを薄くする）
    bool isOverlapping = false;
    if (player_ && spriteCommon_ && currentTotalCoins_ > 0) {
        auto* cameraMgr = CameraManager::GetInstance();
        const Vector3& worldPos = player_->GetPosition();
        const Matrix4x4 vp = TransformFunctions::Multiply(cameraMgr->GetViewMatrix(), cameraMgr->GetProjectionMatrix());
        const float cx = worldPos.x * vp.m[0][0] + worldPos.y * vp.m[1][0] + worldPos.z * vp.m[2][0] + vp.m[3][0];
        const float cy = worldPos.x * vp.m[0][1] + worldPos.y * vp.m[1][1] + worldPos.z * vp.m[2][1] + vp.m[3][1];
        const float cw = worldPos.x * vp.m[0][3] + worldPos.y * vp.m[1][3] + worldPos.z * vp.m[2][3] + vp.m[3][3];

        if (cw > 0.0001f) {
            const float ndcX = cx / cw;
            const float ndcY = cy / cw;
            const Matrix4x4 spriteVP = TransformFunctions::Multiply(spriteCommon_->GetViewMatrix(), spriteCommon_->GetProjectionMatrix());
            const Matrix4x4 invSpriteVP = TransformFunctions::Inverse(spriteVP);
            const float sw = ndcX * invSpriteVP.m[0][3] + ndcY * invSpriteVP.m[1][3] + invSpriteVP.m[3][3];
            if (std::abs(sw) > 0.0001f) {
                const float screenX = (ndcX * invSpriteVP.m[0][0] + ndcY * invSpriteVP.m[1][0] + invSpriteVP.m[3][0]) / sw;
                const float screenY = (ndcX * invSpriteVP.m[0][1] + ndcY * invSpriteVP.m[1][1] + invSpriteVP.m[3][1]) / sw;

                const float baseX = ParameterManager::GetInstance()->GetValue("CoinUI", "posX", 40.0f);
                const float baseY = ParameterManager::GetInstance()->GetValue("CoinUI", "posY", 35.0f);
                const float iconSize = ParameterManager::GetInstance()->GetValue("CoinUI", "iconSize", 44.0f);
                const float charW = ParameterManager::GetInstance()->GetValue("CoinUI", "charWidth", 24.0f);
                const float charH = ParameterManager::GetInstance()->GetValue("CoinUI", "charHeight", 32.0f);
                const float spacing = ParameterManager::GetInstance()->GetValue("CoinUI", "spacing", 2.0f);

                const std::string text = std::to_string(currentCollectedCoins_) + "/" + std::to_string(currentTotalCoins_);
                const float textWidth = static_cast<float>(text.size()) * (charW + spacing);
                const float uiWidth = iconSize + 12.0f + textWidth;
                const float uiHeight = (std::max)(iconSize, charH);

                // プレイヤーの描画サイズ分ゆとりを持たせて判定
                constexpr float kPlayerMargin = 38.0f;
                if (screenX >= (baseX - kPlayerMargin) && screenX <= (baseX + uiWidth + kPlayerMargin) &&
                    screenY >= (baseY - kPlayerMargin) && screenY <= (baseY + uiHeight + kPlayerMargin)) {
                    isOverlapping = true;
                }
            }
        }
    }

    const float targetAlpha = isOverlapping ? 0.25f : 1.0f;
    const float blend = (std::min)(1.0f, deltaTime * 10.0f);
    currentAlpha_ += (targetAlpha - currentAlpha_) * blend;
}

void CoinHUD::Draw() {
    if (!coinSprite_ || currentTotalCoins_ <= 0) return;

    std::string text = std::to_string(currentCollectedCoins_) + "/" + std::to_string(currentTotalCoins_);

    float baseX = ParameterManager::GetInstance()->GetValue("CoinUI", "posX", 40.0f);
    float baseY = ParameterManager::GetInstance()->GetValue("CoinUI", "posY", 35.0f);
    float iconSize = ParameterManager::GetInstance()->GetValue("CoinUI", "iconSize", 44.0f);
    float charW = ParameterManager::GetInstance()->GetValue("CoinUI", "charWidth", 24.0f);
    float charH = ParameterManager::GetInstance()->GetValue("CoinUI", "charHeight", 32.0f);
    float spacing = ParameterManager::GetInstance()->GetValue("CoinUI", "spacing", 2.0f);

    float scaleAnim = 1.0f;
    if (coinPopAnimTimer_ > 0.0f) {
        float progress = coinPopAnimTimer_ / 0.35f;
        scaleAnim = 1.0f + 0.4f * std::sin(progress * MathConstants::kPi);
    }

    float currentIconSize = iconSize * scaleAnim;
    float iconOffset = (currentIconSize - iconSize) * 0.5f;
    coinSprite_->SetColor({ 1.0f, 1.0f, 1.0f, currentAlpha_ });
    coinSprite_->SetPosition({ baseX - iconOffset, baseY - iconOffset });
    coinSprite_->SetSize({ currentIconSize, currentIconSize });
    coinSprite_->Update();
    coinSprite_->Draw();

    float currentX = baseX + iconSize + 12.0f;
    float textY = baseY + (iconSize - charH) * 0.5f;

    size_t spriteIdx = 0;
    for (char c : text) {
        if (spriteIdx >= numberSprites_.size()) break;
        int charIndex = -1;
        if (c >= '0' && c <= '9') {
            charIndex = c - '0';
        } else if (c == '/') {
            charIndex = 10;
        }

        if (charIndex >= 0) {
            auto& numSprite = numberSprites_[spriteIdx];
            numSprite->SetColor({ 1.0f, 1.0f, 1.0f, currentAlpha_ });
            numSprite->SetTextureRect(charIndex * 48.0f, 0.0f, 48.0f, 64.0f);
            numSprite->SetPosition({ currentX, textY });
            numSprite->SetSize({ charW, charH });
            numSprite->Update();
            numSprite->Draw();
            spriteIdx++;
        }
        currentX += charW + spacing;
    }
}
