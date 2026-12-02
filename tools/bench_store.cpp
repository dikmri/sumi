#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

#include "note_store.hpp"

namespace {

using Clock = std::chrono::steady_clock;

[[nodiscard]] double median(std::vector<double> values) {
  if (values.empty()) return 0.0;
  std::sort(values.begin(), values.end());
  const std::size_t middle = values.size() / 2;
  if (values.size() % 2 == 0) return (values[middle - 1] + values[middle]) / 2.0;
  return values[middle];
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: sumi_bench <note-dir> <runs>\n");
    return 2;
  }
  const std::filesystem::path dir = argv[1];
  const int runs = std::max(1, std::atoi(argv[2]));

  std::vector<double> load_ms;
  std::vector<double> search_ms;
  std::vector<double> empty_search_ms;
  std::size_t note_count = 0;
  std::size_t hits = 0;

  for (int run = 0; run < runs; ++run) {
    sumi::NoteStore store(dir);
    const auto load_start = Clock::now();
    const bool ok = store.load();
    const auto load_end = Clock::now();
    if (!ok) {
      std::fprintf(stderr, "load failed\n");
      return 1;
    }
    note_count = store.notes().size();

    const auto search_start = Clock::now();
    const auto result = store.search("設計");
    const auto search_end = Clock::now();
    hits = result.size();

    const auto empty_start = Clock::now();
    const auto all = store.search("");
    const auto empty_end = Clock::now();
    if (all.size() != note_count) {
      std::fprintf(stderr, "empty search returned %zu of %zu\n", all.size(), note_count);
      return 1;
    }

    load_ms.push_back(std::chrono::duration<double, std::milli>(load_end - load_start).count());
    search_ms.push_back(
        std::chrono::duration<double, std::milli>(search_end - search_start).count());
    empty_search_ms.push_back(
        std::chrono::duration<double, std::milli>(empty_end - empty_start).count());
  }

  std::printf(
      "{\"notes\":%zu,\"hits\":%zu,\"load_ms\":%.3f,\"search_ms\":%.3f,"
      "\"empty_search_ms\":%.3f}\n",
      note_count, hits, median(load_ms), median(search_ms), median(empty_search_ms));
  return 0;
}
