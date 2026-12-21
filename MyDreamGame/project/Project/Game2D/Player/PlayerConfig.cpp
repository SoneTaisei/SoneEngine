#include "PlayerConfig.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>

void PlayerConfig::Save(const PlayerParams& params, const std::string& filepath) {
    try {
        std::filesystem::path path(filepath);
        if (path.has_parent_path() && !std::filesystem::exists(path.parent_path())) {
            std::filesystem::create_directories(path.parent_path());
        }
        
        nlohmann::json j;
        j["moveSpeed_"] = params.moveSpeed_;
        j["groundAcceleration_"] = params.groundAcceleration_;
        j["groundDeceleration_"] = params.groundDeceleration_;
        j["airAcceleration_"] = params.airAcceleration_;
        j["airDeceleration_"] = params.airDeceleration_;
        j["turnDuration_"] = params.turnDuration_;
        j["jumpPower_"] = params.jumpPower_;
        j["minJumpDuration_"] = params.minJumpDuration_;
        j["jumpCutMultiplier_"] = params.jumpCutMultiplier_;
        j["gravity_"] = params.gravity_;
        j["maxFallSpeed_"] = params.maxFallSpeed_;
        
        j["dashDuration_"] = params.dashDuration_;
        j["dashSpeed_"] = params.dashSpeed_;
        j["dashEndUpwardVelocity_"] = params.dashEndUpwardVelocity_;
        j["dashEndInertiaRatio_"] = params.dashEndInertiaRatio_;
        j["dashInertiaDecayGround_"] = params.dashInertiaDecayGround_;
        j["dashInertiaDecayAir_"] = params.dashInertiaDecayAir_;
        j["dashJumpPowerMult_"] = params.dashJumpPowerMult_;
        j["dashJumpBonusSpeed_"] = params.dashJumpBonusSpeed_;
        j["dashJumpSpeedMult_"] = params.dashJumpSpeedMult_;
        j["dashJumpWindow_"] = params.dashJumpWindow_;
        j["dashJumpRefreshDash_"] = params.dashJumpRefreshDash_;
        
        j["wallJumpDuration_"] = params.wallJumpDuration_;
        j["wallJumpPower_"] = { params.wallJumpPower_.x, params.wallJumpPower_.y };
        j["wallJumpDirLockDuration_"] = params.wallJumpDirLockDuration_;
        j["wallSlideSpeed_"] = params.wallSlideSpeed_;
        j["wallClimbSpeed_"] = params.wallClimbSpeed_;
        j["wallClingReleaseDuration_"] = params.wallClingReleaseDuration_;
        j["climbLandingDuration_"] = params.climbLandingDuration_;
        j["vineHoldOffset_"] = { params.vineHoldOffset_.x, params.vineHoldOffset_.y, params.vineHoldOffset_.z };
        
        j["halfWidth_"] = params.halfWidth_;
        j["halfHeight_"] = params.halfHeight_;
        j["bodyHalfWidth_"] = params.bodyHalfWidth_;
        j["bodyHalfHeight_"] = params.bodyHalfHeight_;
        j["bodyOffsetY_"] = params.bodyOffsetY_;
        j["bodyWallBottomShrink_"] = params.bodyWallBottomShrink_;
        j["headHalfWidth_"] = params.headHalfWidth_;
        j["headHalfHeight_"] = params.headHalfHeight_;
        j["headOffsetX_"] = params.headOffsetX_;
        j["headOffsetY_"] = params.headOffsetY_;
        j["headWallOffsetX_"] = params.headWallOffsetX_;
        
        j["colorNormal_"] = { params.colorNormal_.x, params.colorNormal_.y, params.colorNormal_.z, params.colorNormal_.w };
        j["colorDashed_"] = { params.colorDashed_.x, params.colorDashed_.y, params.colorDashed_.z, params.colorDashed_.w };
        
        j["deathDuration_"] = params.deathDuration_;
        j["deathParticlePath_"] = params.deathParticlePath_;
        j["respawnDuration_"] = params.respawnDuration_;
        j["goalWaitTime_"] = params.goalWaitTime_;
        j["runDustInterval_"] = params.runDustInterval_;
        
        j["maxStamina_"] = params.maxStamina_;
        j["staminaConsumeCling_"] = params.staminaConsumeCling_;
        j["staminaConsumeClimb_"] = params.staminaConsumeClimb_;
        j["staminaConsumeJump_"] = params.staminaConsumeJump_;
        j["colorTired_"] = { params.colorTired_.x, params.colorTired_.y, params.colorTired_.z, params.colorTired_.w };
        j["dashDistortion_"] = {
            {"enabled", params.dashDistortion_.enabled},
            {"followPlayer", params.dashDistortion_.followPlayer},
            {"duration", params.dashDistortion_.duration},
            {"startRadius", params.dashDistortion_.startRadius},
            {"endRadius", params.dashDistortion_.endRadius},
            {"thickness", params.dashDistortion_.thickness},
            {"strength", params.dashDistortion_.strength}
        };
        
        std::ofstream file(filepath);
        if (file.is_open()) {
            file << j.dump(4);
            file.close();
            std::cout << "Player parameters saved to " << filepath << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to save player parameters: " << e.what() << std::endl;
    }
}

void PlayerConfig::Load(PlayerParams& params, const std::string& filepath) {
    try {
        if (!std::filesystem::exists(filepath)) return;
        
        std::ifstream file(filepath);
        if (!file.is_open()) return;
        
        nlohmann::json j;
        file >> j;
        file.close();
        
        if (j.contains("moveSpeed_")) params.moveSpeed_ = j["moveSpeed_"];
        if (j.contains("groundAcceleration_")) params.groundAcceleration_ = j["groundAcceleration_"];
        if (j.contains("groundDeceleration_")) params.groundDeceleration_ = j["groundDeceleration_"];
        if (j.contains("airAcceleration_")) params.airAcceleration_ = j["airAcceleration_"];
        if (j.contains("airDeceleration_")) params.airDeceleration_ = j["airDeceleration_"];
        if (j.contains("turnDuration_")) params.turnDuration_ = j["turnDuration_"];
        if (j.contains("jumpPower_")) params.jumpPower_ = j["jumpPower_"];
        if (j.contains("minJumpDuration_")) params.minJumpDuration_ = j["minJumpDuration_"];
        if (j.contains("jumpCutMultiplier_")) params.jumpCutMultiplier_ = j["jumpCutMultiplier_"];
        if (j.contains("gravity_")) params.gravity_ = j["gravity_"];
        if (j.contains("maxFallSpeed_")) params.maxFallSpeed_ = j["maxFallSpeed_"];
        
        if (j.contains("dashDuration_")) params.dashDuration_ = j["dashDuration_"];
        if (j.contains("dashSpeed_")) params.dashSpeed_ = j["dashSpeed_"];
        if (j.contains("dashEndUpwardVelocity_")) params.dashEndUpwardVelocity_ = j["dashEndUpwardVelocity_"];
        if (j.contains("dashEndInertiaRatio_")) params.dashEndInertiaRatio_ = j["dashEndInertiaRatio_"];
        if (j.contains("dashInertiaDecayGround_")) params.dashInertiaDecayGround_ = j["dashInertiaDecayGround_"];
        if (j.contains("dashInertiaDecayAir_")) params.dashInertiaDecayAir_ = j["dashInertiaDecayAir_"];
        if (j.contains("dashJumpPowerMult_")) params.dashJumpPowerMult_ = j["dashJumpPowerMult_"];
        if (j.contains("dashJumpBonusSpeed_")) params.dashJumpBonusSpeed_ = j["dashJumpBonusSpeed_"];
        if (j.contains("dashJumpSpeedMult_")) params.dashJumpSpeedMult_ = j["dashJumpSpeedMult_"];
        if (j.contains("dashJumpWindow_")) params.dashJumpWindow_ = j["dashJumpWindow_"];
        if (j.contains("dashJumpRefreshDash_")) params.dashJumpRefreshDash_ = j["dashJumpRefreshDash_"];
        
        if (j.contains("wallJumpDuration_")) params.wallJumpDuration_ = j["wallJumpDuration_"];
        if (j.contains("wallJumpPower_")) {
            params.wallJumpPower_.x = j["wallJumpPower_"][0];
            params.wallJumpPower_.y = j["wallJumpPower_"][1];
        }
        if (j.contains("wallJumpDirLockDuration_")) params.wallJumpDirLockDuration_ = j["wallJumpDirLockDuration_"];
        if (j.contains("wallSlideSpeed_")) params.wallSlideSpeed_ = j["wallSlideSpeed_"];
        if (j.contains("wallClimbSpeed_")) params.wallClimbSpeed_ = j["wallClimbSpeed_"];
        if (j.contains("wallClingReleaseDuration_")) params.wallClingReleaseDuration_ = j["wallClingReleaseDuration_"];
        if (j.contains("climbLandingDuration_")) params.climbLandingDuration_ = j["climbLandingDuration_"];
        if (j.contains("vineHoldOffset_") && j["vineHoldOffset_"].is_array() && j["vineHoldOffset_"].size() >= 3) {
            params.vineHoldOffset_.x = j["vineHoldOffset_"][0];
            params.vineHoldOffset_.y = j["vineHoldOffset_"][1];
            params.vineHoldOffset_.z = j["vineHoldOffset_"][2];
        }
        
        if (j.contains("halfWidth_")) params.halfWidth_ = j["halfWidth_"];
        if (j.contains("halfHeight_")) params.halfHeight_ = j["halfHeight_"];
        if (j.contains("bodyHalfWidth_")) params.bodyHalfWidth_ = j["bodyHalfWidth_"];
        if (j.contains("bodyHalfHeight_")) params.bodyHalfHeight_ = j["bodyHalfHeight_"];
        if (j.contains("bodyOffsetY_")) params.bodyOffsetY_ = j["bodyOffsetY_"];
        if (j.contains("bodyWallBottomShrink_")) params.bodyWallBottomShrink_ = j["bodyWallBottomShrink_"];
        if (j.contains("headHalfWidth_")) params.headHalfWidth_ = j["headHalfWidth_"];
        if (j.contains("headHalfHeight_")) params.headHalfHeight_ = j["headHalfHeight_"];
        if (j.contains("headOffsetX_")) params.headOffsetX_ = j["headOffsetX_"];
        if (j.contains("headOffsetY_")) params.headOffsetY_ = j["headOffsetY_"];
        if (j.contains("headWallOffsetX_")) params.headWallOffsetX_ = j["headWallOffsetX_"];
        
        if (j.contains("colorNormal_")) {
            params.colorNormal_.x = j["colorNormal_"][0];
            params.colorNormal_.y = j["colorNormal_"][1];
            params.colorNormal_.z = j["colorNormal_"][2];
            params.colorNormal_.w = j["colorNormal_"][3];
        }
        if (j.contains("colorDashed_")) {
            params.colorDashed_.x = j["colorDashed_"][0];
            params.colorDashed_.y = j["colorDashed_"][1];
            params.colorDashed_.z = j["colorDashed_"][2];
            params.colorDashed_.w = j["colorDashed_"][3];
        }
        
        if (j.contains("deathDuration_")) params.deathDuration_ = j["deathDuration_"];
        if (j.contains("deathParticlePath_")) params.deathParticlePath_ = j["deathParticlePath_"];
        if (j.contains("respawnDuration_")) params.respawnDuration_ = j["respawnDuration_"];
        if (j.contains("goalWaitTime_")) params.goalWaitTime_ = j["goalWaitTime_"];
        if (j.contains("runDustInterval_")) params.runDustInterval_ = j["runDustInterval_"];
        
        if (j.contains("maxStamina_")) params.maxStamina_ = j["maxStamina_"];
        if (j.contains("staminaConsumeCling_")) params.staminaConsumeCling_ = j["staminaConsumeCling_"];
        if (j.contains("staminaConsumeClimb_")) params.staminaConsumeClimb_ = j["staminaConsumeClimb_"];
        if (j.contains("staminaConsumeJump_")) params.staminaConsumeJump_ = j["staminaConsumeJump_"];
        
        if (j.contains("colorTired_")) {
            params.colorTired_.x = j["colorTired_"][0];
            params.colorTired_.y = j["colorTired_"][1];
            params.colorTired_.z = j["colorTired_"][2];
            params.colorTired_.w = j["colorTired_"][3];
        }
        if (j.contains("dashDistortion_")) {
            const auto& d = j["dashDistortion_"];
            if (d.contains("enabled")) params.dashDistortion_.enabled = d["enabled"];
            if (d.contains("followPlayer")) params.dashDistortion_.followPlayer = d["followPlayer"];
            if (d.contains("duration")) params.dashDistortion_.duration = d["duration"];
            if (d.contains("startRadius")) params.dashDistortion_.startRadius = d["startRadius"];
            if (d.contains("endRadius")) params.dashDistortion_.endRadius = d["endRadius"];
            if (d.contains("thickness")) params.dashDistortion_.thickness = d["thickness"];
            if (d.contains("strength")) params.dashDistortion_.strength = d["strength"];
        }
        
        std::cout << "Player parameters loaded from " << filepath << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Failed to load player parameters: " << e.what() << std::endl;
    }
}
