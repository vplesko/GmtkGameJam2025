#define DBG_PRINT_LOC() fprintf(stderr, "%s:%d %s\n", __FILE__, __LINE__, __func__)

#define ARR_LEN(a) (sizeof(a) / sizeof(0[a]))

template<typename T>
bool between(T x, T lo, T hi) {
    return x >= lo && x <= hi;
}

template<typename T>
void clampInPlace(T &x, T lo, T hi) {
    if (x < lo) x = lo;
    if (x > hi) x = hi;
}

bool validIndex(size_t i, size_t sz) {
    return i < sz;
}

bool validIndex(int i, size_t sz) {
    return i >= 0 && (size_t)i < sz;
}

int sign(int x, int zeroSign = 0) {
    if (x > 0) return +1;
    if (x < 0) return -1;
    return zeroSign;
}

// WARNING: Assumes IEEE 754 representation of float!
int approxEq(float a, float b) {
    const int ulpsDiff = 8;

    int32_t ia, ib;
    memcpy(&ia, &a, sizeof(a));
    memcpy(&ib, &b, sizeof(b));

    if (ia < 0) ia = 0x80000000 - ia;
    if (ib < 0) ib = 0x80000000 - ib;

    return abs(ia - ib) < ulpsDiff;
}

template <typename T>
bool contains(std::span<const T> span, const T &val) {
    for (const T &el: span) {
        if (el == val) return true;
    }
    return false;
}

// not for public consumption
struct VectorBool2d {
    VectorBool2d(size_t w, size_t h) : width(w), bools(w * h, false) {}

    bool get(int x, int y) {
        size_t ind = index(x, y);
        assert(ind < bools.size());

        return bools[ind];
    }
    void set(int x, int y, bool val) {
        size_t ind = index(x, y);
        assert(ind < bools.size());

        bools[ind] = val;
    }

private:
    size_t index(int x, int y) {
        return width * y + x;
    }

    size_t width;
    std::vector<bool> bools;
};

