#pragma once

#include "Component/CameraComponent.h"
#include "Component/TransformComponent.h"
#include "Data/AttackData.h"
#include "Data/MotionData.h"
#include "Data/MotionSkeletonDefinition.h"
#include "Data/SkeletonPose.h"
#include "Customize/MotionIk.h"
#include "Core/Renderer.h"

#include <SimpleMath.h>

#include <array>
#include <string>
#include <vector>

/// <summary>
/// カスタマイズ画面の3Dプレビュー状態と描画を管理する。
/// </summary>
class CustomizePreviewController
{
  public:
	/// <summary>履歴を一つにまとめるため、回転・IK・全身移動ドラッグの継続状態を取得する。</summary>
	/// <returns>いずれかの編集ドラッグ中ならtrue。</returns>
	bool IsGizmoEditing() const
	{
		return rotationGizmoDragActive || translationGizmoActive || rootMovementActive;
	}
	/// <summary>Undo/Redo時にギズモの内部捕捉と未消費結果を破棄する。</summary>
	void CancelGizmoEditing();
	// 全身移動のキーを操作するギズモを有効にする。
	bool rootMovementGizmoEnabled = false;
	// 全身移動の結果が更新された場合はtrue。
	bool rootMovementChanged = false;
	// 全身移動ギズモをドラッグ中ならtrue。
	bool rootMovementActive = false;
	// ドラッグ結果を反映した全身移動のオフセット。
	DirectX::SimpleMath::Vector3 rootMovementOffset = DirectX::SimpleMath::Vector3::Zero;
	// 全身移動ギズモのワールド変換。
	DirectX::SimpleMath::Matrix rootMovementMatrix = DirectX::SimpleMath::Matrix::Identity;
	// ドラッグ開始時点の移動キーのオフセット。
	DirectX::SimpleMath::Vector3 rootMovementStartOffset = DirectX::SimpleMath::Vector3::Zero;
	// ドラッグ開始時点のハンドルのワールド座標。現在位置との差を移動キーに加える。
	DirectX::SimpleMath::Vector3 rootMovementStartHandle = DirectX::SimpleMath::Vector3::Zero;
	// プレビューより優先して入力を受ける、表示中のツールバー矩形。
	std::vector<RECT> editorToolbarExclusions;
	/// <summary>クライアント座標がプレビュー上の専用UIに重なるか確認する。</summary>
	/// <param name="point">ウィンドウ左上を原点とする位置。</param>
	/// <returns>表示中の部品と重なればtrue。</returns>
	bool IsOverEditorToolbar(POINT point) const;
	// 他の編集画面やUIが入力を使い、プレビューの編集操作を抑止する場合はtrue。
	bool editorInputBlocked = false;
	// 関節マーカーを表示してヒット判定する場合はtrue。ギズモの表示は独立する。
	bool showJointMarkers = true;
	// 比較用のゴースト姿勢を描く場合はtrue。
	bool showGhost = true;
	// 補正なし表示で使う、待機の基準姿勢から求めた固定の高さ。
	float neutralFloorY = 0.0f;
	// マーカーを強調する部位。ギズモ自体はアクティブ部位を操作する。
	std::array<bool, MotionBodyPartCount>
		selectedMarkerParts{};
	// ギズモの捕捉を更新するために保持する前回の内部フレーム。
	int previousGizmoFrame = -100000;
	// ギズモの捕捉を更新するために保持する前回の編集モード。
	int previousGizmoMode = -1;
	// ギズモの捕捉を更新するために保持する前回の選択部位。
	int previousGizmoPart = -1;
	/// <summary>カメラだけを既定の表示へ戻す。編集姿勢と再生フレームは変更しない。</summary>
	/// <remarks>カメラの角度・距離・注視点オフセットとマウス操作状態を初期化する。</remarks>
	void ResetCamera();
	/// <summary>再生操作欄に配置するカメラ初期化ボタンを描画する。</summary>
	/// <remarks>両編集画面で共用するカメラ初期化ボタンを描画する。</remarks>
	void DrawCameraResetButton();
	// 選択関節のIKターゲットを移動ギズモで操作する場合はtrue。
	bool translationGizmoEnabled = false;
	// IK移動ギズモをドラッグ中ならtrue。
	bool translationGizmoActive = false;
	// IK移動ギズモの編集結果を保持している場合はtrue。
	bool hasTranslationGizmoEdit = false;
	// IK移動で求めた実ボーンの回転と到達位置。
	MotionIkResult translationGizmoResult;
	// IK移動ギズモのワールド変換。平行移動成分を目標位置に使う。
	DirectX::SimpleMath::Matrix translationGizmoMatrix = DirectX::SimpleMath::Matrix::Identity;
	// IK移動ギズモで操作する編集用部位番号。
	int translationGizmoPart = -1;
	// IK移動ギズモの編集結果が属する内部フレーム。
	int translationGizmoFrame = -1;
	static constexpr int PreviewTextureWidth = 640;
	static constexpr int PreviewTextureHeight = 360;

	/// <summary>プレビュー用モデル、カメラ、RenderTexture を初期化する。</summary>
	void Initialize();

	/// <summary>プレビュー用の描画テクスチャを解放する。</summary>
	void Release();

	/// <summary>Play 中なら表示フレームを進める。</summary>
	/// <param name="enabled">現在の画面がプレビュー再生対象なら true。</param>
	/// <param name="looping">終端到達時に 1F へ戻して再生継続するなら true。</param>
	/// <param name="totalFrames">0F Idle を含まない内部総フレーム数。</param>
	/// <returns>フレームが進んだ場合は true。</returns>
	bool UpdatePlayback(bool enabled, bool looping, int totalFrames);

	/// <summary>プレビュー再生を開始する。</summary>
	/// <param name="totalFrames">0F Idle を含まない内部総フレーム数。</param>
	void Play(int totalFrames);

	/// <summary>プレビュー再生を停止する。</summary>
	void Stop();

	/// <summary>再生を止めて、指定フレーム数だけ手動で移動する。</summary>
	/// <param name="frameDelta">進めるフレーム数。負数なら戻す。</param>
	/// <param name="totalFrames">0F Idle を含まない内部総フレーム数。</param>
	void StepFrame(int frameDelta, int totalFrames);

	/// <summary>現在フレームをプレビュー表示範囲へ収める。</summary>
	/// <param name="totalFrames">0F Idle を含まない内部総フレーム数。</param>
	void ClampCurrentFrame(int totalFrames);

	// 成立編集で選択していない役の最新ポーズ下書き。
	const MotionData* throwPartnerMotion = nullptr;
	// 成立編集で選択していない役の実移動キー。
	const std::vector<AttackMovementKeyData>* throwPartnerKeys = nullptr;
	// 選択していない役の成立モーションの終了フレーム数。
	int throwPartnerLength = 0;
	// 被投げ側を識別する対戦用の金色テクスチャ。
	ID3D11ShaderResourceView* throwGoldTexture = nullptr;

	/// <summary>プレビュー用カメラでモデルを描画する。</summary>
	/// <param name="renderer">描画に使う Renderer。</param>
	/// <param name="region">本体ウィンドウの描画矩形。nullptr の場合は RenderTexture へ描画する。</param>
	/// <param name="attackData">技編集時のプレビューに使う AttackData。</param>
	/// <param name="motionData">モーション編集時のプレビューに使う MotionData。</param>
	/// <param name="editingCommonMotion">汎用モーション編集中なら true。</param>
	/// <param name="hasDraftMotion">motionData が有効な下書きなら true。</param>
	/// <param name="editingMotionDataId">現在編集している MotionData ID。</param>
	/// <param name="selectedBodyPartIndex">マーカーとギズモの操作対象となる編集用部位。</param>
	/// <param name="rotationGizmoEnabled">回転ギズモを描画・操作する場合はtrue。</param>
	void Render(Renderer &renderer, const RECT *region, const AttackData &attackData, const MotionData &motionData,
				bool editingCommonMotion, bool hasDraftMotion, const std::string &editingMotionDataId,
				int selectedBodyPartIndex, bool rotationGizmoEnabled);

	/// <summary>回転ギズモで編集された部位、操作軸、内部ローカル回転を取り出す。</summary>
	/// <param name="outBodyPartIndex">編集された部位番号の書き込み先。</param>
	/// <param name="outAxisIndex">操作された軸番号。X=0, Y=1, Z=2。</param>
	/// <param name="outLocalRotation">保存するローカル Quaternion の書き込み先。</param>
	/// <returns>今フレームにギズモ操作があった場合は true。</returns>
	bool ConsumeGizmoRotationEdit(int &outBodyPartIndex, int &outAxisIndex,
								  DirectX::SimpleMath::Quaternion &outLocalRotation);

	/// <summary>IK 数値ドラッグ開始時の姿勢を固定し、ドラッグ中の IK 計算基準にする。</summary>
	/// <param name="actionFrame">固定する姿勢の内部 actionFrame。</param>
	/// <returns>現在のプレビュー姿勢を固定できた場合は true。</returns>
	bool BeginIkSolveSession(int actionFrame);

	/// <summary>数値回転とIKが同じ基準で制限できるよう、実モデルの基準回転を取得する。</summary>
	/// <param name="part">編集部位。</param>
	/// <param name="rotation">取得先。</param>
	/// <returns>取得成功時true。</returns>
	bool GetBodyPartBindRotation(int part, DirectX::SimpleMath::Quaternion &rotation) const;

	/// <summary>補助ボーンを含む実親階層から、親の基準回転を合成する。</summary>
	/// <param name="part">編集部位番号。</param>
	/// <param name="basis">親座標からモデル座標への基準回転。
	/// 取得した回転行列。</param>
	/// <returns>部位と親階層が有効ならtrue。</returns>
	/// <remarks>実ボーンの親からモデル座標への基準回転を取得する。</remarks>
	bool GetBodyPartBindParentBasis(int part, DirectX::SimpleMath::Matrix& basis) const;

	/// <summary>IK 数値ドラッグ用に固定していた基準姿勢を破棄する。</summary>
	void EndIkSolveSession();

	/// <summary>プレビュー上に表示されている現在姿勢から、指定部位のワールド位置を取得する。</summary>
	/// <param name="bodyPartIndex">取得する編集用部位番号。</param>
	/// <param name="outWorldPosition">取得したワールド位置の書き込み先。</param>
	/// <returns>現在のプレビュー姿勢とモデルから位置を取得できた場合は true。</returns>
	bool GetBodyPartWorldPosition(int bodyPartIndex, DirectX::SimpleMath::Vector3 &outWorldPosition) const;

	/// <summary>選択関節を開始姿勢からワールド直線上で移動し、検証済み回転を返す。</summary>
	/// <param name="targetBodyPartIndex">手・肘・足・膝の編集部位。</param>
	/// <param name="targetWorldPosition">入力したワールド位置。</param>
	/// <param name="result">保存する回転と到達情報。</param>
	/// <returns>開始セッションと実骨格が有効で解を復元できた場合true。</returns>
	bool SolveIkTarget(int targetBodyPartIndex, const DirectX::SimpleMath::Vector3 &targetWorldPosition,
					   MotionIkResult &result);

	/// <summary>プレビュー上の関節クリックで選択された部位を取り出す。</summary>
	/// <returns>選択された部位番号。イベントなしは -1、空白クリックによる解除は -2。</returns>
	int ConsumePickedBodyPartIndex();

	/// <summary>現在のプレビュー表示フレームを取得する。</summary>
	/// <returns>0F Idle を含むプレビュー表示フレーム。</returns>
	int GetCurrentFrame() const;

	/// <summary>現在のプレビュー表示フレームを設定する。</summary>
	/// <param name="frame">0F Idle を含むプレビュー表示フレーム。</param>
	void SetCurrentFrame(int frame);

	/// <summary>現在の表示フレームを内部 actionFrame へ変換する。</summary>
	/// <returns>0F Idle は -1、1F 以降は 0 始まりの内部 actionFrame。</returns>
	int GetActionFrame() const;

	/// <summary>指定 actionFrame の姿勢が直近の Render でプレビュー姿勢へ反映済みか確認する。</summary>
	/// <param name="actionFrame">確認対象の内部 actionFrame。</param>
	/// <returns>現在の skeletonPose が指定フレームから作られている場合は true。</returns>
	bool HasRenderedActionFrame(int actionFrame) const;

	/// <summary>プレビューが再生中か取得する。</summary>
	/// <returns>再生中なら true。</returns>
	bool IsPlaying() const;

	/// <summary>プレビュー用 RenderTexture を取得する。</summary>
	/// <returns>RenderTexture 参照。</returns>
	const Renderer::RenderTexture &GetRenderTexture() const;

	/// <summary>プレビューカメラの yaw 角度を編集する参照を取得する。</summary>
	/// <returns>yaw 角度の参照。</returns>
	float &GetCameraYawDegrees();

	/// <summary>プレビューカメラの pitch 角度を編集する参照を取得する。</summary>
	/// <returns>pitch 角度の参照。</returns>
	float &GetCameraPitchDegrees();

	/// <summary>プレビューカメラ距離を編集する参照を取得する。</summary>
	/// <returns>距離の参照。</returns>
	float &GetCameraDistance();

  private:
	/// <summary>プレビュー内から始まったマウス操作だけを取り込み、カメラ状態を更新する。</summary>
	/// <param name="region">ウィンドウ内のプレビュー領域。
	/// 本体ウィンドウ内のプレビュー領域。</param>
	/// <remarks>両編集画面共通の旋回・平行移動・ズームを処理する。</remarks>
	void UpdateCameraInput(const RECT &region);
	/// <summary>注視点オフセットと旋回角度からカメラTransformを更新する。</summary>
	/// <remarks>プレビューキャラを中心に回り込むオービットカメラの Transform を更新する。</remarks>
	void UpdateCameraTransform();

	/// <summary>現在フレームが active 範囲なら技の AttackBox を描画する。</summary>
	/// <param name="renderer">DebugBox 描画に使う Renderer。</param>
	/// <param name="attackData">表示する技データ。</param>
	/// <param name="editingCommonMotion">汎用モーション編集中なら true。</param>
	void DrawAttackBoxes(Renderer &renderer, const AttackData &attackData, bool editingCommonMotion);

	/// <summary>関節マーカーを画面へ重ね、クリックされた部位を記録する。</summary>
	/// <param name="region">プレビュー描画矩形。</param>
	/// <param name="model">部位名から実ボーンを解決するモデル。</param>
	/// <param name="selectedBodyPartIndex">現在選択中の部位番号。</param>
	void DrawJointMarkers(const RECT &region, const ModelResource &model, int selectedBodyPartIndex);

	/// <summary>選択中部位のワールド回転ギズモを表示し、操作結果を内部ローカル回転として記録する。</summary>
	/// <param name="region">プレビュー描画矩形。</param>
	/// <param name="model">部位名から実ボーンを解決するモデル。</param>
	/// <param name="selectedBodyPartIndex">現在選択中の部位番号。</param>
	/// <param name="enabled">現在フレームで姿勢編集できる場合は true。</param>
	void DrawRotationGizmo(const RECT &region, const ModelResource &model, int selectedBodyPartIndex, bool enabled);

	// プレビューをオフスクリーン描画するときの出力先。
	Renderer::RenderTexture renderTexture;
	// プレビュー用の視点と投影の設定。
	CameraComponent camera;
	// 旋回・ズームの結果を反映するカメラの変換。
	TransformComponent cameraTransform;
	// プレビュー中のモデルを配置する変換。
	TransformComponent playerTransform;
	// 直近のフレームに描画したモデル姿勢。
	SkeletonPose skeletonPose;
	// 操作中のIK計算で固定して使う開始姿勢。
	SkeletonPose ikSolveBasePose;
	// 直前に採用した姿勢。開始姿勢とは別に保持して解の連続性を維持する。
	SkeletonPose ikSolveAcceptedPose;
	// IK開始時に固定したモデル本体のワールド変換。
	DirectX::SimpleMath::Matrix ikSolveObjectWorld = DirectX::SimpleMath::Matrix::Identity;
	// プレビューの表示フレーム。0は待機姿勢。
	int currentFrame = 0;
	// 直前の描画姿勢に対応する内部フレーム。
	int lastRenderedActionFrame = -100000;
	// 固定したIK開始姿勢が利用可能ならtrue。
	bool hasIkSolveBasePose = false;
	// プレビュー再生を進める場合はtrue。
	bool playing = false;
	// 未消費の部位選択。-1は操作なし、-2は空白クリック。
	int pickedBodyPartIndex = -1;
	// 回転ギズモの編集結果が未消費ならtrue。
	bool hasGizmoRotationEdit = false;
	// 回転結果を書き込む編集用部位番号。
	int gizmoEditedBodyPartIndex = -1;
	// 編集した回転軸。Xが0、Yが1、Zが2。
	int gizmoEditedAxisIndex = -1;
	// 回転ギズモで確定したローカル姿勢。
	DirectX::SimpleMath::Quaternion gizmoLocalRotation = DirectX::SimpleMath::Quaternion::Identity;
	// ギズモが入力を使い、関節マーカーの選択を抑止するときはtrue。
	bool gizmoBlocksMarkerPicking = false;
	// 回転ギズモのドラッグが継続中ならtrue。
	bool rotationGizmoDragActive = false;
	// ドラッグ開始時の編集対象部位。
	int rotationGizmoDragBodyPartIndex = -1;
	// ドラッグ開始時に固定した回転軸の番号。
	int rotationGizmoDragAxisIndex = -1;
	// ドラッグ開始時に固定するギズモのワールド変換。
	DirectX::SimpleMath::Matrix rotationGizmoDragWorldMatrix = DirectX::SimpleMath::Matrix::Identity;
	// 差分回転を適用するドラッグ開始時のローカル回転。
	DirectX::SimpleMath::Quaternion rotationGizmoDragStartLocalRotation = DirectX::SimpleMath::Quaternion::Identity;
	// ドラッグ開始からの操作角の累積値。単位はラジアン。
	float rotationGizmoDragAccumulatedRadians = 0.0f;
	// ドラッグ開始時の共通可動域から求めた1軸角度範囲。毎描画フレームで再探索しない。
	DirectX::SimpleMath::Vector2 rotationGizmoDragLimits = DirectX::SimpleMath::Vector2::Zero;
	// 注視点を回るカメラの水平角。単位は度。
	float cameraYawDegrees = 0.0f;
	// 注視点を回るカメラの上下角。単位は度。
	float cameraPitchDegrees = -2.5f;
	// ユーザーが指定したカメラと注視点の距離。
	float cameraDistance = 14.0f;
	// 壁との干渉補正を反映した描画時の距離。
	float actualCameraDistance = 14.0f;
	// カメラ操作だけの状態。モーションや本体Transformには保存しない。
	DirectX::SimpleMath::Vector3 cameraTargetOffset = DirectX::SimpleMath::Vector3::Zero;
	// 平行移動の基準として保持するドラッグ中の注視点。
	DirectX::SimpleMath::Vector3 cameraDragTarget = DirectX::SimpleMath::Vector3::Zero;
	// 現在のカメラ操作を開始したボタン。-1なら操作なし。
	int cameraDragButton = -1;
};
