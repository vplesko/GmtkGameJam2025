struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 0xff;
};

SDL_Color getSdlColor(Color col) {
    return {col.r, col.g, col.b, col.a};
}

class SingleTimer {
public:
    constexpr SingleTimer() : period(0), countdown(0) {}

    explicit constexpr SingleTimer(float period_, bool start = true) :
        period(period_), countdown(start ? period_ : 0) {}

    bool done() const { return countdown <= 0; }

    bool update(float deltaTime) {
        if (!done()) countdown -= deltaTime;
        return done();
    }

    void reset() {
        countdown = period;
    }

    void cancel() { countdown = 0; }

private:
    float period = 0;
    float countdown = 0;
};

class RegularTimer {
public:
    constexpr RegularTimer() : period(0), countdown(0) {}

    explicit constexpr RegularTimer(float period_)
        : period(period_), countdown(period_) {}

    // Returns time over period, if met or exceeded. Otherwise, returns nullopt.
    // deltaTime is in seconds and should not be greater than period,
    // because there's currently no support for period being exceeded multiple
    // times.
    std::optional<float> update(float deltaTime) {
        assert(deltaTime <= period);

        countdown -= deltaTime;
        if (countdown <= 0) {
            float ret = abs(countdown);
            countdown += period;
            return ret;
        }
        return std::nullopt;
    }

    void reset() {
        countdown = period;
    }

private:
    float period = 0;
    float countdown = 0;
};

class EventCounterDiscrete {
public:
    constexpr EventCounterDiscrete() {}

    explicit constexpr EventCounterDiscrete(int window_) : window(window_) {}

    // Should be called before record() for the current tick.
    void advance() {
        ++tick;

        while (!events.empty() && events.front() + window < tick) {
            events.pop();
        }
    }

    void record() {
        events.push(tick);
    }

    int value() const {
        return events.size();
    }

private:
    int64_t tick = 0;
    int window = 0;
    std::queue<int64_t> events;
};
