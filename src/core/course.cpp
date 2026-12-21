#include "course.hpp"
#include "course-aliases.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <string_view>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#include <MemoryBuffer.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#elif defined(__APPLE__)
#include "mac-ocr.hpp"
#endif

namespace quickscore {
namespace {

struct CourseEntry {
  const char *canonical;
  const char *inGame;
};

constexpr CourseEntry kCourseDefinitions[] = {
    {"マリオカートスタジアム", "マリオカートスタジアム"},
    {"ウォーターパーク", "ウォーターパーク"},
    {"スイーツキャニオン", "スイーツキャニオン"},
    {"ドッスンいせき", "ドッスンいせき"},
    {"マリオサーキット", "マリオサーキット"},
    {"キノピオハーバー", "キノピオハーバー"},
    {"ねじれマンション", "ねじれマンション"},
    {"ヘイホーこうざん", "ヘイホーこうざん"},
    {"サンシャインくうこう", "サンシャインくうこう"},
    {"ドルフィンみさき", "ドルフィンみさき"},
    {"エレクトロドリーム", "エレクトロドリーム"},
    {"ワリオスノーマウンテン", "ワリオスノーマウンテン"},
    {"スカイガーデン", "スカイガーデン"},
    {"ホネホネさばく", "ホネホネさばく"},
    {"クッパキャッスル", "クッパキャッスル"},
    {"レインボーロード", "レインボーロード"},
    {"モーモーカントリー", "Wiiモーモーカントリー"},
    {"GBAマリオサーキット", "GBAマリオサーキット"},
    {"プクプクビーチ", "DSプクプクビーチ"},
    {"キノピオハイウェイ", "N64キノピオハイウェイ"},
    {"カラカラさばく", "GCカラカラさばく"},
    {"ドーナツへいや3", "SFCドーナツへいや3"},
    {"ピーチサーキット", "N64ピーチサーキット"},
    {"DKジャングル", "3DSDKジャングル"},
    {"ワリオスタジアム", "DSワリオスタジアム"},
    {"シャーベットランド", "GCシャーベットランド"},
    {"ミュージックパーク", "3DSミュージックパーク"},
    {"ヨッシーバレー", "N64ヨッシーバレー"},
    {"チクタクロック", "DSチクタクロック"},
    {"パックンスライダー", "3DSパックンスライダー"},
    {"グラグラかざん", "Wiiグラグラかざん"},
    {"64レインボーロード", "N64レインボーロード"},
    {"ヨッシーサーキット", "GCヨッシーサーキット"},
    {"エキサイトバイク", "エキサイトバイク"},
    {"ドラゴンロード", "ドラゴンロード"},
    {"ミュートシティ", "ミュートシティ"},
    {"ワリオこうざん", "Wiiワリオこうざん"},
    {"SFCレインボーロード", "SFCレインボーロード"},
    {"ツルツルツイスター", "ツルツルツイスター"},
    {"ハイラルサーキット", "ハイラルサーキット"},
    {"ベビィパーク", "GCベビィパーク"},
    {"チーズランド", "GBAチーズランド"},
    {"ネイチャーロード", "ネイチャーロード"},
    {"どうぶつの森", "どうぶつの森"},
    {"ネオクッパシティ", "3DSネオクッパシティ"},
    {"リボンロード", "GBAリボンロード"},
    {"リンリンメトロ", "リンリンメトロ"},
    {"ビッグブルー", "ビッグブルー"},
    {"パリプロムナード", "Tourパリプロムナード"},
    {"キノピオサーキット", "3DSキノピオサーキット"},
    {"チョコマウンテン", "N64チョコマウンテン"},
    {"ココナッツモール", "Wiiココナッツモール"},
    {"トーキョースクランブル", "Tourトーキョースクランブル"},
    {"キノコリッジウェイ", "DSキノコリッジウェイ"},
    {"GBAスカイガーデン", "GBAスカイガーデン"},
    {"ニンニンドージョー", "Tourニンニンドージョー"},
    {"ニューヨークドリーム", "Tourニューヨークドリーム"},
    {"SFCマリオサーキット3", "SFCマリオサーキット3"},
    {"64カラカラさばく", "N64カラカラさばく"},
    {"ワルイージピンボール", "DSワルイージピンボール"},
    {"シドニーサンシャイン", "Tourシドニーサンシャイン"},
    {"スノーランド", "GBAスノーランド"},
    {"キノコキャニオン", "Wiiキノコキャニオン"},
    {"アイスビルディング", "アイスビルディング"},
    {"ロンドンアベニュー", "Tourロンドンアベニュー"},
    {"テレサレイク", "GBAテレサレイク"},
    {"ロックロックマウンテン", "3DSロックロックマウンテン"},
    {"メイプルツリーハウス", "Wiiメイプルツリーハウス"},
    {"ベルリンシュトラーセ", "Tourベルリンシュトラーセ"},
    {"ピーチガーデン", "DSピーチガーデン"},
    {"メリーメリーマウンテン", "Tourメリーメリーマウンテン"},
    {"3DSレインボーロード", "3DSレインボーロード"},
    {"アムステルダムブルーム", "Tourアムステルダムブルーム"},
    {"リバーサイドパーク", "GBAリバーサイドパーク"},
    {"DKスノーボードクロス", "WiiDKスノーボードクロス"},
    {"ヨッシーアイランド", "ヨッシーアイランド"},
    {"バンコクラッシュ", "Tourバンコクラッシュ"},
    {"DSマリオサーキット", "DSマリオサーキット"},
    {"ワルイージスタジアム", "GCワルイージスタジアム"},
    {"シンガポールスプラッシュ", "Tourシンガポールスプラッシュ"},
    {"アテネポリス", "Tourアテネポリス"},
    {"デイジークルーザー", "GCデイジークルーザー"},
    {"ムーンリッジ&ハイウェイ", "Wiiムーンリッジ&ハイウェイ"},
    {"シャボンロード", "シャボンロード"},
    {"ロサンゼルスコースト", "Tourロサンゼルスコースト"},
    {"サンセットこうや", "GBAサンセットこうや"},
    {"ノコノコみさき", "Wiiノコノコみさき"},
    {"バンクーバーバレー", "Tourバンクーバーバレー"},
    {"ローマアバンティ", "Tourローマアバンティ"},
    {"DKマウンテン", "GCDKマウンテン"},
    {"デイジーサーキット", "Wiiデイジーサーキット"},
    {"パックンしんでん", "Tourパックンしんでん"},
    {"マドリードグランデ", "Tourマドリードグランデ"},
    {"ロゼッタプラネット", "3DSロゼッタプラネット"},
    {"クッパじょう3", "SFCクッパじょう3"},
    {"Wiiレインボーロード", "Wiiレインボーロード"},
};

QImage ensureHdArgb32(const QImage &source) {
  if (source.isNull())
    return {};
  QImage img = source;
  if (img.width() != 1920 || img.height() != 1080)
    img = img.scaled(1920, 1080, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
  if (img.format() != QImage::Format_ARGB32 && img.format() != QImage::Format_ARGB32_Premultiplied &&
      img.format() != QImage::Format_RGB32) {
    img = img.convertToFormat(QImage::Format_ARGB32);
  }
  return img;
}

std::string normalizeText(const std::string &str) {
  std::string out;
  out.reserve(str.size());
  for (size_t i = 0; i < str.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(str[i]);
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
      continue;
    if (c == 0xE3 && i + 2 < str.size() && static_cast<unsigned char>(str[i + 1]) == 0x80 &&
        static_cast<unsigned char>(str[i + 2]) == 0x80) {
      i += 2;
      continue;
    }
    out.push_back(str[i]);
  }
  return out;
}

std::u32string toNormalizedCodepoints(const std::string &text) {
  std::u32string out;
  out.reserve(text.size());
  for (size_t i = 0; i < text.size();) {
    const auto c = static_cast<unsigned char>(text[i++]);
    char32_t cp = c;
    int remaining = 0;
    if (c >= 0xc2 && c <= 0xdf) {
      cp = c & 0x1f;
      remaining = 1;
    } else if (c >= 0xe0 && c <= 0xef) {
      cp = c & 0x0f;
      remaining = 2;
    } else if (c >= 0xf0 && c <= 0xf4) {
      cp = c & 0x07;
      remaining = 3;
    } else if (c >= 0x80) {
      return {};
    }
    if (i + static_cast<size_t>(remaining) > text.size())
      return {};
    for (int k = 0; k < remaining; ++k) {
      const auto b = static_cast<unsigned char>(text[i++]);
      if ((b & 0xc0) != 0x80)
        return {};
      cp = (cp << 6) | (b & 0x3f);
    }
    if ((remaining == 1 && cp < 0x80) || (remaining == 2 && cp < 0x800) ||
        (remaining == 3 && cp < 0x10000) || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
      return {};
    if (cp == U' ' || cp == U'\t' || cp == U'\r' || cp == U'\n' || cp == 0x3000)
      continue;
    if (cp >= 0xff01 && cp <= 0xff5e)
      cp -= 0xfee0;
    if (cp >= U'a' && cp <= U'z')
      cp -= 32;
    constexpr std::u32string_view kSmallKana = U"ァィゥェォッャュョヮヵヶ";
    constexpr std::u32string_view kLargeKana = U"アイウエオツヤユヨワカケ";
    const auto pos = kSmallKana.find(cp);
    if (pos != std::u32string_view::npos)
      cp = kLargeKana[pos];
    out.push_back(cp);
  }
  return out;
}

std::string normalizeCourseAliasKey(const std::string &text) {
  const QString norm = QString::fromStdString(text).normalized(QString::NormalizationForm_KC);
  const auto rawU32 = norm.toUcs4();
  std::u32string u32;
  u32.reserve(rawU32.size());
  for (uint32_t cp : rawU32) {
    if (cp == U' ' || cp == U'\t' || cp == U'\r' || cp == U'\n' || cp == 0x3000)
      continue;
    if (cp >= U'a' && cp <= U'z')
      cp -= 32;
    else if (cp >= 0x3041 && cp <= 0x3096)
      cp += 0x60;
    constexpr std::u32string_view kSmallKana = U"ァィゥェォッャュョヮヵヶ";
    constexpr std::u32string_view kLargeKana = U"アイウエオツヤユヨワカケ";
    const auto pos = kSmallKana.find(static_cast<char32_t>(cp));
    if (pos != std::u32string_view::npos)
      cp = kLargeKana[pos];
    u32.push_back(static_cast<char32_t>(cp));
  }
  return QString::fromUcs4(reinterpret_cast<const char32_t *>(u32.data()), int(u32.size()))
      .toStdString();
}

struct CourseTitle {
  std::u32string prefix;
  std::u32string body;
};

CourseTitle splitTitle(const std::string &text) {
  const auto clean = toNormalizedCodepoints(text);
  for (const auto *prefix :
       {U"3DS", U"N64", U"64", U"GBA", U"WII", U"SFC", U"5FC", U"SEC", U"GC", U"DS", U"TOUR"}) {
    const std::u32string p = prefix;
    if (clean.rfind(p, 0) == 0) {
      std::u32string norm = p;
      if (p == U"64")
        norm = U"N64";
      else if (p == U"5FC" || p == U"SEC")
        norm = U"SFC";
      return {norm, clean.substr(p.size())};
    }
  }
  return {{}, clean};
}

char32_t unvoicedKana(char32_t c) {
  constexpr std::u32string_view marked = U"ガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポヴ";
  constexpr std::u32string_view plain = U"カキクケコサシスセソタチツテトハヒフヘホハヒフヘホウ";
  const auto pos = marked.find(c);
  return pos == std::u32string_view::npos ? c : plain[pos];
}

int orderedEditScore(const std::u32string &a, const std::u32string &b) {
  if (a.size() < 4 || b.empty() ||
      std::min(a.size(), b.size()) * 100 < std::max(a.size(), b.size()) * 65)
    return 0;
  std::vector<double> previous(b.size() + 1), current(b.size() + 1);
  for (size_t j = 0; j <= b.size(); ++j)
    previous[j] = static_cast<double>(j);
  for (size_t i = 1; i <= a.size(); ++i) {
    current[0] = static_cast<double>(i);
    for (size_t j = 1; j <= b.size(); ++j) {
      const double substitution =
          a[i - 1] == b[j - 1] ? 0.0 : (unvoicedKana(a[i - 1]) == unvoicedKana(b[j - 1]) ? 0.25 : 1.0);
      current[j] = std::min({previous[j] + 1.0, current[j - 1] + 1.0, previous[j - 1] + substitution});
    }
    previous.swap(current);
  }
  return static_cast<int>(
      std::lround(10000.0 * (1.0 - previous.back() / static_cast<double>(std::max(a.size(), b.size())))));
}

struct PreparedCourseEntry {
  const char *canonical;
  CourseTitle game;
  CourseTitle canon;
  bool isSfcMc3{false};
};

const std::vector<PreparedCourseEntry> &preparedCourses() {
  static const std::vector<PreparedCourseEntry> entries = [] {
    std::vector<PreparedCourseEntry> out;
    out.reserve(std::size(kCourseDefinitions));
    for (const auto &entry : kCourseDefinitions) {
      out.push_back({
          entry.canonical,
          splitTitle(entry.inGame),
          splitTitle(entry.canonical),
          std::strcmp(entry.canonical, "SFCマリオサーキット3") == 0,
      });
    }
    return out;
  }();
  return entries;
}

int scoreEntry(const CourseTitle &input, const PreparedCourseEntry &entry) {
  if (!input.prefix.empty() && input.prefix != entry.game.prefix)
    return 0;
  const bool gba = input.prefix == U"GBA";
  if (std::strcmp(entry.canonical, "GBAスカイガーデン") == 0 && !gba)
    return 0;
  if (std::strcmp(entry.canonical, "スカイガーデン") == 0 && gba)
    return 0;
  int best = std::max(orderedEditScore(input.body, entry.game.body),
                      orderedEditScore(input.body, entry.canon.body));
  // Exception: "SFCマリオサーキット3" has a unique trailing '3' in its body,
  // and Windows OCR frequently drops the far-left "SFC" badge.
  if (input.prefix.empty() && !entry.canon.prefix.empty() && !entry.isSfcMc3)
    best = std::max(0, best - 1200);
  return best;
}

} // namespace

struct CourseRecognizer::Impl {
#ifdef _WIN32
  winrt::Windows::Media::Ocr::OcrEngine engine{nullptr};
  bool engineAttempted{false};
  std::string engineLang;
  std::string lastError;
  winrt::Windows::Media::Ocr::OcrEngine &ensureEngine() {
    static thread_local const bool init = [] {
      try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
      } catch (...) {
      }
      return true;
    }();
    (void)init;
    if (!engineAttempted) {
      engineAttempted = true;
      try {
        winrt::Windows::Globalization::Language lang(L"ja");
        engine = winrt::Windows::Media::Ocr::OcrEngine::TryCreateFromLanguage(lang);
        if (!engine)
          engine = winrt::Windows::Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
        if (engine)
          engineLang = winrt::to_string(engine.RecognizerLanguage().LanguageTag());
        else
          lastError = "OcrEngine null";
      } catch (const winrt::hresult_error &e) {
        lastError = winrt::to_string(e.message());
      } catch (...) {
        lastError = "ensureEngine unknown exception";
      }
    }
    return engine;
  }
#endif
};

CourseRecognizer::CourseRecognizer() : impl_(std::make_unique<Impl>()) {}
CourseRecognizer::~CourseRecognizer() = default;

bool CourseRecognizer::isJapaneseOcrAvailable() {
#ifdef _WIN32
  try {
    winrt::Windows::Globalization::Language lang(L"ja");
    return winrt::Windows::Media::Ocr::OcrEngine::IsLanguageSupported(lang);
  } catch (...) {
    return false;
  }
#else
  return true;
#endif
}

bool CourseRecognizer::isCourseScreen(const QImage &source) {
  if (source.isNull() || source.width() <= 0 || source.height() <= 0)
    return false;

  auto sampleAvgRgb = [&](int x1920, int y1080) -> std::array<int, 3> {
    const int cx = std::clamp(static_cast<int>(std::lround(x1920 * double(source.width()) / 1920.0)),
                              0, source.width() - 1);
    const int cy = std::clamp(static_cast<int>(std::lround(y1080 * double(source.height()) / 1080.0)),
                              0, source.height() - 1);
    int rSum = 0, gSum = 0, bSum = 0, count = 0;
    for (int dy = -1; dy <= 1; ++dy) {
      const int sy = std::clamp(cy + dy, 0, source.height() - 1);
      for (int dx = -1; dx <= 1; ++dx) {
        const int sx = std::clamp(cx + dx, 0, source.width() - 1);
        const QRgb p = source.pixel(sx, sy);
        rSum += qRed(p);
        gSum += qGreen(p);
        bSum += qBlue(p);
        ++count;
      }
    }
    return {rSum / count, gSum / count, bSum / count};
  };

  auto lumaOf = [](const std::array<int, 3> &c) -> int {
    return (c[0] + c[1] + c[2]) / 3;
  };

  int topMax = 0, botMax = 0;
  int edgeLumaSum = 0;
  for (int x : {600, 960, 1300}) {
    const auto top = sampleAvgRgb(x, 900);
    topMax = std::max({topMax, top[0], top[1], top[2]});
    edgeLumaSum += lumaOf(top);
    const auto bot = sampleAvgRgb(x, 1060);
    botMax = std::max({botMax, bot[0], bot[1], bot[2]});
    edgeLumaSum += lumaOf(bot);
  }
  const int edgeLuma = edgeLumaSum / 6;

  // Collect strip interior samples (10 points across y=956 and y=1024).
  std::array<std::array<int, 3>, 10> stripRgb{};
  std::array<int, 10> stripLuma{};
  int stripIdx = 0;
  int strictGrayCount = 0;
  for (int y : {956, 1024}) {
    for (int x : {600, 750, 900, 1050, 1200}) {
      const auto p = sampleAvgRgb(x, y);
      stripRgb[size_t(stripIdx)] = p;
      stripLuma[size_t(stripIdx)] = lumaOf(p);
      const int minv = std::min({p[0], p[1], p[2]});
      const int maxv = std::max({p[0], p[1], p[2]});
      if (minv >= 120 && maxv <= 220 && (maxv - minv) <= 28)
        ++strictGrayCount;
      ++stripIdx;
    }
  }

  // Fast path: original strict neutral-gray rule (0 extra overhead on standard captures).
  if (topMax <= 55 && botMax <= 55 && strictGrayCount >= 8)
    return true;

  // Filter / color-range / gamma tolerant path:
  // Accept tinted/shifted banners if top & bottom edges remain dark relative to a uniform bright strip.
  if (topMax > 90 || botMax > 90 || edgeLuma > 65)
    return false;

  // Estimate strip median luminance and color cast from the samples.
  std::array<int, 10> sortedLuma = stripLuma;
  std::sort(sortedLuma.begin(), sortedLuma.end());
  const int medLuma = (sortedLuma[4] + sortedLuma[5]) / 2;

  // Must be clearly brighter than the dark framing above & below the banner.
  if (medLuma < 85 || medLuma > 245 || (medLuma - edgeLuma) < 55)
    return false;

  // Compute median RGB cast of the strip so color-graded / LUT / warm / cool filters pass
  // while colorful random gameplay frames are still rejected.
  std::array<int, 10> rs{}, gs{}, bs{};
  for (size_t i = 0; i < 10; ++i) {
    rs[i] = stripRgb[i][0];
    gs[i] = stripRgb[i][1];
    bs[i] = stripRgb[i][2];
  }
  std::sort(rs.begin(), rs.end());
  std::sort(gs.begin(), gs.end());
  std::sort(bs.begin(), bs.end());
  const int medR = (rs[4] + rs[5]) / 2;
  const int medG = (gs[4] + gs[5]) / 2;
  const int medB = (bs[4] + bs[5]) / 2;
  const int medChroma = std::max({medR, medG, medB}) - std::min({medR, medG, medB});
  if (medChroma > 75)
    return false;

  int consistentCount = 0;
  for (size_t i = 0; i < 10; ++i) {
    const auto &p = stripRgb[i];
    const int dLuma = std::abs(stripLuma[i] - medLuma);
    const int dCast =
        (std::abs(p[0] - medR) + std::abs(p[1] - medG) + std::abs(p[2] - medB)) / 3;
    if (dLuma <= 35 && dCast <= 28)
      ++consistentCount;
  }
  return consistentCount >= 8;
}

std::string CourseRecognizer::describeCourseScreenCheck(const QImage &source) {
  if (source.isNull() || source.width() <= 0 || source.height() <= 0)
    return "null_image";

  auto sampleAvgRgb = [&](int x1920, int y1080) -> std::array<int, 3> {
    const int cx = std::clamp(static_cast<int>(std::lround(x1920 * double(source.width()) / 1920.0)),
                              0, source.width() - 1);
    const int cy = std::clamp(static_cast<int>(std::lround(y1080 * double(source.height()) / 1080.0)),
                              0, source.height() - 1);
    int rSum = 0, gSum = 0, bSum = 0, count = 0;
    for (int dy = -1; dy <= 1; ++dy) {
      const int sy = std::clamp(cy + dy, 0, source.height() - 1);
      for (int dx = -1; dx <= 1; ++dx) {
        const int sx = std::clamp(cx + dx, 0, source.width() - 1);
        const QRgb p = source.pixel(sx, sy);
        rSum += qRed(p);
        gSum += qGreen(p);
        bSum += qBlue(p);
        ++count;
      }
    }
    return {rSum / count, gSum / count, bSum / count};
  };

  int topMax = 0, botMax = 0;
  for (int x : {600, 960, 1300}) {
    const auto top = sampleAvgRgb(x, 900);
    topMax = std::max({topMax, top[0], top[1], top[2]});
    const auto bot = sampleAvgRgb(x, 1060);
    botMax = std::max({botMax, bot[0], bot[1], bot[2]});
  }
  int grayCount = 0;
  for (int y : {956, 1024}) {
    for (int x : {600, 750, 900, 1050, 1200}) {
      const auto p = sampleAvgRgb(x, y);
      const int minv = std::min({p[0], p[1], p[2]});
      const int maxv = std::max({p[0], p[1], p[2]});
      if (minv >= 120 && maxv <= 220 && (maxv - minv) <= 28)
        ++grayCount;
    }
  }
  return QString("size=%1x%2 top_max=%3 bot_max=%4 gray=%5/10")
      .arg(source.width())
      .arg(source.height())
      .arg(topMax)
      .arg(botMax)
      .arg(grayCount)
      .toStdString();
}

std::optional<std::string> CourseRecognizer::matchCourseName(const std::string &rawOcrText) {
  const std::string clean = normalizeText(rawOcrText);
  if (clean.empty())
    return std::nullopt;

  const CourseTitle input = splitTitle(clean);
  int bestScore = 0;
  int secondScore = 0;
  const char *bestCourse = nullptr;
  for (const auto &entry : preparedCourses()) {
    const int sc = scoreEntry(input, entry);
    if (sc > bestScore) {
      secondScore = bestScore;
      bestScore = sc;
      bestCourse = entry.canonical;
    } else {
      secondScore = std::max(secondScore, sc);
    }
  }
  if (bestScore >= 7800 && bestScore - secondScore >= 800 && bestCourse)
    return std::string(bestCourse);
  return std::nullopt;
}

std::optional<std::string> CourseRecognizer::resolveCourseInput(const std::string &rawInput) {
  const std::string key = normalizeCourseAliasKey(rawInput);
  if (key.empty())
    return std::nullopt;

  static const std::unordered_map<std::string, std::string> kAliasMap = [] {
    std::unordered_map<std::string, std::string> map;
    map.reserve(std::size(detail::kCourseAliases) * 2);
    for (const auto &entry : detail::kCourseAliases)
      map.emplace(entry.key, entry.canonical);
    return map;
  }();
  if (const auto it = kAliasMap.find(key); it != kAliasMap.end())
    return it->second;

  if (auto fuzzy = matchCourseName(rawInput))
    return fuzzy;

  // Allow unique normalized partial match (e.g. スイーツ -> スイーツキャニオン) for >=3 codepoints.
  const QString qKey = QString::fromStdString(key);
  if (qKey.size() >= 3 && key != "3DS" && key != "N64" && key != "GBA" && key != "SFC" &&
      key != "WII" && key != "TOUR") {
    static const std::vector<std::pair<QString, std::string>> kCanonicalNorms = [] {
      std::vector<std::pair<QString, std::string>> out;
      out.reserve(std::size(kCourseDefinitions));
      for (const auto &entry : kCourseDefinitions) {
        out.emplace_back(QString::fromStdString(normalizeCourseAliasKey(entry.canonical)),
                         entry.canonical);
      }
      return out;
    }();
    const std::string *uniqueMatch = nullptr;
    for (const auto &item : kCanonicalNorms) {
      if (item.first.contains(qKey)) {
        if (uniqueMatch != nullptr) {
          uniqueMatch = nullptr;
          break;
        }
        uniqueMatch = &item.second;
      }
    }
    if (uniqueMatch != nullptr)
      return *uniqueMatch;
  }
  return std::nullopt;
}

std::optional<std::string> CourseRecognizer::recognize(const QImage &source) {
  return recognizeWithDebug(source).matched;
}

CourseDebugInfo CourseRecognizer::recognizeWithDebug(const QImage &source) {
  CourseDebugInfo info;
  info.width = source.width();
  info.height = source.height();

  auto updateBest = [&](const std::string &rawText) {
    const std::string clean = normalizeText(rawText);
    if (clean.empty())
      return;
    const CourseTitle input = splitTitle(clean);
    int best = 0;
    int second = 0;
    const char *bestCourse = nullptr;
    for (const auto &entry : preparedCourses()) {
      const int sc = scoreEntry(input, entry);
      if (sc > best) {
        second = best;
        best = sc;
        bestCourse = entry.canonical;
      } else {
        second = std::max(second, sc);
      }
    }
    if (best > info.bestScore && bestCourse) {
      info.bestScore = best;
      info.secondScore = second;
      info.bestCandidate = bestCourse;
    }
  };

#ifdef _WIN32
  if (!impl_ || !impl_->ensureEngine()) {
    info.engineAvailable = false;
    if (impl_)
      info.engineError = impl_->lastError;
    return info;
  }
  info.engineAvailable = true;
  info.engineLang = impl_->engineLang;

  const QImage im = ensureHdArgb32(source);
  if (im.isNull())
    return info;

  auto runOcr = [&](const QImage &area) -> std::string {
    const QImage premul = area.format() == QImage::Format_ARGB32_Premultiplied
                              ? area
                              : area.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    std::string rawText;
    try {
      using namespace winrt::Windows::Graphics::Imaging;
      SoftwareBitmap bitmap(BitmapPixelFormat::Bgra8, premul.width(), premul.height(),
                            BitmapAlphaMode::Premultiplied);
      {
        auto buffer = bitmap.LockBuffer(BitmapBufferAccessMode::Write);
        auto reference = buffer.CreateReference();
        uint8_t *bytes = nullptr;
        uint32_t capacity = 0;
        reference.as<::Windows::Foundation::IMemoryBufferByteAccess>()->GetBuffer(&bytes, &capacity);
        const auto plane = buffer.GetPlaneDescription(0);
        for (int y = 0; y < premul.height(); ++y) {
          std::memcpy(bytes + plane.StartIndex + y * plane.Stride, premul.constScanLine(y),
                      size_t(premul.width() * 4));
        }
      }
      rawText = winrt::to_string(impl_->engine.RecognizeAsync(bitmap).get().Text());
    } catch (const winrt::hresult_error &e) {
      info.engineError = winrt::to_string(e.message());
    } catch (...) {
      info.engineError = "RecognizeAsync unknown exception";
    }
    return rawText;
  };

  QImage titleArea = im.copy(450, 945, 1000, 90);
  info.pass1Raw = runOcr(titleArea);
  updateBest(info.pass1Raw);
  if (auto matched = matchCourseName(info.pass1Raw)) {
    info.matched = matched;
    return info;
  }

  // Fallback for noisy, color-filtered, low-contrast, or partial-range banners:
  // trim cup icon & right scene, upscale 2x, estimate the strip background RGB cast
  // and luminance from the top/bottom border rows, and normalize dark glyphs onto white.
  const QImage upStrip = im.copy(470, 950, 930, 80)
                             .scaled(1860, 160, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_ARGB32);
  const int stripW = upStrip.width();
  const int stripH = upStrip.height();
  int64_t bgRSum = 0, bgGSum = 0, bgBSum = 0;
  int bgCount = 0;
  for (int y = 0; y < stripH; ++y) {
    if (y >= 12 && y < stripH - 12)
      continue;
    const QRgb *line = reinterpret_cast<const QRgb *>(upStrip.constScanLine(y));
    for (int x = 0; x < stripW; ++x) {
      const QRgb p = line[x];
      const int r = qRed(p), g = qGreen(p), b = qBlue(p);
      const int minv = std::min({r, g, b});
      const int maxv = std::max({r, g, b});
      const int luma = (r + g + b) / 3;
      // Wide chroma & luminance range so warm/cool/LUT/sepia filters and Partial range still estimate background.
      if (maxv - minv <= 85 && luma >= 80 && luma <= 245) {
        bgRSum += r;
        bgGSum += g;
        bgBSum += b;
        ++bgCount;
      }
    }
  }
  const int bgR = bgCount > 0 ? int(bgRSum / bgCount) : 175;
  const int bgG = bgCount > 0 ? int(bgGSum / bgCount) : 175;
  const int bgB = bgCount > 0 ? int(bgBSum / bgCount) : 175;
  const int bgLuma = (bgR + bgG + bgB) / 3;
  info.bgLuma = bgLuma;

  // Build normalized luminance map relative to estimated strip background RGB cast.
  std::vector<int> rawLuma(size_t(stripW * stripH));
  std::vector<int> hist(256, 0);
  int minGlyphLuma = bgLuma;
  for (int y = 0; y < stripH; ++y) {
    const QRgb *srcLine = reinterpret_cast<const QRgb *>(upStrip.constScanLine(y));
    for (int x = 0; x < stripW; ++x) {
      const QRgb p = srcLine[x];
      const int r = qRed(p), g = qGreen(p), b = qBlue(p);
      // Project onto neutral luminance adjusted by background cast difference.
      const int luma = std::clamp(((r - bgR) + (g - bgG) + (b - bgB)) / 3 + bgLuma, 0, 255);
      rawLuma[size_t(y * stripW + x)] = luma;
      ++hist[size_t(luma)];
    }
  }
  // Estimate dark glyph floor (~1.5th percentile) and strip contrast span automatically.
  const int lowTarget = (stripW * stripH) * 15 / 1000;
  int cum = 0;
  for (int v = 0; v < 256; ++v) {
    cum += hist[size_t(v)];
    if (cum >= lowTarget) {
      minGlyphLuma = v;
      break;
    }
  }
  const int contrastSpan = std::max(28, bgLuma - minGlyphLuma);

  // Adaptive chroma-aware contrast stretch: uses actual contrast span so low-contrast,
  // gamma-shifted, or color-filtered banners stretch cleanly to black-on-white.
  auto buildStretchedStrip = [&](const std::vector<int> *lumaBuf, int lowBound, int highBound) {
    QImage out(stripW, stripH, QImage::Format_ARGB32);
    const int denom = std::max(16, highBound - lowBound);
    for (int y = 0; y < stripH; ++y) {
      const QRgb *srcLine = reinterpret_cast<const QRgb *>(upStrip.constScanLine(y));
      QRgb *dstLine = reinterpret_cast<QRgb *>(out.scanLine(y));
      for (int x = 0; x < stripW; ++x) {
        const QRgb p = srcLine[x];
        const int r = qRed(p), g = qGreen(p), b = qBlue(p);
        // Reject only pixels that are strongly saturated *relative to the estimated background cast*.
        const int relChroma =
            (std::abs((r - bgR) - (g - bgG)) + std::abs((g - bgG) - (b - bgB))) / 2;
        int v = 255;
        if (relChroma <= 65) {
          const int luma = (*lumaBuf)[size_t(y * stripW + x)];
          v = std::clamp((luma - lowBound) * 255 / denom, 0, 255);
        }
        dstLine[x] = qRgba(v, v, v, 255);
      }
    }
    return out;
  };

  // Pass 2: adaptive chroma-aware stretch based on measured strip contrast.
  const int p2Low = std::clamp(bgLuma - std::max(105, int(contrastSpan * 0.90)), 0, bgLuma - 20);
  const int p2High = std::clamp(bgLuma - std::max(18, int(contrastSpan * 0.22)), p2Low + 16, 255);
  info.pass2Raw = runOcr(buildStretchedStrip(&rawLuma, p2Low, p2High));
  updateBest(info.pass2Raw);
  if (auto matched = matchCourseName(info.pass2Raw)) {
    info.matched = matched;
    return info;
  }

  // Estimate blurriness (mean horizontal gradient magnitude inside the title band).
  int64_t gradSum = 0;
  int gradCount = 0;
  for (int y = 20; y < stripH - 20; y += 2) {
    for (int x = 2; x < stripW - 2; x += 2) {
      gradSum += std::abs(rawLuma[size_t(y * stripW + x + 1)] - rawLuma[size_t(y * stripW + x - 1)]);
      ++gradCount;
    }
  }
  const double avgGrad = gradCount > 0 ? double(gradSum) / double(gradCount) : 10.0;
  // Boost sharpening strength automatically when the stream is blurry (e.g., 720p or low bitrate).
  const double sharpAmount = (avgGrad < 6.0) ? 2.0 : (avgGrad < 10.0 ? 1.5 : 1.0);

  // Pass 3: adaptive unsharp mask + contrast stretch.
  std::vector<int> sharpLuma(size_t(stripW * stripH));
  for (int y = 0; y < stripH; ++y) {
    for (int x = 0; x < stripW; ++x) {
      int blurSum = 0;
      for (int dy = -1; dy <= 1; ++dy) {
        const int sy = std::clamp(y + dy, 0, stripH - 1);
        for (int dx = -1; dx <= 1; ++dx) {
          const int sx = std::clamp(x + dx, 0, stripW - 1);
          blurSum += rawLuma[size_t(sy * stripW + sx)];
        }
      }
      const int center = rawLuma[size_t(y * stripW + x)];
      const double boosted = center + (center - blurSum / 9.0) * sharpAmount;
      sharpLuma[size_t(y * stripW + x)] = std::clamp(int(std::lround(boosted)), 0, 255);
    }
  }
  const int p3Low = std::clamp(bgLuma - std::max(95, int(contrastSpan * 0.85)), 0, bgLuma - 18);
  const int p3High = std::clamp(bgLuma - std::max(16, int(contrastSpan * 0.18)), p3Low + 16, 255);
  info.pass3Raw = runOcr(buildStretchedStrip(&sharpLuma, p3Low, p3High));
  updateBest(info.pass3Raw);
  if (auto matched = matchCourseName(info.pass3Raw)) {
    info.matched = matched;
    return info;
  }

  // Pass 4: clean binary black-on-white threshold for heavily compressed / washed-out streams.
  const int threshold = std::clamp(bgLuma - std::max(28, int(contrastSpan * 0.48)), 20, 235);
  QImage binStrip(stripW, stripH, QImage::Format_ARGB32);
  for (int y = 0; y < stripH; ++y) {
    const QRgb *srcLine = reinterpret_cast<const QRgb *>(upStrip.constScanLine(y));
    QRgb *dstLine = reinterpret_cast<QRgb *>(binStrip.scanLine(y));
    for (int x = 0; x < stripW; ++x) {
      const QRgb p = srcLine[x];
      const int r = qRed(p), g = qGreen(p), b = qBlue(p);
      const int relChroma =
          (std::abs((r - bgR) - (g - bgG)) + std::abs((g - bgG) - (b - bgB))) / 2;
      const int v = (relChroma <= 65 && sharpLuma[size_t(y * stripW + x)] < threshold) ? 0 : 255;
      dstLine[x] = qRgba(v, v, v, 255);
    }
  }
  const std::string p4Raw = runOcr(binStrip);
  updateBest(p4Raw);
  if (auto matched = matchCourseName(p4Raw)) {
    info.matched = matched;
  }
  return info;
#elif defined(__APPLE__)
  info.engineAvailable = true;
  info.engineLang = "mac";
  const QImage im = ensureHdArgb32(source);
  if (im.isNull())
    return info;
  auto runMacOcr = [&](const QImage &area) -> std::string {
    const QImage premul = area.format() == QImage::Format_ARGB32_Premultiplied
                              ? area
                              : area.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    return macRecognizeBgra(premul.constBits(), premul.width(), premul.height());
  };
  const QImage strip = im.copy(510, 68, 1280, 124);
  info.pass1Raw = runMacOcr(strip);
  updateBest(info.pass1Raw);
  if (auto matched = matchCourseName(info.pass1Raw)) {
    info.matched = matched;
    return info;
  }
  QImage cleanStrip(strip.size(), QImage::Format_ARGB32_Premultiplied);
  for (int y = 0; y < strip.height(); ++y) {
    const QRgb *srcLine = reinterpret_cast<const QRgb *>(strip.constScanLine(y));
    QRgb *dstLine = reinterpret_cast<QRgb *>(cleanStrip.scanLine(y));
    for (int x = 0; x < strip.width(); ++x) {
      const QRgb p = srcLine[x];
      const int r = qRed(p), g = qGreen(p), b = qBlue(p);
      const int minv = std::min({r, g, b});
      const int maxv = std::max({r, g, b});
      int v = 255;
      if (maxv - minv <= 45) {
        const int luma = (r + g + b) / 3;
        v = std::clamp((luma - 55) * 255 / 60, 0, 255);
      }
      dstLine[x] = qRgba(v, v, v, 255);
    }
  }
  info.pass2Raw = runMacOcr(cleanStrip);
  updateBest(info.pass2Raw);
  info.matched = matchCourseName(info.pass2Raw);
  return info;
#else
  (void)source;
  return info;
#endif
}

std::optional<std::string> CourseGate::observe(const std::optional<std::string> &detectedCourse,
                                               uint64_t nowMs, bool allow) {
  if (lastTimeMs_ && (nowMs < lastTimeMs_ || nowMs - lastTimeMs_ > 1500)) {
    stableCount_ = 0;
    missCount_ = 0;
    candidate_.clear();
  }
  lastTimeMs_ = nowMs;

  if (!detectedCourse.has_value()) {
    // Allow one transient OCR miss without dropping a valid first frame.
    if (++missCount_ >= 2) {
      stableCount_ = 0;
      candidate_.clear();
    }
    return std::nullopt;
  }
  missCount_ = 0;

  const std::string &course = *detectedCourse;
  if (candidate_ != course) {
    candidate_ = course;
    stableCount_ = 1;
    return std::nullopt;
  }

  ++stableCount_;
  if (allow && stableCount_ >= 2 && (!locked_ || course != sentCourse_)) {
    locked_ = true;
    sentCourse_ = course;
    return course;
  }
  return std::nullopt;
}

void CourseGate::reset() {
  locked_ = false;
  candidate_.clear();
  sentCourse_.clear();
  stableCount_ = 0;
  missCount_ = 0;
  lastTimeMs_ = 0;
}

const std::vector<std::string> &canonicalCourseNames() {
  static const std::vector<std::string> names = [] {
    std::vector<std::string> out;
    out.reserve(std::size(kCourseDefinitions));
    for (const auto &entry : kCourseDefinitions)
      out.emplace_back(entry.canonical);
    return out;
  }();
  return names;
}

} // namespace quickscore
