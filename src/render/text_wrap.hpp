#pragma once

#include "render/renderer.hpp"

namespace gr
{

// Measure the rendered words, including outline and slant, before breaking
// a hint or a subtitle across lines.
inline std::vector<std::string> wrapText(Renderer& r, const std::string& text, const TextStyle& style, float maxWidth)
{
  std::vector<std::string> lines;
  std::string line, word;
  auto fits = [&](const std::string& s) { return float(r.text(s, style).w()) <= maxWidth; };
  for (std::size_t i = 0; i <= text.size(); ++i)
  {
    if (i < text.size() && text[i] != ' ')
    {
      word += text[i];
      continue;
    }
    if (word.empty())
      continue;
    const std::string longer = line.empty() ? word : line + " " + word;
    if (!line.empty() && !fits(longer))
    {
      lines.push_back(line);
      line = word;
    }
    else
      line = longer;
    word.clear();
  }
  if (!line.empty())
    lines.push_back(line);
  return lines;
}

} // namespace gr
