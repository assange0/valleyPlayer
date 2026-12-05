#include "looppolicy.h"

namespace LoopPolicy {

int nextIndex(LoopMode mode, int current, int count)
{
    if (count <= 0 || current < 0 || current >= count)
        return -1;

    switch (mode) {
    case LoopMode::Sequential:
        // 顺序播放到最后一首就停，交给 controller 决定是否停止媒体。
        return current + 1 < count ? current + 1 : -1;
    case LoopMode::RepeatList:
        return (current + 1) % count;
    case LoopMode::RepeatOne:
        // EndOfMedia 时重播当前曲；手动 next 也按“重复当前曲”处理。
        return current;
    case LoopMode::Shuffle:
        // 真正的随机由 controller 负责；纯函数只给出确定的占位值。
        return current;
    }
    return -1;
}

int previousIndex(LoopMode mode, int current, int count)
{
    if (count <= 0 || current < 0 || current >= count)
        return -1;

    switch (mode) {
    case LoopMode::Sequential:
        // 与 next 对称：第一首之前没有上一首。
        return current > 0 ? current - 1 : -1;
    case LoopMode::RepeatList:
        return (current - 1 + count) % count;
    case LoopMode::RepeatOne:
        return current;
    case LoopMode::Shuffle:
        // 回退栈在 controller；这里返回 current 表示“不纯函数决定”。
        return current;
    }
    return -1;
}

} // namespace LoopPolicy