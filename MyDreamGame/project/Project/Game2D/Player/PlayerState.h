#pragma once
#include "Core/Utility/Structs.h"

struct PlayerState {
    class ColliderComponent* standingPlatformCollider_ = nullptr;
    class ColliderComponent* wallPlatformCollider_ = nullptr;
    
    Vector3 position_ = { 2.0f, 5.0f, 0.0f };
    Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
    bool isOnMovingPlatform_ = false;
    Vector3 platformVelocity_ = { 0.0f, 0.0f, 0.0f };
    Vector3 recentPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    Vector3 wallPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    float platformInertiaTimer_ = 0.0f;
    float externalVelocityX_ = 0.0f;
    float externalVelocityDuration_ = 0.5f;
    float externalVelocityTimer_ = 0.0f;
    float initialExternalVelocityX_ = 0.0f;
    float lastPlatformInertiaTime_ = 0.5f;
    bool isOnGround_ = false;
    bool canDash_ = true;
    bool isDashing_ = false;
    float dashTimer_ = 0.0f;
    bool hasDashInertia_ = false;
    float dashJumpWindowTimer_ = 0.0f;
    float lastDashDirX_ = 0.0f;
    float facingDirectionX_ = 1.0f; // 1.0f: 右, -1.0f: 左
    float jumpBufferTimer_ = 0.0f;
    float coyoteTimer_ = 0.0f;
    bool isJumping_ = false;
    float minJumpTimer_ = 0.0f;
    bool isTouchingWallRight_ = false;
    bool isTouchingWallLeft_ = false;
    bool wasTouchingWallRight_ = false;
    bool wasTouchingWallLeft_ = false;
    float wallJumpTimer_ = 0.0f;
    float wallJumpDirLockTimer_ = 0.0f;
    Vector3 dashVelocity_ = {0.0f, 0.0f, 0.0f};
    float lockedDirectionX_ = 0.0f;
    bool isWallSliding_ = false;
    bool isWallClinging_ = false;
    bool wasWallPose_ = false;
    float wallClingReleaseTimer_ = 0.0f;
    bool isDead_ = false;
    float deathTimer_ = 0.0f;
    Vector3 startPosition_ = { 2.0f, 5.0f, 0.0f };
    Vector3 lastCheckpointPosition_ = { 2.0f, 5.0f, 0.0f };
    int checkpointScore_ = 0;
    int currentRoomIndex_ = -1;
    bool isRespawning_ = false;
    float respawnTimer_ = 0.0f;
    bool isGoal_ = false;
    float goalTimer_ = 0.0f;
    int score_ = 0;
    float runDustTimer_ = 0.0f;
    float stuckTimer_ = 0.0f;
    Vector3 prevPositionForBugCheck_ = { 0.0f, 0.0f, 0.0f };
    float inWallTimer_ = 0.0f;
    float stamina_ = 110.0f;
    bool isExhausted_ = false;
    float springControlDisableTimer_ = 0.0f; // ばねヒット直後の左右入力無視タイマー
    float hitstopTimer_ = 0.0f; // ヒットストップ用のタイマー
    float climbingUpTimer_ = 0.0f; // 崖（壁）登りを行っていた直近猶予タイマー
    float climbLandingTimer_ = 0.0f; // 崖登り着地後の停止タイマー
    bool isGrabbingVine_ = false; // ツタに掴まっているかどうかのフラグ
    float vineAngle_ = 0.0f;      // 掴まっているツタの傾き角度（ラジアン）
};
