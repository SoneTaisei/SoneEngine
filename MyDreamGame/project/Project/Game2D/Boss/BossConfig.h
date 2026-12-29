#pragma once
#include "Core/Utility/Structs.h"
#include <nlohmann/json.hpp>

/// <summary>
/// ステージごとに保存されるボスの設定・調整パラメータ
/// </summary>
struct BossConfig {
    bool enabled = false;
    int targetRoomIndex = -1; // -1: 全ルームで有効

    float dashSpeed = 22.0f;            // 左→右の横突進速度
    float dashIntervalSeconds = 3.5f;   // 待機開始から突進（予兆）までの時間（秒）
    float telegraphDuration = 0.75f;    // 突進前の予兆・溜め時間（秒）
    float cooldownDuration = 1.0f;      // 右画面外へ抜けてから再出現するまでの時間（秒）
    float trackSpeedY = 6.0f;           // 待機中のプレイヤーY座標追従速度
    float radius = 0.9f;                // 白色球体の半径
    float zPos = -4.0f;                 // ボスのZ座標（カメラ側が手前でマイナス）

    float waitOffsetFromLeft = 1.2f;    // 画面左端からの待機Xオフセット
    float screenExitMargin = 1.5f;      // 画面右外抜け判定／左外退避マージン
    float telegraphPullback = 0.65f;    // 予兆中の左方向への引き動作距離

    bool allowHeadBounce = true;        // 頭上踏みつけキャンセルを有効にするか
    bool allowStompDuringDash = true;   // 突進中も踏みつけキャンセルを許可するか
    float stompBounceVelocityY = 14.0f; // 踏みつけ時のプレイヤー上方向バウンド初速
    bool stompRefillDash = true;        // 踏みつけ時にダッシュを回復するか
    bool stompRefillStamina = true;     // 踏みつけ時にスタミナを回復するか
    float stompHitstopDuration = 0.05f; // 踏みつけ時のヒットストップ時間（秒）
    float stompHeightRatio = 0.15f;     // 踏みつけ判定の下限割合（中心から -radius * ratio 以上）
    float stompMaxUpwardVel = 2.5f;     // 踏みつけ成立とみなすプレイヤー上昇速度の上限
    float stunDuration = 0.8f;          // 踏みつけキャンセル時の最低演出時間（秒）
    float stunFallInitialVelY = -2.0f;  // 踏みつけ後の落下初速
    float stunFallGravity = -35.0f;     // 踏みつけ後の落下重力加速度

    Vector4 baseColor = {1.0f, 1.0f, 1.0f, 1.0f};
    Vector4 telegraphColor = {1.0f, 0.45f, 0.45f, 1.0f};
    Vector4 stunnedColor = {0.75f, 0.75f, 0.8f, 1.0f};

    bool enableTrail = true;
    bool enableCameraShake = true;
};

inline nlohmann::json BossConfigToJson(const BossConfig& cfg) {
    nlohmann::json j;
    j["enabled"] = cfg.enabled;
    j["targetRoomIndex"] = cfg.targetRoomIndex;
    j["dashSpeed"] = cfg.dashSpeed;
    j["dashIntervalSeconds"] = cfg.dashIntervalSeconds;
    j["telegraphDuration"] = cfg.telegraphDuration;
    j["cooldownDuration"] = cfg.cooldownDuration;
    j["trackSpeedY"] = cfg.trackSpeedY;
    j["radius"] = cfg.radius;
    j["zPos"] = cfg.zPos;
    j["waitOffsetFromLeft"] = cfg.waitOffsetFromLeft;
    j["screenExitMargin"] = cfg.screenExitMargin;
    j["telegraphPullback"] = cfg.telegraphPullback;
    j["allowHeadBounce"] = cfg.allowHeadBounce;
    j["allowStompDuringDash"] = cfg.allowStompDuringDash;
    j["stompBounceVelocityY"] = cfg.stompBounceVelocityY;
    j["stompRefillDash"] = cfg.stompRefillDash;
    j["stompRefillStamina"] = cfg.stompRefillStamina;
    j["stompHitstopDuration"] = cfg.stompHitstopDuration;
    j["stompHeightRatio"] = cfg.stompHeightRatio;
    j["stompMaxUpwardVel"] = cfg.stompMaxUpwardVel;
    j["stunDuration"] = cfg.stunDuration;
    j["stunFallInitialVelY"] = cfg.stunFallInitialVelY;
    j["stunFallGravity"] = cfg.stunFallGravity;
    j["baseColor"] = {{"r", cfg.baseColor.x}, {"g", cfg.baseColor.y}, {"b", cfg.baseColor.z}, {"a", cfg.baseColor.w}};
    j["telegraphColor"] = {{"r", cfg.telegraphColor.x}, {"g", cfg.telegraphColor.y}, {"b", cfg.telegraphColor.z}, {"a", cfg.telegraphColor.w}};
    j["stunnedColor"] = {{"r", cfg.stunnedColor.x}, {"g", cfg.stunnedColor.y}, {"b", cfg.stunnedColor.z}, {"a", cfg.stunnedColor.w}};
    j["enableTrail"] = cfg.enableTrail;
    j["enableCameraShake"] = cfg.enableCameraShake;
    return j;
}

inline void BossConfigFromJson(const nlohmann::json& j, BossConfig& cfg) {
    if (!j.is_object()) {
        return;
    }
    cfg.enabled = j.value("enabled", cfg.enabled);
    cfg.targetRoomIndex = j.value("targetRoomIndex", cfg.targetRoomIndex);
    cfg.dashSpeed = j.value("dashSpeed", cfg.dashSpeed);
    cfg.dashIntervalSeconds = j.value("dashIntervalSeconds", cfg.dashIntervalSeconds);
    cfg.telegraphDuration = j.value("telegraphDuration", cfg.telegraphDuration);
    cfg.cooldownDuration = j.value("cooldownDuration", cfg.cooldownDuration);
    cfg.trackSpeedY = j.value("trackSpeedY", cfg.trackSpeedY);
    cfg.radius = j.value("radius", cfg.radius);
    cfg.zPos = j.value("zPos", cfg.zPos);
    cfg.waitOffsetFromLeft = j.value("waitOffsetFromLeft", cfg.waitOffsetFromLeft);
    cfg.screenExitMargin = j.value("screenExitMargin", cfg.screenExitMargin);
    cfg.telegraphPullback = j.value("telegraphPullback", cfg.telegraphPullback);
    cfg.allowHeadBounce = j.value("allowHeadBounce", cfg.allowHeadBounce);
    cfg.allowStompDuringDash = j.value("allowStompDuringDash", cfg.allowStompDuringDash);
    cfg.stompBounceVelocityY = j.value("stompBounceVelocityY", cfg.stompBounceVelocityY);
    cfg.stompRefillDash = j.value("stompRefillDash", cfg.stompRefillDash);
    cfg.stompRefillStamina = j.value("stompRefillStamina", cfg.stompRefillStamina);
    cfg.stompHitstopDuration = j.value("stompHitstopDuration", cfg.stompHitstopDuration);
    cfg.stompHeightRatio = j.value("stompHeightRatio", cfg.stompHeightRatio);
    cfg.stompMaxUpwardVel = j.value("stompMaxUpwardVel", cfg.stompMaxUpwardVel);
    cfg.stunDuration = j.value("stunDuration", cfg.stunDuration);
    cfg.stunFallInitialVelY = j.value("stunFallInitialVelY", cfg.stunFallInitialVelY);
    cfg.stunFallGravity = j.value("stunFallGravity", cfg.stunFallGravity);

    auto readColor = [&](const char* key, Vector4& outColor) {
        if (j.contains(key) && j[key].is_object()) {
            outColor.x = j[key].value("r", outColor.x);
            outColor.y = j[key].value("g", outColor.y);
            outColor.z = j[key].value("b", outColor.z);
            outColor.w = j[key].value("a", outColor.w);
        }
    };
    readColor("baseColor", cfg.baseColor);
    readColor("telegraphColor", cfg.telegraphColor);
    readColor("stunnedColor", cfg.stunnedColor);

    cfg.enableTrail = j.value("enableTrail", cfg.enableTrail);
    cfg.enableCameraShake = j.value("enableCameraShake", cfg.enableCameraShake);
}
