#pragma once

struct SLength {
    double value = 0;
    bool percent = false;

    double resolve(double extent) const {
        return percent ? value / 100.0 * extent : value;
    }
};

struct SLength2 {
    SLength x, y;
};
