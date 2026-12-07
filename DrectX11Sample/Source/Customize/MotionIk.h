#pragma once

#include "Customize/MotionPose.h"
#include "Data/MotionSkeletonDefinition.h"
#include <array>

// 編集用の制御点。間にあるFBX補助ノードは固定のまま実FK階層に含める。
struct MotionIkChain
{
    // 根元、中間、移動対象の順に並ぶ編集用部位。
    std::array<MotionBodyPart, 3> parts;
    // trueなら開始姿勢の対象位置を維持する。
    bool translationLocked = false;
};

struct MotionIkResult
{
    // チェーンの部位順に対応する実ボーン番号。
    std::array<int, 3> boneIndices{};
    // 各実ボーンへ反映する親基準の回転。
    std::array<DirectX::SimpleMath::Quaternion, 3> localRotations{};
    // 解で到達したチェーン末端のワールド座標。
    DirectX::SimpleMath::Vector3 reachedPosition;
    // 位置解と、回転を復元した後の末端位置とのワールド距離。
    float positionError = 0.0f;
    // 骨長による到達範囲で移動を止めた場合はtrue。
    bool atReachLimit = false;
    // 関節の可動域で移動を止めた場合はtrue。
    bool atJointLimit = false;
    // 位置固定のチェーンとして開始位置を維持した場合はtrue。
    bool translationLocked = false;
    // 可動域内に収めるために曲げ面や長軸回転の分配を変更した場合はtrue。
    bool usedAlternativePose = false;
};

namespace MotionIk
{
    /// <summary>IK可動域からの逸脱量を計測する。保存姿勢は矯正しない。</summary>
    /// <param name="part">部位。</param>
    /// <param name="rotation">検査するローカル回転。</param>
    /// <param name="bind">FBX基準回転。</param>
    /// <param name="reference">角度連続性の基準回転。</param>
    /// <returns>swing X、twist Y、swing Z/円錐の最大逸脱度数。全て0なら範囲内。</returns>
    DirectX::SimpleMath::Vector3 MeasureLimitViolation(MotionBodyPart part,
        const DirectX::SimpleMath::Quaternion& rotation, const DirectX::SimpleMath::Quaternion& bind,
        const DirectX::SimpleMath::Quaternion& reference);
    /// <summary>選択部位から、回転を保存できる親2点と対象点を決める。</summary>
    /// <param name="target">動かす部位。</param>
    /// <returns>対応チェーン。非対応部位はnullptr。</returns>
    const MotionIkChain* FindChain(MotionBodyPart target);

    /// <summary>開始姿勢から指定位置へ直線上で移動し、実FKで一致を検証した回転だけを返す。</summary>
    /// <param name="model">補助ノードも含む実骨階層。</param>
    /// <param name="basePose">ドラッグ開始姿勢。呼び出しで変更しない。</param>
    /// <param name="objectWorld">モデル本体のワールド変換。</param>
    /// <param name="chain">固定根元、中間、移動対象の編集部位。</param>
    /// <param name="target">要求したワールド位置。到達結果で上書きしない。</param>
    /// <param name="result">成功時の回転、到達位置と誤差。</param>
    /// <returns>実階層・変換が有効で、回転復元結果が位置解に一致すればtrue。</returns>
    bool Solve(const ModelResource& model, const SkeletonPose& basePose,
        const DirectX::SimpleMath::Matrix& objectWorld, const MotionIkChain& chain,
        const DirectX::SimpleMath::Vector3& target, MotionIkResult& result);
}
