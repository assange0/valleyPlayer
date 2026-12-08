#ifndef LOOPPOLICY_H
#define LOOPPOLICY_H

/*
 * 纯函数播放顺序策略。
 *
 * 这里不碰 QMediaPlayer、随机数和播放列表，只回答“给定当前下标、曲目数、
 * 模式，下一个/上一个下标是什么”。这样四种模式的边界可以穷举测试，
 * controller 只负责把结果应用到媒体后端。
 *
 * 数值与 PlayerController::PlaybackMode 保持一致（1..4），QML 也使用这些值。
 */
namespace LoopPolicy {

enum class Mode : int {
    RepeatOnce = 1,
    Sequential = 2,
    LoopAll = 3,
    Shuffle = 4
};

// manual=true 表示用户点击上一首/下一首，允许首尾循环；
// manual=false 表示自动播完一首后的行为，Sequential 到末尾返回 -1。
// Shuffle 返回 -1，由 controller 用随机数决定。
int nextIndex(Mode mode, int current, int count, bool manual);
int previousIndex(Mode mode, int current, int count, bool manual);

} // namespace LoopPolicy

#endif // LOOPPOLICY_H