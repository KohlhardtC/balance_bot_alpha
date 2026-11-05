// LogBuffer (docs/design.md): the newest lines of text in a fixed block of
// memory. Adding a line that doesn't fit drops the oldest whole lines. Lines
// sit in order from the start of the block, so the text is one piece; moving
// them down when full costs microseconds, and lines are rare.
#pragma once

#include <cstddef>
#include <cstring>
#include <string_view>

template <size_t Bytes>
class LogBuffer {
 public:
  // Adds a line, without its newline. One longer than the buffer is cut.
  void add(std::string_view line) {
    line = line.substr(0, Bytes - 1);  // leaves room for the newline
    const size_t needed = line.size() + 1;
    if (used_ + needed > Bytes) dropOldest(used_ + needed - Bytes);
    memcpy(bytes_ + used_, line.data(), line.size());
    used_ += line.size();
    bytes_[used_++] = '\n';
  }

  // The lines, oldest first, each ending in a newline. Not zero-terminated.
  std::string_view text() const { return {bytes_, used_}; }

 private:
  // Frees at least count bytes, ending on a line's end. Every line has a
  // newline, so the search always finds one.
  void dropOldest(size_t count) {
    const size_t keepFrom = text().find('\n', count - 1) + 1;
    memmove(bytes_, bytes_ + keepFrom, used_ - keepFrom);
    used_ -= keepFrom;
  }

  char bytes_[Bytes];
  size_t used_ = 0;
};
