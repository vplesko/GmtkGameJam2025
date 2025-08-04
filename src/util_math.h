struct Vec2i {
    int x = 0, y = 0;

    static Vec2i zero() {
        return {0, 0};
    }

    bool isZero() const {
        return x == 0 && y == 0;
    }

    friend bool operator==(Vec2i lhs, Vec2i rhs) {
        return lhs.x == rhs.x && lhs.y == rhs.y;
    }

    friend Vec2i& operator+=(Vec2i &lhs, Vec2i rhs) {
        lhs.x += rhs.x;
        lhs.y += rhs.y;
        return lhs;
    }

    friend Vec2i operator+(Vec2i lhs, Vec2i rhs) {
        return lhs += rhs;
    }

    friend Vec2i& operator-=(Vec2i &lhs, Vec2i rhs) {
        lhs.x -= rhs.x;
        lhs.y -= rhs.y;
        return lhs;
    }

    friend Vec2i operator-(Vec2i lhs, Vec2i rhs) {
        return lhs -= rhs;
    }

    friend Vec2i& operator*=(Vec2i& vec, float scalar) {
        vec.x *= scalar;
        vec.y *= scalar;
        return vec;
    }

    friend Vec2i operator*(Vec2i vec, float scalar) {
        return vec *= scalar;
    }

    friend Vec2i operator*(float scalar, Vec2i vec) {
        return vec * scalar;
    }
};

struct Vec2 {
    float x = 0, y = 0;

    static Vec2 zero() {
        return {0, 0};
    }

    bool isZero() const {
        return x == 0 && y == 0;
    }

    float magnitudeSqr() const {
        return x * x + y * y;
    }

    float magnitude() const {
        return sqrt(magnitudeSqr());
    }

    Vec2 normalized() const {
        float magn = sqrt(x * x + y * y);
        assert(magn != 0);

        return {x / magn, y / magn};
    }

    Vec2 normalizedOrZero() const {
        return magnitudeSqr() == 0 ? zero() : normalized();
    }

    float dot(Vec2 vec) const {
        return x * vec.x + y * vec.y;
    }

    // angle is in radians with a right-hand coordinate system.
    Vec2 rotated(float angle) const {
        return {
            .x = this->x * cosf(angle) - this->y * sinf(angle),
            .y = this->x * sinf(angle) + this->y * cosf(angle)
        };
    }

    friend bool operator==(Vec2 lhs, Vec2 rhs) {
        return lhs.x == rhs.x && lhs.y == rhs.y;
    }

    friend Vec2& operator+=(Vec2 &lhs, Vec2 rhs) {
        lhs.x += rhs.x;
        lhs.y += rhs.y;
        return lhs;
    }

    friend Vec2 operator+(Vec2 lhs, Vec2 rhs) {
        return lhs += rhs;
    }

    friend Vec2& operator-=(Vec2 &lhs, Vec2 rhs) {
        lhs.x -= rhs.x;
        lhs.y -= rhs.y;
        return lhs;
    }

    friend Vec2 operator-(Vec2 lhs, Vec2 rhs) {
        return lhs -= rhs;
    }

    friend Vec2& operator*=(Vec2& vec, float scalar) {
        vec.x *= scalar;
        vec.y *= scalar;
        return vec;
    }

    friend Vec2 operator*(Vec2 vec, float scalar) {
        return vec *= scalar;
    }

    friend Vec2 operator*(float scalar, Vec2 vec) {
        return vec * scalar;
    }

    friend Vec2& operator/=(Vec2& vec, float scalar) {
        assert(scalar != 0);
        vec.x /= scalar;
        vec.y /= scalar;
        return vec;
    }

    friend Vec2 operator/(Vec2 vec, float scalar) {
        return vec /= scalar;
    }
};

int numDigits(int x) {
    assert(x >= 0);

    int cnt = 0;
    do {
        ++cnt;
        x /= 10;
    } while (x > 0);

    return cnt;
}

SDL_FRect getRectFCentered(Vec2 pos, Vec2 size) {
    return {
        pos.x - size.x / 2,
        pos.y - size.y / 2,
        size.x,
        size.y
    };
}
