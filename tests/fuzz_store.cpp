#include <cstdio>
#include <filesystem>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "note_store.hpp"

namespace {

[[nodiscard]] std::string random_text(std::mt19937& rng, int max_lines) {
  static const char* const words[] = {"設計", "メモ", "Rust", "C++", "安全", "速い", "paper",
                                      "ink",  "note", "テスト", "行",   "。"};
  std::uniform_int_distribution<int> line_count(1, max_lines);
  std::uniform_int_distribution<int> word_count(0, 6);
  std::uniform_int_distribution<std::size_t> word_index(0, std::size(words) - 1);
  std::string text;
  const int lines = line_count(rng);
  for (int line = 0; line < lines; ++line) {
    if (line == 0) text += "# ";
    const int count = word_count(rng);
    for (int word = 0; word < count; ++word) {
      text += words[word_index(rng)];
      text += ' ';
    }
    if (line + 1 < lines) text += '\n';
  }
  return text;
}

[[nodiscard]] std::filesystem::path make_temp_dir() {
  std::random_device device;
  const auto path =
      std::filesystem::temp_directory_path() / ("sumi-fuzz-" + std::to_string(device()));
  std::filesystem::create_directories(path);
  return path;
}

}  // namespace

int main() {
  const auto dir = make_temp_dir();
  std::mt19937 rng(0xC0FFEEU);
  std::map<std::string, std::string> model;
  int failures = 0;

  {
    sumi::NoteStore store(dir);
    if (!store.load()) return 1;

    std::uniform_int_distribution<int> op_dist(0, 99);
    for (int step = 0; step < 4000; ++step) {
      const int op = op_dist(rng);
      if (op < 35 || model.empty()) {
        const auto id = store.create();
        if (!id) {
          ++failures;
          break;
        }
        model.emplace(*id, std::string());
      } else if (op < 80) {
        std::uniform_int_distribution<std::size_t> pick(0, model.size() - 1);
        auto it = model.begin();
        std::advance(it, static_cast<std::ptrdiff_t>(pick(rng)));
        const std::string text = random_text(rng, 8);
        if (!store.update(it->first, text)) ++failures;
        it->second = text;
      } else if (op < 95) {
        std::uniform_int_distribution<std::size_t> pick(0, model.size() - 1);
        auto it = model.begin();
        std::advance(it, static_cast<std::ptrdiff_t>(pick(rng)));
        if (!store.remove(it->first)) ++failures;
        model.erase(it);
      } else {
        if (!store.load()) ++failures;
      }

      if (store.notes().size() != model.size()) ++failures;
      for (const auto& [id, body] : model) {
        const sumi::Note* note = store.find(id);
        if (note == nullptr || note->body != body) ++failures;
      }
      if (failures != 0) break;
    }

    if (!store.load()) ++failures;
    if (store.notes().size() != model.size()) ++failures;
    for (const auto& [id, body] : model) {
      const sumi::Note* note = store.find(id);
      if (note == nullptr || note->body != body) ++failures;
    }
  }

  std::filesystem::remove_all(dir);
  if (failures != 0) {
    std::fprintf(stderr, "fuzz_store: %d failure(s)\n", failures);
    return 1;
  }
  std::puts("fuzz_store: ok (4000 operations)");
  return 0;
}
