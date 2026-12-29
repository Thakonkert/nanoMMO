#include "client/ui/page_letters.h"

#ifdef __EMSCRIPTEN__
#include <array>
#include <cstddef>
#include <vector>

#include <emscripten.h>
#include <imgui.h>
#include <imgui_internal.h>

// clang-format off
// box gets the advance and the left, top, right and bottom edges from the start
// of the baseline, in pixels.
EM_JS(void, MeasurePageLetter,
      (int letter, double pixels, int weight, float* box), {
  const drawn = Module["nanommoLetters"] ||= document.createElement("canvas")
      .getContext("2d", { willReadFrequently: true });
  drawn.font = weight + " " + pixels + "px system-ui, sans-serif";
  const size = drawn.measureText(String.fromCodePoint(letter));
  HEAPF32.set([
    size.width,
    Math.floor(-size.actualBoundingBoxLeft),
    Math.floor(-size.actualBoundingBoxAscent),
    Math.ceil(size.actualBoundingBoxRight),
    Math.ceil(size.actualBoundingBoxDescent),
  ], box >> 2);
});
// Writes width * height bytes of coverage.
EM_JS(void, DrawPageLetter,
      (int letter, double pixels, int weight, int left, int top, int width,
       int height, unsigned char* coverage), {
  const drawn = Module["nanommoLetters"];
  drawn.canvas.width = width;
  drawn.canvas.height = height;
  // The new size resets the font.
  drawn.font = weight + " " + pixels + "px system-ui, sans-serif";
  drawn.fillStyle = "#fff";
  drawn.fillText(String.fromCodePoint(letter), -left, -top);
  const { data } = drawn.getImageData(0, 0, width, height);
  for (let i = 0; i < width * height; ++i) {
    HEAPU8[coverage + i] = data[4 * i + 3];
  }
});
// clang-format on
#endif

namespace nanommo {

bool LetterOfThePage(int letter) {
  constexpr int kFirst = 0xA0;
  constexpr int kSurrogates = 0xD800;
  constexpr int kPrivateEnd = 0xF900;
  constexpr int kReplacement = 0xFFFD;
  return letter >= kFirst && letter < kReplacement &&
         (letter < kSurrogates || letter >= kPrivateEnd);
}

#ifdef __EMSCRIPTEN__
namespace {

// Of the height of a line, as in Commissioner.
constexpr float kEm = 0.82f;

bool LoadLetter(ImFontAtlas* atlas, ImFontConfig* source, ImFontBaked* baked,
                void* /*data*/, int letter, ImFontGlyph* glyph,
                float* advance) {
  const float density = source->RasterizerDensity * baked->RasterizerDensity;
  const float pixels = kEm * baked->Size * density;
  const auto weight = static_cast<int>(source->FontLoaderFlags);
  std::array<float, 5> box{};
  MeasurePageLetter(letter, pixels, weight, box.data());
  const auto [width, left, top, right, bottom] = box;
  if (advance != nullptr) {
    *advance = width / density;
    return true;
  }
  glyph->AdvanceX = width / density;
  const int across = static_cast<int>(right - left);
  const int down = static_cast<int>(bottom - top);
  if (across <= 0 || down <= 0) {
    return true;
  }
  const ImFontAtlasRectId place = ImFontAtlasPackAddRect(atlas, across, down);
  if (place == ImFontAtlasRectId_Invalid) {
    return false;
  }
  std::vector<unsigned char> coverage(static_cast<std::size_t>(across) *
                                      static_cast<std::size_t>(down));
  DrawPageLetter(letter, pixels, weight, static_cast<int>(left),
                 static_cast<int>(top), across, down, coverage.data());
  const float baseline = ImFloor(baked->Ascent + 0.5f);
  glyph->X0 = left / density;
  glyph->Y0 = top / density + baseline;
  glyph->X1 = right / density;
  glyph->Y1 = bottom / density + baseline;
  glyph->Visible = true;
  glyph->PackId = place;
  ImFontAtlasBakedSetFontGlyphBitmap(
      atlas, baked, source, glyph, ImFontAtlasPackGetRect(atlas, place),
      coverage.data(), ImTextureFormat_Alpha8, across);
  return true;
}

const ImFontLoader& PageFonts() {
  static const ImFontLoader fonts = [] {
    ImFontLoader loader;
    loader.Name = "browser";
    loader.FontSrcGetGlyphIndexFromCodepoint =
        [](ImFontAtlas* /*atlas*/, ImFontConfig* /*source*/, ImWchar letter) {
          return LetterOfThePage(letter) ? static_cast<int>(letter) : 0;
        };
    loader.FontSrcContainsGlyph = [](ImFontAtlas* /*atlas*/,
                                     ImFontConfig* /*source*/,
                                     int letter) { return letter > 0; };
    loader.FontBakedLoadGlyph = LoadLetter;
    return loader;
  }();
  return fonts;
}

}  // namespace

void AddPageLetters(float size, int weight) {
  ImFontConfig config;
  config.MergeMode = true;
  config.SizePixels = size;
  config.PixelSnapH = true;
  config.FontLoader = &PageFonts();
  config.FontLoaderFlags = static_cast<unsigned int>(weight);
  ImGui::GetIO().Fonts->AddFont(&config);
}
#else
void AddPageLetters(float /*size*/, int /*weight*/) {}
#endif

}  // namespace nanommo
