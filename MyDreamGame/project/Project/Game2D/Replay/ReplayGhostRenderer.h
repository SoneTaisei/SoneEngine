#pragma once
#include "Core/Utility/Matrix4x4.h"

class Player2D;

/// <summary>
/// エディタ上でリプレイ残像およびAI探索ルート(ゴースト)を3D/2Dオーバーレイ描画するクラス
/// </summary>
class ReplayGhostRenderer {
public:
    ReplayGhostRenderer() = default;
    ~ReplayGhostRenderer() = default;

    /// <summary>
    /// 3D空間内にリプレイ残像およびA*探索ルートのAIゴーストを描画する
    /// </summary>
    /// <param name="player">残像モデルの参照元プレイヤー（非所有、nullptr時は描画しない）</param>
    void Draw3D(const Player2D* player);

    /// <summary>
    /// エディタビュー上にImDrawListを用いて2D軌跡オーバーレイを描画する
    /// </summary>
    /// <param name="player">軌跡表示設定の参照元プレイヤー（非所有、nullptr時は描画しない）</param>
    /// <param name="viewProjectionMatrix">ワールド座標からNDCへ投影するためのビュープロジェクション行列</param>
    void DrawEditorOverlay(const Player2D* player, const Matrix4x4& viewProjectionMatrix);
};
