#pragma once

namespace memento {
struct Pad {
    bool lb, right;
    int lt, rt;
};

struct Trigger {
    bool down = true; // never count a trigger already held on entry
    bool update(int raw) {
        if (raw <= 24) down = false;
        if (down || raw < 96) return false;
        return down = true;
    }
};

enum class Phase { Idle, Wheel, WaitRelease, Ready, Held, Complete };
struct Probe {
    Phase phase = Phase::Idle;
    Trigger left, right;
    bool selected = false;
    int neutral = 0;
    bool blocksAttack() const {
        return phase == Phase::WaitRelease || phase == Phase::Ready ||
               phase == Phase::Held || phase == Phase::Complete;
    }
    // Virtual two-position test only. LB + right stick right represents the fist tile.
    void sample(Pad p) {
        bool l = left.update(p.lt), r = right.update(p.rt);
        if (p.lb) {
            if (phase != Phase::Wheel || !p.right) selected = false;
            phase = Phase::Wheel;
            if (p.right && (l != r) && !(left.down && right.down))
                selected = !selected;
            return;
        }
        if (phase == Phase::Wheel) {
            neutral = 0;
            phase = selected ? Phase::WaitRelease : Phase::Idle;
            return;
        }
        if (phase == Phase::WaitRelease) {
            neutral = p.rt <= 24 ? neutral + 1 : 0;
            if (neutral >= 2) phase = Phase::Ready;
        } else if (phase == Phase::Ready && r) {
            phase = Phase::Held;
        } else if (phase == Phase::Held && !right.down) {
            phase = Phase::Complete;
        } else if (phase == Phase::Complete) {
            phase = Phase::Idle;
        }
    }
};
}
