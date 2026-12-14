// One HES per process; the counter hooks are installed on the pinned libgme source.
#include "gme.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

struct Irq {
    unsigned vector;
    uint64_t ticks = 0;
};
struct Stats {
    uint64_t count = 0, total = 0, peak = 0;
};
static std::vector<Irq> stack;
static Stats vblank, timer;
static std::vector<unsigned char> psg;

void husic_profile_psg(unsigned addr, unsigned data) {
    psg.push_back(addr & 0x0F);
    psg.push_back(data & 0xFF);
}

void husic_profile_add(long ticks) {
    if (ticks < 0) std::abort();
    if (!stack.empty()) stack.back().ticks += ticks;
}
void husic_profile_enter(unsigned vector) {
    if (stack.size() >= 32) std::abort();
    stack.push_back({vector, 0});
}
void husic_profile_exit() {
    if (stack.empty()) return;
    const auto irq = stack.back();
    stack.pop_back();
    Stats* stats = irq.vector == 8 ? &vblank : irq.vector == 10 ? &timer : nullptr;
    if (stats) {
        ++stats->count;
        stats->total += irq.ticks;
        stats->peak = std::max(stats->peak, irq.ticks);
    }
}

static void check(gme_err_t err) {
    if (err) {
        std::fprintf(stderr, "%s\n", err);
        std::exit(1);
    }
}

static void write_file(const char* path, const void* data, size_t size) {
    auto* file = std::fopen(path, "wb");
    if (!file || std::fwrite(data, 1, size, file) != size ||
        std::fclose(file)) check("Could not write measurement output");
}

int main(int argc, char* argv[]) {
    if (argc != 4) return 2;
    constexpr int samples = 44100 * 10 * 2;
    Music_Emu* emu = nullptr;
    check(gme_open_file(argv[1], &emu, 44100));
    gme_ignore_silence(emu, 1);
    check(gme_start_track(emu, 0));
    std::vector<short> pcm(samples);
    check(gme_play(emu, samples, pcm.data()));
    if (auto warning = gme_warning(emu)) check(warning);
    gme_delete(emu);
    if (std::all_of(pcm.begin(), pcm.end(), [](short v) { return !v; })) {
        check("Unexpected silent output");
    }
    if (psg.empty()) check("No PSG writes");
    write_file(argv[2], pcm.data(), pcm.size() * sizeof(short));
    write_file(argv[3], psg.data(), psg.size());
    for (auto s : {vblank, timer})
        std::printf(",%llu,%llu,%llu", (unsigned long long)s.count,
                    (unsigned long long)s.total, (unsigned long long)s.peak);
    std::puts("");
}
