#pragma once

#include "Core/Renderer.h"
#include "Manager/LoadWorker.h"
#include "Manager/SaveWorker.h"

//------------------------------------------
// ゲーム本体クラス
//------------------------------------------
class Game
{
private:
	// シーンと共通UIの描画に使うレンダラー。
	Renderer renderer;
	// 遷移時の素材や音量設定を非同期で読むワーカー。
	LoadWorker loadWorker;
	// 編集データや設定を非同期で保存するワーカー。
	SaveWorker saveWorker;
	// 描画先が準備でき、描画とサイズ変更を受け付ける場合はtrue。
	bool rendererInitialized = false;

public:
	/// <summary>ゲームの共通機能を初期化し、タイトル画面への遷移を予約する。</summary>
	void Init();
	/// <summary>入力を確定してゲームを1フレーム進める。</summary>
	void Update();
	/// <summary>現在のシーンと画面全体の表示を描画して提示する。</summary>
	void Draw();
	/// <summary>描画先を作り直し、シーンと共通UIへ寸法を通知する。</summary>
	/// <param name="width">クライアント領域の幅。</param>
	/// <param name="height">クライアント領域の高さ。</param>
	void OnResize(int width, int height);
	/// <summary>非同期作業を停止し、シーンと共通リソースを解放する。</summary>
	void Uninit();
};
