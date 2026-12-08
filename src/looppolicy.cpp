#include "looppolicy.h"

namespace LoopPolicy {

namespace {

bool validCurrent(int current, int count)
{
    return count > 0 && current >= 0 && current < count;
}

} // namespace

int nextIndex(Mode mode, int current, int count, bool manual)
{
    if (count <= 0)
        return -1;

    // 没有当前曲目时：手动上一首从末尾开始，其余从第一首开始。
    if (!validCurrent(current, count))
        return 0;

    switch (mode) {
    case Mode::Sequential:
        if (current + 1 < count)
            return current + 1;
        return manual ? 0 : -1;
    case Mode::LoopAll:
        return (current + 1) % count;
    case Mode::RepeatOnce:
        return manual ? (current + 1) % count : current;
    case Mode::Shuffle:
        return -1;
    }
    return -1;
}

int previousIndex(Mode mode, int current, int count, bool manual)
{
    if (count <= 0)
        return -1;

    if (!validCurrent(current, count))
        return count - 1;

    switch (mode) {
    case Mode::Sequential:
        if (current > 0)
            return current - 1;
        return manual ? count - 1 : -1;
    case Mode::LoopAll:
        return (current - 1 + count) % count;
    case Mode::RepeatOnce:
        return manual ? (current - 1 + count) % count : current;
    case Mode::Shuffle:
        return -1;
    }
    return -1;
}

} // namespace LoopPolicy