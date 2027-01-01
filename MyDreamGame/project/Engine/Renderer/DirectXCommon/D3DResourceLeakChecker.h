#pragma once

/// <summary>
/// プログラム終了時にDirect3D/DXGIリソースのリークを検出・出力するチェッカークラス
/// </summary>
class D3DResourceLeakChecker {
public:
	/// <summary>
	/// デストラクタ
	/// </summary>
	~D3DResourceLeakChecker();
};
