/* Benchmark harness for uni-algo and other Unicode libraries.
 * License: Public Domain or MIT - choose whatever you want.
 * See LICENSE.md */

// Every benchmark program takes a list of UTF-8 text files.
// For each file X it reads X.nfc and X.nfd (the text in NFC and in NFD, made by make_inputs);
// X itself is only used for the name.
// Output is CSV on stdout: library,operation,file,mb_per_s,checksum
// mb_per_s is input bytes per second (10^6), best of several timed rounds.
// checksum is the result of one call (output length, count, etc.); it is only
// printed so a reader can sanity-check that a library did the expected work.

#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace bench {

inline std::string load_file(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    if (!f)
    {
        std::fprintf(stderr, "cannot open %s\n", path.c_str());
        std::exit(1);
    }
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// Prevents the compiler from removing the measured calls
inline volatile std::size_t sink = 0;

enum class input { nfc, nfd };

class runner
{
public:
    runner(const char* library, int argc, char** argv) : lib(library)
    {
        if (const char* r = std::getenv("BENCH_ROUNDS"))
            rounds = std::max(1, std::atoi(r));
        if (const char* t = std::getenv("BENCH_MIN_TIME"))
            min_time = std::max(0.001, std::atof(t));

        for (int i = 1; i < argc; ++i)
        {
            const std::string path = argv[i];
            const std::size_t slash = path.find_last_of("/\\");
            names.push_back(slash == std::string::npos ? path : path.substr(slash + 1));
            texts.push_back(load_file(path + ".nfc"));
            texts_nfd.push_back(load_file(path + ".nfd"));
        }
    }

    void run(const char* op, input which, const std::function<std::size_t(const std::string&)>& fn) const
    {
        for (std::size_t i = 0; i < names.size(); ++i)
        {
            const std::string& in = (which == input::nfd) ? texts_nfd[i] : texts[i];

            const std::size_t checksum = fn(in); // also a warm-up call

            double best = 1e30;
            for (int r = 0; r < rounds; ++r)
            {
                std::size_t iters = 0;
                double elapsed = 0;
                const auto t0 = std::chrono::steady_clock::now();
                do
                {
                    sink = sink + fn(in);
                    ++iters;
                    elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                }
                while (elapsed < min_time);
                best = std::min(best, elapsed / static_cast<double>(iters));
            }

            std::printf("%s,%s,%s,%.1f,%zu\n", lib.c_str(), op, names[i].c_str(),
                        static_cast<double>(in.size()) / best / 1e6, checksum);
            std::fflush(stdout);
        }
    }

private:
    std::string lib;
    std::vector<std::string> names, texts, texts_nfd;
    int rounds = 5;
    double min_time = 0.1;
};

} // namespace bench
