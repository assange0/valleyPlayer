#pragma once

namespace LoopPolicy {

/*
 * 纯函数版循环策略：只回答“给定当前下标、曲目数、循环模式，下一个/上一个
 * 下标是什么”。它不碰 QMediaPlayer、不碰随机数、不碰历史栈——这些副作用
 * 全部留给 PlayerController，才能用 QTest 对四种模式的边界做穷举。
 *
 * Shuffle 需要随机数和 previous 回退栈，无法是纯函数；这里的 next/previous
 * 对 Shuffle 返回 current 作为占位，controller 会用自己的随机逻辑覆盖。
 */
enum class LoopMode {
    Sequential,
    RepeatList,
    RepeatOne,
    Shuffle
};

// 返回 -1 表示“越界/不能继续”，controller 据此停止；其余返回有效下标。
// 约定：count <= 0 或 current 不在 [0, count) 时返回 -1。
int nextIndex(LoopMode mode, int current, int count);
int previousIndex(LoopMode mode, int current, int count);

} // namespace LoopPolicy