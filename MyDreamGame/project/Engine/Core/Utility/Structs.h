#pragma once

#include <Windows.h>

#define _USE_MATH_DEFINES // M_PIなどの定数を使うために必要
#include <cmath>          // sin, cos, M_PI など数学関数

#include<format>
#include <string>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <memory>
#include <optional>
#include <map>
#include <span>
#include <array>
#include "Quaternion.h"

#include <d3d12.h>
#pragma comment(lib,"d3d12.lib")
#include <Dxgi1_6.h>

#pragma comment(lib,"dxgi.lib")
#include <cassert>

// debug用の処理を作るときに使う呼び出し
#include <dbghelp.h>
#pragma comment(lib,"Dbghelp.lib")

// StringCcPrintfWを使うときに作る呼び出し
#include<strsafe.h>

// 最後の警告を作るときに使う呼び出し
#include <dxgidebug.h>
#pragma comment(lib,"dxguid.lib")
#include<dxcapi.h>
#pragma comment(lib,"dxcompiler.lib")

// Transformするための呼び出し
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "AABB2D.h"
#include "TransformFunctions.h"

// ImGuiを使うための宣言
#include "../externals/imgui/imgui.h"
#include "imgui_impl_dx12.h"
#include "imgui_impl_win32.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// DirectXを使うための宣言
#include "../externals/DirectXTex/DirectXTex.h"  // パスはプロジェクト構成により調整
#pragma comment(lib, "windowscodecs.lib")

#include"../externals/DirectXTex/d3dx12.h"
#include <vector>
#include <sstream>

#include <wrl.h>

#include<xaudio2.h>

#pragma comment(lib,"xaudio2.lib")

#define DIRECTINPUT_VERSION 0x0800
#include<dinput.h>

#pragma comment(lib,"dinput8.lib")

#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

// --- 構造体 ---

/// <summary>
/// 2Dマップのカメラ境界（ルーム）を表す矩形領域
/// </summary>
struct StageRoom {
    // 左下のX座標（ワールド座標）
    float x;
    // 左下のY座標（ワールド座標）
    float y;
    // 部屋の横幅（ワールド座標）
    float width;
    // 部屋の高さ（ワールド座標）
    float height;
};

/// <summary>
/// オイラー角によるTransformデータ
/// </summary>
struct  EulerTransform {
	// 各軸の拡大縮小率
	Vector3 scale;
	// オイラー角による回転（単位はラジアン）
	Vector3 rotate;
	// 平行移動量（位置座標）
	Vector3 translate;
};

/// <summary>
/// クォータニオンによるTransformデータ
/// </summary>
struct QuaternionTransform {
    // 各軸の拡大縮小率
    Vector3 scale;
    // クォータニオンによる回転
    Quaternion rotate;
    // 平行移動量（位置座標）
    Vector3 translate;
};

/// <summary>
/// GPU定数バッファへ送る座標変換行列群
/// </summary>
struct TransformMatrix {
	// ワールド・ビュー・プロジェクション合成行列
	Matrix4x4 WVP;
	// ワールド変換行列
	Matrix4x4 World;
    // 法線変換用のワールド逆転置行列
    Matrix4x4 WorldInverseTranspose;
};

/// <summary>
/// 3Dメッシュ描画用の頂点データ
/// </summary>
struct VertexData {
	// 頂点座標（同次座標系）
	Vector4 position;
	// UVテクスチャ座標
	Vector2 texcoord;
	// 頂点法線ベクトル
	Vector3 normal;
	// 頂点カラー（RGBA）
	Vector4 color;
};

/// <summary>
/// 3D描画用のマテリアル定数データ
/// </summary>
struct Material {
    // 基本カラー（RGBA）
    Vector4 color;
    // ライティング種別（0: Unlit, 1: Standard, 3: 特殊シェーダー等）
    int32_t lightingType;
    // Blinn-Phong鏡面反射の有効フラグ（0: 無効, 1: 有効）
    int32_t enableBlinnPhong;
    // 環境マップ反射の有効フラグ（0: 無効, 1: 有効）
    int32_t enableEnvironmentMap;
    // アルファテストの透過しきい値（0.0〜1.0）
    float alphaReference;
    // UV座標の変換行列
    Matrix4x4 uvTransform;
    // 鏡面反射の鋭さ（光沢度）
    float shininess;
    // 環境マップの反射係数（0.0〜1.0）
    float environmentCoefficient;
    // ディゾルブエフェクトのしきい値（0.0〜1.0）
    float dissolveThreshold;
    // ボックスマッピングの有効フラグ（0.0で無効、0より大きい値で有効）
    float enableBoxMapping;
};

/// <summary>
/// 平行光源（Directional Light）データ
/// </summary>
struct DirectionalLight {
	// ライトの色（RGBA）
	Vector4 color;
	// ライトの照射方向（正規化ベクトル）
	Vector3 direction;
	// ライトの輝度
	float intensity;
	// フラットシェーディングの有効フラグ（0: 無効, 1: 有効）
	int32_t enableFlatShading;
	// 16バイト境界に合わせるためのパディング
	float padding[3];
};

/// <summary>
/// 点光源（Point Light）データ
/// </summary>
struct PointLight {
    // ライトの色（RGBA）
    Vector4 color;
    // ライトのワールド座標
    Vector3 position;
    // ライトの輝度
    float intensity;
    // ライトの届く最大距離
    float radius;
    // 距離による減衰率
    float decay;
    // 16バイト境界に合わせるためのパディング
    float padding[2];
};

/// <summary>
/// スポットライトの追従挙動タイプ
/// </summary>
enum class LightFollowType : int32_t {
    None = 0,            // 固定
    Camera = 1,          // カメラ追従（懐中電灯）
    Player = 2,          // プレイヤー追従
    RotateAnimation = 3  // 自動首振り回転
};

// シーン内で同時に使用できるスポットライトの最大数
static constexpr uint32_t kMaxSpotLights = 8;

/// <summary>
/// スポットライトおよびシャドウマッピング用データ
/// </summary>
struct SpotLight {
    // ライトの色（RGBA）
    Vector4 color;
    // ライトのワールド座標
    Vector3 position;
    // ライトの輝度
    float intensity;
    // 照射方向（正規化ベクトル）
    Vector3 direction;
    // 光の届く最大距離
    float distance;
    // 距離による減衰率
    float decay;
    // 照射角度の余弦（cos値）
    float cosAngle;
    // フォールオフ開始角度の余弦（cos値）
    float cosFalloffStart;
    // 有効フラグ（1: 有効, 0: 無効）
    int32_t enable;
    // シャドウマッピング用のビュー・プロジェクション行列
    Matrix4x4 viewProjection;
    // シャドウマップのインデックス（0以上、-1で影なし）
    int32_t shadowMapIndex;
    // シャドウアクネ防止用の深度バイアス
    float shadowBias;
    // 影の濃さ（0.0〜1.0）
    float shadowIntensity;
    // 16バイト境界に合わせるためのパディング
    float padding;
};

/// <summary>
/// 複数のスポットライトと環境光強度をまとめたGPU送信用データ
/// </summary>
struct SpotLightGroup {
    // スポットライト配列
    SpotLight spotLights[kMaxSpotLights];
    // 現在有効なスポットライト数
    int32_t spotLightCount;
    // 環境光強度（0.0で完全な暗闇）
    float ambientIntensity;
    // 16バイト境界に合わせるためのパディング
    float padding[2];
};

/// <summary>
/// ビュー・プロジェクション行列とカメラ座標をまとめた構造体
/// </summary>
struct ViewProjectionData {
	// ビュー・プロジェクション合成行列
	Matrix4x4 viewProjectionMatrix;
	// カメラのワールド座標
	Vector3 cameraPosition;
	// 16バイト境界に合わせるためのパディング
	float padding;
};

/// <summary>
/// GPU定数バッファへ送るカメラ情報
/// </summary>
struct CameraForGPU {
    // カメラのワールド座標
    Vector3 worldPosition;
    // 16バイト境界に合わせるためのパディング
    float padding;
    // カメラの前方方向ベクトル
    Vector3 forward;
    // 正射影カメラかどうかのフラグ（0.0以外で正射影）
    float isOrthographic;
};

/// <summary>
/// モデル読み込み時のマテリアル情報
/// </summary>
struct MaterialData {
	// テクスチャファイルのパス
	std::string textureFilePath;
};

/// <summary>
/// モデル階層構造を構成するノードデータ
/// </summary>
struct Node {
    // クォータニオンベースのローカルTransform情報
    QuaternionTransform transform;
    // ノードのローカル変換行列
    Matrix4x4 localMatrix;
    // ノード名
    std::string name;
    // 子ノードのリスト
    std::vector<Node> children;
};

/// <summary>
/// スケルトンを構成するボーン（関節）データ
/// </summary>
struct Joint {
    // 現在のローカルTransform情報
    QuaternionTransform transform;
    // 初期ポーズ（バインドポーズ）のTransform情報
    QuaternionTransform defaultTransform;
    // ローカル変換行列
    Matrix4x4 localMatrix;
    // スケルトン空間での変換行列
    Matrix4x4 skeletonSpaceMatrix;
    // ジョイント名
    std::string name;
    // 子ジョイントのインデックスリスト（子がない場合は空）
    std::vector<int32_t> children;
    // 自身のジョイントインデックス
    int32_t index;
    // 親ジョイントのインデックス（ルートの場合はstd::nullopt）
    std::optional<int32_t> parent;
};

/// <summary>
/// モデルの骨格（スケルトン）情報
/// </summary>
struct Skeleton {
    // ルートジョイントのインデックス
    int32_t root;
    // ジョイント名からインデックスを引く辞書
    std::map<std::string, int32_t> jointMap;
    // スケルトンに所属する全ジョイントのリスト
    std::vector<Joint> joints;
};

// 1頂点に影響を与える最大ボーン数
const uint32_t kNumMaxInfluence = 4;

/// <summary>
/// GPUに送る1頂点あたりのボーンウェイト・インデックス情報
/// </summary>
struct VertexInfluence {
    // 各ボーンのウェイト値配列
    std::array<float, kNumMaxInfluence> weights;
    // 影響を受けるジョイントのインデックス配列
    std::array<int32_t, kNumMaxInfluence> jointIndices;
};

/// <summary>
/// ロード時にボーン側から見た頂点ウェイト情報
/// </summary>
struct VertexWeightInfo {
    // 頂点に対する影響ウェイト
    float weight;
    // 対象頂点のインデックス
    uint32_t vertexIndex;
};

/// <summary>
/// ジョイント単位のバインドポーズ逆行列と影響頂点データ
/// </summary>
struct JointWeightData {
    // バインドポーズの逆行列
    Matrix4x4 inverseBindPoseMatrix;
    // このジョイントが影響を与える頂点ウェイトのリスト
    std::vector<VertexWeightInfo> vertexWeights;
};

/// <summary>
/// GPUスキニング用マトリックスパレットの1ジョイント分データ
/// </summary>
struct WellForGPU {
    // スケルトン空間変換行列
    Matrix4x4 skeletonSpaceMatrix;
    // 法線変換用のスケルトン空間逆転置行列
    Matrix4x4 skeletonSpaceInverseTransposeMatrix;
};

/// <summary>
/// スキニングアニメーション描画用のGPUリソース群
/// </summary>
struct SkinCluster {
    // 全ジョイントの逆バインドポーズ行列リスト
    std::vector<Matrix4x4> inverseBindPoseMatrices;
    // 頂点インフルエンス用のGPUバッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> influenceResource;
    // 頂点インフルエンスの頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW influenceBufferView;
    // CPU側から書き込むためのインフルエンスマップ済みスパン
    std::span<VertexInfluence> mappedInfluence;

    // マトリックスパレット用のGPUバッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource;
    // CPU側から書き込むためのパレットマップ済みスパン
    std::span<WellForGPU> mappedPalette;
    // パレットSRVのCPU/GPUディスクリプタハンドルペア
    std::pair<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE> paletteSrvHandle;
};

/// <summary>
/// 読み込まれた3Dモデルデータを保持する構造体
/// </summary>
struct ModelData {
    // 頂点データ配列
    std::vector<VertexData> vertices;
    // インデックス描画用の頂点インデックス配列
    std::vector<uint32_t> indices;
    // モデルのマテリアル情報
    MaterialData material;
    // モデル階層のルートノード
    Node rootNode;
    // ジョイント名をキーとしたスキニング用ウェイト・逆行列辞書
    std::map<std::string, JointWeightData> skinClusterData;
};

/// <summary>
/// WAVファイル等のRIFFチャンクヘッダ
/// </summary>
struct ChunkHeader {
	// チャンクごとの4文字識別子
	char id[4];
	// チャンクデータ部のサイズ（バイト単位）
	int32_t size;
};

/// <summary>
/// WAVファイルのRIFFヘッダ
/// </summary>
struct RiffHeader {
	// "RIFF" チャンクヘッダ
	ChunkHeader chunk;
	// フォーマット種別（"WAVE"）
	char type[4];
};

/// <summary>
/// WAVファイルのフォーマットチャンク
/// </summary>
struct FormatChunk {
	// "fmt " チャンクヘッダ
	ChunkHeader chunk;
	// 波形フォーマット構造体
	WAVEFORMATEX fmt;
};

/// <summary>
/// 読み込み済みの音声波形データを保持する構造体
/// </summary>
struct SoundData {
	// 波形フォーマット
	WAVEFORMATEX wfex;
	// 音声データバッファの先頭ポインタ
    std::unique_ptr<BYTE[]> pBuffer;
	// 音声データバッファのサイズ（バイト単位）
	unsigned int bufferSize;
};


/// <summary>
/// スカイボックス描画専用の頂点データ
/// </summary>
struct SkyboxVertexData {
    // 頂点座標（同次座標系）
    Vector4 position;
};
