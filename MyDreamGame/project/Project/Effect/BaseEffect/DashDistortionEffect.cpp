#include "DashDistortionEffect.h"
#include "Core/Utility/TransformFunctions.h"
#include "Graphics/CameraManager.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include <algorithm>
#include <cmath>

DashDistortionEffect::~DashDistortionEffect() {
    Reset();
}

void DashDistortionEffect::Trigger(const Vector3& worldPosition, const DashDistortionConfig& config) {
    if (!config.enabled) {
        return;
    }

    currentPlayerPos_ = worldPosition;

    if (static_cast<int>(waves_.size()) >= DirectXCommon::kMaxDistortionWaves) {
        waves_.erase(waves_.begin());
    }

    ActiveWave wave;
    wave.worldOrigin = worldPosition;
    wave.timer = 0.0f;
    wave.duration = (std::max)(config.duration, 0.01f);
    wave.startRadius = config.startRadius;
    wave.endRadius = config.endRadius;
    wave.thickness = (std::max)(config.thickness, 0.001f);
    wave.strength = config.strength;
    wave.followPlayer = config.followPlayer;
    waves_.push_back(wave);
}

void DashDistortionEffect::Update(float deltaTime) {
    if (waves_.empty()) {
        return;
    }

    for (auto it = waves_.begin(); it != waves_.end();) {
        it->timer += deltaTime;
        if (it->timer >= it->duration) {
            it = waves_.erase(it);
        } else {
            ++it;
        }
    }
}

void DashDistortionEffect::Draw() {
    auto* dxCommon = DirectXCommon::GetInstance();
    if (!dxCommon) {
        return;
    }

    auto* params = dxCommon->GetDistortionParamsData();
    if (!params) {
        return;
    }

    if (waves_.empty()) {
        params->activeCount = 0;
        return;
    }

    const auto* cameraMgr = CameraManager::GetInstance();
    Matrix4x4 viewProj = TransformFunctions::Multiply(cameraMgr->GetViewMatrix(), cameraMgr->GetProjectionMatrix());

    int writeIdx = 0;
    for (const auto& wave : waves_) {
        if (writeIdx >= DirectXCommon::kMaxDistortionWaves) {
            break;
        }

        const Vector3& targetPos = wave.followPlayer ? currentPlayerPos_ : wave.worldOrigin;
        float uvX = 0.5f;
        float uvY = 0.5f;
        if (!WorldToUV(targetPos, viewProj, uvX, uvY)) {
            continue;
        }

        float t = std::clamp(wave.timer / (std::max)(wave.duration, 0.0001f), 0.0f, 1.0f);
        // Ease-out cubic: rapid expansion at dash start, smooth deceleration
        float invT = 1.0f - t;
        float easedT = 1.0f - invT * invT * invT;
        float fade = invT * invT;

        DirectXCommon::DistortionWave& gpuWave = params->waves[writeIdx];
        gpuWave.center[0] = uvX;
        gpuWave.center[1] = uvY;
        gpuWave.radius = wave.startRadius + (wave.endRadius - wave.startRadius) * easedT;
        gpuWave.thickness = wave.thickness;
        gpuWave.strength = wave.strength * fade;
        gpuWave.padding[0] = 0.0f;
        gpuWave.padding[1] = 0.0f;
        gpuWave.padding[2] = 0.0f;
        ++writeIdx;
    }

    params->activeCount = writeIdx;
}

void DashDistortionEffect::Reset() {
    waves_.clear();
    if (auto* dxCommon = DirectXCommon::GetInstance()) {
        dxCommon->ClearDistortionWaves();
    }
}

bool DashDistortionEffect::WorldToUV(const Vector3& worldPos, const Matrix4x4& viewProj, float& outU, float& outV) {
    float x = worldPos.x * viewProj.m[0][0] + worldPos.y * viewProj.m[1][0] + worldPos.z * viewProj.m[2][0] + viewProj.m[3][0];
    float y = worldPos.x * viewProj.m[0][1] + worldPos.y * viewProj.m[1][1] + worldPos.z * viewProj.m[2][1] + viewProj.m[3][1];
    float w = worldPos.x * viewProj.m[0][3] + worldPos.y * viewProj.m[1][3] + worldPos.z * viewProj.m[2][3] + viewProj.m[3][3];

    if (w <= 0.0001f) {
        return false;
    }

    float ndcX = x / w;
    float ndcY = y / w;
    outU = (ndcX + 1.0f) * 0.5f;
    outV = (1.0f - ndcY) * 0.5f;
    return true;
}
