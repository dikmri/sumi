#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <string_view>

#include "note_store.hpp"

namespace {

int failures = 0;

void check(bool condition, const char* what) {
  if (!condition) {
    std::fprintf(stderr, "FAIL: %s\n", what);
    ++failures;
  }
}

[[nodiscard]] std::filesystem::path make_temp_dir() {
  std::random_device device;
  const auto name = "sumi-test-" + std::to_string(device());
  const auto path = std::filesystem::temp_directory_path() / name;
  std::filesystem::create_directories(path);
  return path;
}

[[nodiscard]] std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// True when every non-ASCII byte belongs to a well-formed sequence.
[[nodiscard]] bool valid_utf8(std::string_view text) {
  std::size_t i = 0;
  while (i < text.size()) {
    const auto c = static_cast<unsigned char>(text[i]);
    std::size_t need = 0;
    if (c < 0x80U) {
      ++i;
      continue;
    }
    if ((c & 0xE0U) == 0xC0U) need = 1;
    else if ((c & 0xF0U) == 0xE0U) need = 2;
    else if ((c & 0xF8U) == 0xF0U) need = 3;
    else return false;
    if (i + need >= text.size()) return false;
    for (std::size_t j = 1; j <= need; ++j) {
      if ((static_cast<unsigned char>(text[i + j]) & 0xC0U) != 0x80U) return false;
    }
    i += need + 1;
  }
  return true;
}

}  // namespace

int main() {
  const auto dir = make_temp_dir();
  {
    sumi::NoteStore store(dir);
    check(store.load(), "empty store loads");
    check(store.notes().empty(), "empty store has no notes");

    const auto id = store.create();
    check(id.has_value(), "create returns an id");
    if (!id) return 1;

    check(store.find(*id) != nullptr, "created note is in memory");
    check(store.update(*id, "# 設計メモ\n本文の一行目\n本文の二行目"), "update succeeds");
    const sumi::Note* note = store.find(*id);
    check(note != nullptr, "note still exists");
    if (note != nullptr) {
      check(note->title() == "設計メモ", "title comes from first line");
      check(note->preview() == "本文の一行目", "preview comes from second non-empty line");
      check(note->body.find("本文の二行目") != std::string::npos, "body is kept");
    }
    check(read_file(dir / (*id + ".md")) == "# 設計メモ\n本文の一行目\n本文の二行目",
          "file content matches");

    check(store.search("設計").size() == 1, "search finds Japanese");
    check(store.search("BODY").empty(), "missing ASCII query returns none");
    check(store.search("本文").size() == 1, "search finds body");
    check(store.update(*id, "Title\nBODY text"), "ASCII body update succeeds");
    check(store.search("body").size() == 1, "ASCII search is case insensitive");
    check(store.search("BODY").size() == 1, "ASCII search matches upper case");
    check(store.search("").size() == 1, "empty search returns all");
    check(store.search("missing").empty(), "missing search returns none");

    check(store.update(*id, "# 設計メモ\n更新後"), "second update succeeds");
    check(read_file(dir / (*id + ".md")) == "# 設計メモ\n更新後", "second update is on disk");

    sumi::NoteStore reloaded(dir);
    check(reloaded.load(), "reload succeeds");
    check(reloaded.notes().size() == 1, "reload sees one note");
    check(reloaded.find(*id) != nullptr, "reload keeps id");

    check(!store.remove("../escape"), "path traversal id is rejected");
    check(store.remove(*id), "remove succeeds");
    check(store.notes().empty(), "remove empties memory");
    check(!std::filesystem::exists(dir / (*id + ".md")), "remove deletes file");
  }

  check(sumi::NoteStore::make_title("") == "無題", "empty title");
  check(sumi::NoteStore::make_title("# 題\n本文") == "題", "hash prefix removed");
  check(sumi::NoteStore::make_title("\n\n  # 題  \n") == "題", "leading blank lines skipped");
  std::string long_body;
  for (int i = 0; i < 100; ++i) long_body += "あ";
  const std::string long_title = sumi::NoteStore::make_title(long_body);
  check(valid_utf8(long_title), "truncated title is valid UTF-8");
  check(long_title.size() <= 67, "truncated title has a byte limit");

  std::filesystem::remove_all(dir);
  if (failures != 0) {
    std::fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
  }
  std::puts("note_store_test: ok");
  return 0;
}
