// @TODO use a better RNG
void seedRand() {
    srand(time(nullptr));
}

// Returns a random number in range [0, n).
int getRand(int n) {
    assert(n > 0);
    return (int)(rand() / (RAND_MAX + 1.0) * n);
}

// Returns a random number in range [0, n).
size_t getRand(size_t n) {
    assert(n > 0);
    return (size_t)(rand() / (RAND_MAX + 1.0) * n);
}

// Returns true with a chance of `nom` / `denom`.
bool getRandChance(int nom, int denom) {
    assert(nom > 0);
    assert(denom > 0);
    assert(nom <= denom);
    return getRand(denom) < nom;
}

template<typename T>
const T& pickRand(std::span<const T> span) {
    return span[getRand(span.size())];
}

template <typename T>
void shuffle(std::span<T> span) {
    for (size_t i = 1; i < span.size(); ++i) {
        size_t j = getRand(i + 1);
        std::swap(span[i], span[j]);
    }
}
