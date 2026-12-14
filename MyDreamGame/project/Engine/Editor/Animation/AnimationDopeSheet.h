#pragma once
#ifdef USE_IMGUI
#include <string>
#include <vector>

class SceneManager;
class AnimationEditorContext;

class AnimationDopeSheet {
public:
    AnimationDopeSheet();
    ~AnimationDopeSheet() = default;

    void Initialize();
    void DrawDopeSheetUI(SceneManager* sceneManager, AnimationEditorContext* context);

    float& GetTimelineZoom() { return animTimelineZoom_; }
    float GetTimelineZoom() const { return animTimelineZoom_; }

    float& GetTimelineScrollX() { return animTimelineScrollX_; }
    float GetTimelineScrollX() const { return animTimelineScrollX_; }

private:
    bool isDraggingAnimKeyframe_ = false;
    std::string dragAnimKeyJointName_;
    float dragAnimKeyStartTime_ = 0.0f;
    float dragAnimKeyCurrentTime_ = 0.0f;

    bool isSummaryKeyDrag_ = false;
    float dragSummaryStartTime_ = 0.0f;
    float dragSummaryCurrentTime_ = 0.0f;

    struct DragChannelKeys {
        std::string nodeName;
        std::vector<size_t> rotateIndices;
        std::vector<size_t> translateIndices;
        std::vector<size_t> scaleIndices;
    };
    std::vector<DragChannelKeys> dragTargetKeys_;

    bool isAnimRulerScrubbing_ = false;
    float animTimelineZoom_ = 200.0f; // 1秒あたりのピクセル幅
    float animTimelineScrollX_ = 0.0f;
};
#endif
