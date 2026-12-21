#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <bcrypt.h>
#include <commdlg.h>
#include <algorithm>
using std::max;
using std::min;
#include <objidl.h>
#include <gdiplus.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <MemoryBuffer.h>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.System.UserProfile.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "windowsapp.lib")

namespace fs = std::filesystem;

namespace {

constexpr const char *kToolVersion = "1.0.0";
constexpr const wchar_t *kDiagHost = L"140-245-94-102.sslip.io";
constexpr const wchar_t *kDiagPath = L"/api/v1/lounge/diag";

struct CourseEntry {
  const char *canonical;
  const char *inGame;
};

// Keep in exact sync with src/core/course.cpp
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

// ---------------- String & JSON Helpers ----------------

std::string wideToUtf8(const std::wstring &w) {
  if (w.empty())
    return {};
  const int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
  if (len <= 0)
    return {};
  std::string out(size_t(len), '\0');
  WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), out.data(), len, nullptr, nullptr);
  return out;
}

std::wstring utf8ToWide(const std::string &s) {
  if (s.empty())
    return {};
  const int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
  if (len <= 0)
    return {};
  std::wstring out(size_t(len), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), out.data(), len);
  return out;
}

std::string jsonEscape(const std::string &s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (unsigned char c : s) {
    switch (c) {
    case '"': out += "\\\""; break;
    case '\\': out += "\\\\"; break;
    case '\b': out += "\\b"; break;
    case '\f': out += "\\f"; break;
    case '\n': out += "\\n"; break;
    case '\r': out += "\\r"; break;
    case '\t': out += "\\t"; break;
    default:
      if (c < 0x20) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "\\u%04x", c);
        out += buf;
      } else {
        out.push_back(static_cast<char>(c));
      }
      break;
    }
  }
  return out;
}

std::string jsonStr(const std::string &s) {
  return "\"" + jsonEscape(s) + "\"";
}

std::string maskUserPath(std::string line) {
  wchar_t upBuf[MAX_PATH] = {};
  if (GetEnvironmentVariableW(L"USERPROFILE", upBuf, MAX_PATH) > 0) {
    const std::string up = wideToUtf8(upBuf);
    if (!up.empty()) {
      size_t pos = 0;
      while ((pos = line.find(up, pos)) != std::string::npos) {
        line.replace(pos, up.size(), "%USERPROFILE%");
        pos += 13;
      }
    }
  }
  return line;
}

std::string base64Encode(const std::vector<uint8_t> &bytes) {
  if (bytes.empty())
    return {};
  DWORD outLen = 0;
  if (!CryptBinaryToStringA(bytes.data(), DWORD(bytes.size()),
                            CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &outLen)) {
    return {};
  }
  std::string out(outLen, '\0');
  if (!CryptBinaryToStringA(bytes.data(), DWORD(bytes.size()),
                            CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, out.data(), &outLen)) {
    return {};
  }
  while (!out.empty() && (out.back() == '\0' || out.back() == '\r' || out.back() == '\n'))
    out.pop_back();
  return out;
}

std::string sha256File(const fs::path &path) {
  std::ifstream f(path, std::ios::binary);
  if (!f)
    return {};
  BCRYPT_ALG_HANDLE hAlg = nullptr;
  BCRYPT_HASH_HANDLE hHash = nullptr;
  if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
    return {};
  DWORD hashObjSize = 0, dataSize = 0, hashSize = 0;
  BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&hashObjSize), sizeof(DWORD), &dataSize, 0);
  BCryptGetProperty(hAlg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashSize), sizeof(DWORD), &dataSize, 0);
  std::vector<uint8_t> hashObj(hashObjSize), hashVal(hashSize);
  std::string hex;
  if (BCryptCreateHash(hAlg, &hHash, hashObj.data(), hashObjSize, nullptr, 0, 0) == 0) {
    char buf[65536];
    while (f.read(buf, sizeof(buf)) || f.gcount() > 0) {
      BCryptHashData(hHash, reinterpret_cast<PUCHAR>(buf), ULONG(f.gcount()), 0);
    }
    if (BCryptFinishHash(hHash, hashVal.data(), hashSize, 0) == 0) {
      std::ostringstream oss;
      for (uint8_t b : hashVal)
        oss << std::hex << std::setw(2) << std::setfill('0') << int(b);
      hex = oss.str();
    }
    BCryptDestroyHash(hHash);
  }
  BCryptCloseAlgorithmProvider(hAlg, 0);
  return hex;
}

// ---------------- Course Matching (exact mirror of src/core/course.cpp) ----------------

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
  if (input.prefix.empty() && !entry.canon.prefix.empty() && !entry.isSfcMc3)
    best = std::max(0, best - 1200);
  return best;
}

struct MatchDetail {
  std::string matched;
  int bestScore{0};
  int secondScore{0};
  std::vector<std::pair<std::string, int>> top3;
};

MatchDetail evaluateMatch(const std::string &rawOcrText) {
  MatchDetail res;
  const std::string clean = normalizeText(rawOcrText);
  if (clean.empty())
    return res;

  const CourseTitle input = splitTitle(clean);
  std::vector<std::pair<std::string, int>> scored;
  scored.reserve(std::size(kCourseDefinitions));
  for (const auto &entry : preparedCourses()) {
    const int sc = scoreEntry(input, entry);
    if (sc > 0)
      scored.emplace_back(entry.canonical, sc);
  }
  std::sort(scored.begin(), scored.end(),
            [](const auto &a, const auto &b) { return a.second > b.second; });
  for (size_t i = 0; i < std::min<size_t>(3, scored.size()); ++i)
    res.top3.push_back(scored[i]);
  if (!scored.empty()) {
    res.bestScore = scored[0].second;
    res.secondScore = scored.size() > 1 ? scored[1].second : 0;
    if (res.bestScore >= 7800 && res.bestScore - res.secondScore >= 800)
      res.matched = scored[0].first;
  }
  return res;
}

// ---------------- Image (GDI+) Helpers ----------------

struct ImageBuf {
  int w{0};
  int h{0};
  std::vector<uint32_t> argb; // 0xAARRGGBB

  uint32_t pixel(int x, int y) const { return argb[size_t(y * w + x)]; }
  int r(uint32_t p) const { return int((p >> 16) & 0xFF); }
  int g(uint32_t p) const { return int((p >> 8) & 0xFF); }
  int b(uint32_t p) const { return int(p & 0xFF); }

  ImageBuf crop(int x0, int y0, int cw, int ch) const {
    ImageBuf out;
    x0 = std::clamp(x0, 0, w);
    y0 = std::clamp(y0, 0, h);
    cw = std::clamp(cw, 0, w - x0);
    ch = std::clamp(ch, 0, h - y0);
    out.w = cw;
    out.h = ch;
    out.argb.resize(size_t(cw * ch));
    for (int y = 0; y < ch; ++y) {
      std::memcpy(&out.argb[size_t(y * cw)], &argb[size_t((y0 + y) * w + x0)], size_t(cw) * 4);
    }
    return out;
  }
};

ImageBuf bitmapToBuf(Gdiplus::Bitmap &bmp, int targetW, int targetH) {
  ImageBuf out;
  out.w = targetW;
  out.h = targetH;
  out.argb.resize(size_t(targetW * targetH));

  Gdiplus::Bitmap dst(targetW, targetH, PixelFormat32bppARGB);
  {
    Gdiplus::Graphics g(&dst);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g.DrawImage(&bmp, 0, 0, targetW, targetH);
  }
  Gdiplus::BitmapData data{};
  Gdiplus::Rect rect(0, 0, targetW, targetH);
  if (dst.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) == Gdiplus::Ok) {
    for (int y = 0; y < targetH; ++y) {
      const uint8_t *row = static_cast<const uint8_t *>(data.Scan0) + y * data.Stride;
      std::memcpy(&out.argb[size_t(y * targetW)], row, size_t(targetW) * 4);
    }
    dst.UnlockBits(&data);
  }
  return out;
}

ImageBuf scaleBuf(const ImageBuf &src, int targetW, int targetH) {
  Gdiplus::Bitmap bmp(src.w, src.h, src.w * 4, PixelFormat32bppARGB,
                     reinterpret_cast<BYTE *>(const_cast<uint32_t *>(src.argb.data())));
  return bitmapToBuf(bmp, targetW, targetH);
}

bool getEncoderClsid(const WCHAR *format, CLSID *pClsid) {
  UINT num = 0, size = 0;
  Gdiplus::GetImageEncodersSize(&num, &size);
  if (size == 0)
    return false;
  std::vector<uint8_t> buf(size);
  auto *info = reinterpret_cast<Gdiplus::ImageCodecInfo *>(buf.data());
  Gdiplus::GetImageEncoders(num, size, info);
  for (UINT i = 0; i < num; ++i) {
    if (std::wcscmp(info[i].MimeType, format) == 0) {
      *pClsid = info[i].Clsid;
      return true;
    }
  }
  return false;
}

std::vector<uint8_t> encodePng(const ImageBuf &img) {
  std::vector<uint8_t> out;
  CLSID pngClsid{};
  if (!getEncoderClsid(L"image/png", &pngClsid))
    return out;
  Gdiplus::Bitmap bmp(img.w, img.h, img.w * 4, PixelFormat32bppARGB,
                     reinterpret_cast<BYTE *>(const_cast<uint32_t *>(img.argb.data())));
  IStream *stream = nullptr;
  if (CreateStreamOnHGlobal(nullptr, TRUE, &stream) != S_OK)
    return out;
  if (bmp.Save(stream, &pngClsid, nullptr) == Gdiplus::Ok) {
    STATSTG stat{};
    if (stream->Stat(&stat, STATFLAG_NONAME) == S_OK && stat.cbSize.QuadPart > 0) {
      out.resize(size_t(stat.cbSize.QuadPart));
      LARGE_INTEGER zero{};
      stream->Seek(zero, STREAM_SEEK_SET, nullptr);
      ULONG read = 0;
      stream->Read(out.data(), ULONG(out.size()), &read);
      out.resize(read);
    }
  }
  stream->Release();
  return out;
}

// ---------------- WinRT OCR ----------------

struct OcrEnvInfo {
  bool japaneseAvailable{false};
  std::string engineUsedLang;
  std::string engineSource; // "ja" | "user_profile" | "none"
  std::vector<std::string> availableLanguages;
  std::vector<std::string> userProfileLanguages;
  std::string error;
};

std::string runWinrtOcr(winrt::Windows::Media::Ocr::OcrEngine const &engine, const ImageBuf &img) {
  if (!engine || img.w <= 0 || img.h <= 0)
    return {};
  try {
    using namespace winrt::Windows::Graphics::Imaging;
    SoftwareBitmap bitmap(BitmapPixelFormat::Bgra8, img.w, img.h, BitmapAlphaMode::Premultiplied);
    {
      auto buffer = bitmap.LockBuffer(BitmapBufferAccessMode::Write);
      auto ref = buffer.CreateReference();
      uint8_t *bytes = nullptr;
      uint32_t capacity = 0;
      ref.as<::Windows::Foundation::IMemoryBufferByteAccess>()->GetBuffer(&bytes, &capacity);
      const auto plane = buffer.GetPlaneDescription(0);
      for (int y = 0; y < img.h; ++y) {
        std::memcpy(bytes + plane.StartIndex + y * plane.Stride,
                    &img.argb[size_t(y * img.w)], size_t(img.w) * 4);
      }
    }
    return winrt::to_string(engine.RecognizeAsync(bitmap).get().Text());
  } catch (...) {
    return {};
  }
}

// ---------------- Environment Collection ----------------

std::string getWindowsVersion() {
  using RtlGetVersionFn = LONG(WINAPI *)(PRTL_OSVERSIONINFOW);
  HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
  if (!ntdll)
    return "unknown";
  auto fn = reinterpret_cast<RtlGetVersionFn>(GetProcAddress(ntdll, "RtlGetVersion"));
  if (!fn)
    return "unknown";
  RTL_OSVERSIONINFOW info{};
  info.dwOSVersionInfoSize = sizeof(info);
  if (fn(&info) != 0)
    return "unknown";
  std::ostringstream oss;
  oss << info.dwMajorVersion << "." << info.dwMinorVersion << "." << info.dwBuildNumber;
  return oss.str();
}

bool isProcessRunning(const wchar_t *exeName) {
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE)
    return false;
  PROCESSENTRY32W pe{};
  pe.dwSize = sizeof(pe);
  bool found = false;
  if (Process32FirstW(snap, &pe)) {
    do {
      if (_wcsicmp(pe.szExeFile, exeName) == 0) {
        found = true;
        break;
      }
    } while (Process32NextW(snap, &pe));
  }
  CloseHandle(snap);
  return found;
}

std::string collectObsVideoJson() {
  wchar_t appData[MAX_PATH] = {};
  if (GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH) == 0)
    return "[]";
  const fs::path profilesDir = fs::path(appData) / L"obs-studio" / L"basic" / L"profiles";
  if (!fs::exists(profilesDir))
    return "[]";

  const std::vector<std::string> allowedKeys = {
      "BaseCX", "BaseCY", "OutputCX", "OutputCY", "FPSType", "FPSCommon",
      "FPSInt", "FPSNum", "FPSDen", "ColorFormat", "ColorSpace", "ColorRange",
      "ScaleType", "SdrWhiteLevel", "HdrNominalPeakLevel",
  };

  std::ostringstream oss;
  oss << "[";
  bool firstProf = true;
  try {
    for (const auto &entry : fs::directory_iterator(profilesDir)) {
      if (!entry.is_directory())
        continue;
      const fs::path ini = entry.path() / L"basic.ini";
      if (!fs::exists(ini))
        continue;
      std::ifstream f(ini);
      if (!f)
        continue;
      std::string line, section;
      std::vector<std::pair<std::string, std::string>> kv;
      while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r')
          line.pop_back();
        if (line.size() >= 2 && line.front() == '[' && line.back() == ']') {
          section = line.substr(1, line.size() - 2);
          continue;
        }
        if (section != "Video")
          continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos)
          continue;
        const std::string k = line.substr(0, eq);
        const std::string v = line.substr(eq + 1);
        if (std::find(allowedKeys.begin(), allowedKeys.end(), k) != allowedKeys.end()) {
          kv.emplace_back(k, v);
        }
      }
      if (!firstProf)
        oss << ",";
      firstProf = false;
      oss << "{\"profile\":" << jsonStr(wideToUtf8(entry.path().filename().wstring())) << ",\"video\":{";
      for (size_t i = 0; i < kv.size(); ++i) {
        if (i > 0)
          oss << ",";
        oss << jsonStr(kv[i].first) << ":" << jsonStr(kv[i].second);
      }
      oss << "}}";
    }
  } catch (...) {
  }
  oss << "]";
  return oss.str();
}

std::string collectPluginInfoJson() {
  const std::array<std::pair<const char *, std::wstring>, 2> paths = {{
      {"program_data", L"C:\\ProgramData\\obs-studio\\plugins\\mk8dx-quickscore\\bin\\64bit\\mk8dx-quickscore.dll"},
      {"program_files", L"C:\\Program Files\\obs-studio\\obs-plugins\\64bit\\mk8dx-quickscore.dll"},
  }};
  std::ostringstream oss;
  oss << "[";
  for (size_t i = 0; i < paths.size(); ++i) {
    if (i > 0)
      oss << ",";
    const fs::path p(paths[i].second);
    const bool exists = fs::exists(p);
    oss << "{\"location\":" << jsonStr(paths[i].first)
        << ",\"exists\":" << (exists ? "true" : "false");
    if (exists) {
      std::error_code ec;
      const auto sz = fs::file_size(p, ec);
      oss << ",\"size\":" << (ec ? 0 : sz);
      oss << ",\"sha256\":" << jsonStr(sha256File(p));
    }
    oss << "}";
  }
  oss << "]";
  return oss.str();
}

std::string collectObsLogLinesJson() {
  wchar_t appData[MAX_PATH] = {};
  if (GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH) == 0)
    return "[]";
  const fs::path logsDir = fs::path(appData) / L"obs-studio" / L"logs";
  if (!fs::exists(logsDir))
    return "[]";

  std::vector<fs::directory_entry> files;
  try {
    for (const auto &e : fs::directory_iterator(logsDir)) {
      if (e.is_regular_file() && e.path().extension() == L".txt")
        files.push_back(e);
    }
  } catch (...) {
    return "[]";
  }
  std::sort(files.begin(), files.end(), [](const auto &a, const auto &b) {
    std::error_code ec1, ec2;
    return fs::last_write_time(a.path(), ec1) > fs::last_write_time(b.path(), ec2);
  });

  std::vector<std::string> matched;
  for (size_t i = 0; i < std::min<size_t>(2, files.size()) && matched.size() < 60; ++i) {
    std::ifstream f(files[i].path());
    if (!f)
      continue;
    std::string line;
    while (std::getline(f, line) && matched.size() < 60) {
      if (!line.empty() && line.back() == '\r')
        line.pop_back();
      std::string low = line;
      std::transform(low.begin(), low.end(), low.begin(),
                     [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
      if (low.find("mk8dx") != std::string::npos ||
          low.find("quickscore") != std::string::npos ||
          low.find("japanese ocr") != std::string::npos ||
          low.find("course") != std::string::npos) {
        // Skip anything that might look like an API key or auth header.
        if (low.find("x-itf-sokuji-key") != std::string::npos ||
            low.find("authorization") != std::string::npos ||
            low.find("api_key") != std::string::npos) {
          continue;
        }
        matched.push_back(maskUserPath(line.substr(0, 300)));
      }
    }
  }

  std::ostringstream oss;
  oss << "[";
  for (size_t i = 0; i < matched.size(); ++i) {
    if (i > 0)
      oss << ",";
    oss << jsonStr(matched[i]);
  }
  oss << "]";
  return oss.str();
}

std::vector<fs::path> findRecentCaptures() {
  std::vector<fs::path> out;
  wchar_t appData[MAX_PATH] = {};
  if (GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH) == 0)
    return out;
  const fs::path capDir =
      fs::path(appData) / L"obs-studio" / L"plugin_config" / L"mk8dx-quickscore" / L"captures";
  if (!fs::exists(capDir))
    return out;
  std::vector<fs::directory_entry> files;
  try {
    for (const auto &e : fs::directory_iterator(capDir)) {
      if (!e.is_regular_file())
        continue;
      const auto ext = e.path().extension().wstring();
      if (_wcsicmp(ext.c_str(), L".png") == 0 || _wcsicmp(ext.c_str(), L".jpg") == 0 ||
          _wcsicmp(ext.c_str(), L".jpeg") == 0) {
        const auto fname = e.path().filename().wstring();
        if (fname.find(L"-result.") != std::wstring::npos)
          continue;
        files.push_back(e);
      }
    }
  } catch (...) {
    return out;
  }
  std::sort(files.begin(), files.end(), [](const auto &a, const auto &b) {
    std::error_code ec1, ec2;
    return fs::last_write_time(a.path(), ec1) > fs::last_write_time(b.path(), ec2);
  });
  for (size_t i = 0; i < std::min<size_t>(2, files.size()); ++i)
    out.push_back(files[i].path());
  return out;
}

// ---------------- Image Analysis ----------------

std::string sampleJson(const std::array<int, 3> &rgb, int x, int y) {
  std::ostringstream oss;
  oss << "{\"x\":" << x << ",\"y\":" << y
      << ",\"r\":" << rgb[0] << ",\"g\":" << rgb[1] << ",\"b\":" << rgb[2] << "}";
  return oss.str();
}

std::string matchJson(const MatchDetail &m) {
  std::ostringstream oss;
  oss << "{\"matched\":" << jsonStr(m.matched)
      << ",\"best_score\":" << m.bestScore
      << ",\"second_score\":" << m.secondScore
      << ",\"top3\":[";
  for (size_t i = 0; i < m.top3.size(); ++i) {
    if (i > 0)
      oss << ",";
    oss << "{\"name\":" << jsonStr(m.top3[i].first) << ",\"score\":" << m.top3[i].second << "}";
  }
  oss << "]}";
  return oss.str();
}

struct ImageDiagSummary {
  std::string fileName;
  bool isCourseScreen{false};
  std::string screenReason;
  std::string pass1Match;
  std::string pass2Match;
  std::string pass3Match;
  std::string json;
};

ImageDiagSummary analyzeImageBuf(const std::string &label,
                                 const std::string &expectedCourse,
                                 const ImageBuf &orig,
                                 winrt::Windows::Media::Ocr::OcrEngine const &engine) {
  ImageDiagSummary sum;
  sum.fileName = label;
  const int origW = orig.w;
  const int origH = orig.h;
  const double aspect = origH > 0 ? double(origW) / double(origH) : 0.0;

  // isCourseScreen on original size (matching CourseRecognizer::isCourseScreen)
  auto sampleAvgRgb = [&](int x1920, int y1080) -> std::array<int, 3> {
    const int cx = std::clamp(int(std::lround(x1920 * double(orig.w) / 1920.0)), 0, orig.w - 1);
    const int cy = std::clamp(int(std::lround(y1080 * double(orig.h) / 1080.0)), 0, orig.h - 1);
    int rSum = 0, gSum = 0, bSum = 0, count = 0;
    for (int dy = -1; dy <= 1; ++dy) {
      const int sy = std::clamp(cy + dy, 0, orig.h - 1);
      for (int dx = -1; dx <= 1; ++dx) {
        const int sx = std::clamp(cx + dx, 0, orig.w - 1);
        const uint32_t p = orig.pixel(sx, sy);
        rSum += orig.r(p);
        gSum += orig.g(p);
        bSum += orig.b(p);
        ++count;
      }
    }
    return {rSum / count, gSum / count, bSum / count};
  };

  std::vector<std::string> topSamples, botSamples, stripSamples;
  bool topFail = false, botFail = false;
  for (int x : {600, 960, 1300}) {
    const auto top = sampleAvgRgb(x, 900);
    topSamples.push_back(sampleJson(top, x, 900));
    if (top[0] > 55 || top[1] > 55 || top[2] > 55)
      topFail = true;
    const auto bot = sampleAvgRgb(x, 1060);
    botSamples.push_back(sampleJson(bot, x, 1060));
    if (bot[0] > 55 || bot[1] > 55 || bot[2] > 55)
      botFail = true;
  }

  int grayCount = 0;
  for (int y : {956, 1024}) {
    for (int x : {600, 750, 900, 1050, 1200}) {
      const auto p = sampleAvgRgb(x, y);
      stripSamples.push_back(sampleJson(p, x, y));
      const int minv = std::min({p[0], p[1], p[2]});
      const int maxv = std::max({p[0], p[1], p[2]});
      if (minv >= 120 && maxv <= 220 && (maxv - minv) <= 28)
        ++grayCount;
    }
  }

  if (topFail) {
    sum.screenReason = "top_bar_not_dark_gt_55";
  } else if (botFail) {
    sum.screenReason = "bottom_bar_not_dark_gt_55";
  } else if (grayCount < 8) {
    sum.screenReason = "gray_strip_count_lt_8";
  } else {
    sum.isCourseScreen = true;
    sum.screenReason = "ok";
  }

  // OCR on 1920x1080 normalized frame (exact mirror of CourseRecognizer::recognize)
  ImageBuf hd = (origW == 1920 && origH == 1080) ? orig : scaleBuf(orig, 1920, 1080);
  ImageBuf titleArea = hd.crop(450, 945, 1000, 90);
  const std::string p1Raw = runWinrtOcr(engine, titleArea);
  const MatchDetail p1Match = evaluateMatch(p1Raw);
  sum.pass1Match = p1Match.matched;

  ImageBuf upStrip = scaleBuf(hd.crop(470, 950, 930, 80), 1860, 160);
  int bgSum = 0, bgCount = 0;
  for (int y = 0; y < upStrip.h; ++y) {
    if (y >= 10 && y < upStrip.h - 10)
      continue;
    for (int x = 0; x < upStrip.w; ++x) {
      const uint32_t p = upStrip.pixel(x, y);
      const int r = upStrip.r(p), g = upStrip.g(p), b = upStrip.b(p);
      const int minv = std::min({r, g, b});
      const int maxv = std::max({r, g, b});
      const int luma = (r + g + b) / 3;
      if (maxv - minv <= 35 && luma >= 115 && luma <= 230) {
        bgSum += luma;
        ++bgCount;
      }
    }
  }
  const int bgLuma = bgCount > 0 ? (bgSum / bgCount) : 175;

  auto buildStretchedStrip = [&](const std::vector<int> *sharpenedLuma, int lowOff, int highOff) {
    ImageBuf out;
    out.w = upStrip.w;
    out.h = upStrip.h;
    out.argb.resize(size_t(out.w * out.h));
    const int lowBound = std::max(0, bgLuma - lowOff);
    const int denom = std::max(16, (bgLuma - highOff) - lowBound);
    for (int y = 0; y < out.h; ++y) {
      for (int x = 0; x < out.w; ++x) {
        const uint32_t p = upStrip.pixel(x, y);
        const int r = upStrip.r(p), g = upStrip.g(p), b = upStrip.b(p);
        const int minv = std::min({r, g, b});
        const int maxv = std::max({r, g, b});
        int v = 255;
        if (maxv - minv <= 55) {
          const int luma = sharpenedLuma ? (*sharpenedLuma)[size_t(y * out.w + x)] : (r + g + b) / 3;
          v = std::clamp((luma - lowBound) * 255 / denom, 0, 255);
        }
        out.argb[size_t(y * out.w + x)] =
            (0xFFu << 24) | (uint32_t(v) << 16) | (uint32_t(v) << 8) | uint32_t(v);
      }
    }
    return out;
  };

  const std::string p2Raw = runWinrtOcr(engine, buildStretchedStrip(nullptr, 105, 30));
  const MatchDetail p2Match = evaluateMatch(p2Raw);
  sum.pass2Match = p2Match.matched;

  std::vector<int> rawLuma(size_t(upStrip.w * upStrip.h));
  for (int y = 0; y < upStrip.h; ++y) {
    for (int x = 0; x < upStrip.w; ++x) {
      const uint32_t p = upStrip.pixel(x, y);
      rawLuma[size_t(y * upStrip.w + x)] = (upStrip.r(p) + upStrip.g(p) + upStrip.b(p)) / 3;
    }
  }
  std::vector<int> sharpLuma(size_t(upStrip.w * upStrip.h));
  for (int y = 0; y < upStrip.h; ++y) {
    for (int x = 0; x < upStrip.w; ++x) {
      int blurSum = 0;
      for (int dy = -1; dy <= 1; ++dy) {
        const int sy = std::clamp(y + dy, 0, upStrip.h - 1);
        for (int dx = -1; dx <= 1; ++dx) {
          const int sx = std::clamp(x + dx, 0, upStrip.w - 1);
          blurSum += rawLuma[size_t(sy * upStrip.w + sx)];
        }
      }
      const int center = rawLuma[size_t(y * upStrip.w + x)];
      sharpLuma[size_t(y * upStrip.w + x)] = std::clamp(center * 2 - blurSum / 9, 0, 255);
    }
  }
  const std::string p3Raw = runWinrtOcr(engine, buildStretchedStrip(&sharpLuma, 95, 22));
  const MatchDetail p3Match = evaluateMatch(p3Raw);
  sum.pass3Match = p3Match.matched;

  // Encode only the course title strip (privacy-friendly and compact).
  const auto pngBytes = expectedCourse.empty() ? encodePng(titleArea) : std::vector<uint8_t>{};
  const std::string stripB64 = (!pngBytes.empty() && pngBytes.size() <= 450 * 1024) ? base64Encode(pngBytes) : "";

  auto joinVec = [](const std::vector<std::string> &v) {
    std::string out = "[";
    for (size_t i = 0; i < v.size(); ++i) {
      if (i > 0)
        out += ",";
      out += v[i];
    }
    out += "]";
    return out;
  };

  std::ostringstream oss;
  oss << std::fixed << std::setprecision(4);
  oss << "{\"file_name\":" << jsonStr(sum.fileName);
  if (!expectedCourse.empty()) {
    const bool hit = (sum.pass1Match == expectedCourse || sum.pass2Match == expectedCourse ||
                      sum.pass3Match == expectedCourse);
    oss << ",\"synthetic\":true,\"expected\":" << jsonStr(expectedCourse)
        << ",\"ocr_ok\":" << (hit ? "true" : "false");
  }
  oss << ",\"width\":" << origW
      << ",\"height\":" << origH
      << ",\"aspect_ratio\":" << aspect
      << ",\"is_course_screen\":{"
      << "\"pass\":" << (sum.isCourseScreen ? "true" : "false")
      << ",\"reason\":" << jsonStr(sum.screenReason)
      << ",\"gray_count\":" << grayCount
      << ",\"top_samples\":" << joinVec(topSamples)
      << ",\"bot_samples\":" << joinVec(botSamples)
      << ",\"strip_samples\":" << joinVec(stripSamples)
      << "}"
      << ",\"pass1\":{\"ocr_raw\":" << jsonStr(p1Raw) << ",\"match\":" << matchJson(p1Match) << "}"
      << ",\"pass2\":{\"bg_luma\":" << bgLuma << ",\"ocr_raw\":" << jsonStr(p2Raw)
      << ",\"match\":" << matchJson(p2Match) << "}"
      << ",\"pass3\":{\"ocr_raw\":" << jsonStr(p3Raw) << ",\"match\":" << matchJson(p3Match) << "}";
  if (!stripB64.empty())
    oss << ",\"strip_png_base64\":" << jsonStr(stripB64);
  oss << "}";
  sum.json = oss.str();
  return sum;
}

ImageBuf renderSyntheticCourseScreen(const std::wstring &displayText) {
  Gdiplus::Bitmap bmp(1920, 1080, PixelFormat32bppARGB);
  {
    Gdiplus::Graphics g(&bmp);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

    // Dark top & bottom framing (matches MK8DX course intro banner layout)
    Gdiplus::SolidBrush black(Gdiplus::Color(255, 10, 10, 10));
    g.FillRectangle(&black, 0, 0, 1920, 1080);

    // Gray banner strip spanning y=940..1040
    Gdiplus::SolidBrush gray(Gdiplus::Color(255, 178, 178, 178));
    g.FillRectangle(&gray, 420, 940, 1080, 100);

    // Dark title text inside titleArea (450, 945, 1000, 90)
    Gdiplus::FontFamily ff(L"Yu Gothic UI");
    Gdiplus::FontFamily fallback(L"Meiryo");
    const Gdiplus::FontFamily &useFf = ff.IsAvailable() ? ff : fallback;
    Gdiplus::Font font(&useFf, 44.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 28, 28, 28));
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::RectF rect(470.0f, 945.0f, 930.0f, 90.0f);
    g.DrawString(displayText.c_str(), -1, &font, rect, &fmt, &textBrush);
  }
  return bitmapToBuf(bmp, 1920, 1080);
}

ImageDiagSummary analyzeImage(const fs::path &path,
                              winrt::Windows::Media::Ocr::OcrEngine const &engine) {
  Gdiplus::Bitmap bmp(path.c_str());
  if (bmp.GetLastStatus() != Gdiplus::Ok || bmp.GetWidth() == 0 || bmp.GetHeight() == 0) {
    ImageDiagSummary sum;
    sum.fileName = wideToUtf8(path.filename().wstring());
    sum.screenReason = "failed_to_load_image";
    sum.json = "{\"file_name\":" + jsonStr(sum.fileName) + ",\"error\":\"failed_to_load_image\"}";
    return sum;
  }
  ImageBuf orig = bitmapToBuf(bmp, int(bmp.GetWidth()), int(bmp.GetHeight()));
  return analyzeImageBuf(wideToUtf8(path.filename().wstring()), "", orig, engine);
}

// ---------------- WinHTTP Upload ----------------

struct UploadResult {
  bool ok{false};
  int statusCode{0};
  std::string body;
  std::string error;
};

UploadResult uploadJson(const std::string &payload) {
  UploadResult res;
  HINTERNET hSession = WinHttpOpen(L"ITF-Lounge-CourseDiag/1.0",
                                   WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                   WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0);
  if (!hSession) {
    res.error = "WinHttpOpen failed";
    return res;
  }
  WinHttpSetTimeouts(hSession, 10000, 10000, 15000, 20000);
  HINTERNET hConnect = WinHttpConnect(hSession, kDiagHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
  if (!hConnect) {
    res.error = "WinHttpConnect failed";
    WinHttpCloseHandle(hSession);
    return res;
  }
  HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", kDiagPath, nullptr,
                                          WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                          WINHTTP_FLAG_SECURE);
  if (!hRequest) {
    res.error = "WinHttpOpenRequest failed";
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return res;
  }
  const wchar_t *headers = L"Content-Type: application/json; charset=utf-8\r\n";
  const BOOL sent = WinHttpSendRequest(
      hRequest, headers, DWORD(-1),
      const_cast<char *>(payload.data()), DWORD(payload.size()),
      DWORD(payload.size()), 0);
  if (!sent || !WinHttpReceiveResponse(hRequest, nullptr)) {
    std::ostringstream oss;
    oss << "HTTPS request failed (GetLastError=" << GetLastError() << ")";
    res.error = oss.str();
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return res;
  }

  DWORD statusCode = 0;
  DWORD statusSize = sizeof(statusCode);
  WinHttpQueryHeaders(hRequest,
                      WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                      WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusSize,
                      WINHTTP_NO_HEADER_INDEX);
  res.statusCode = int(statusCode);

  std::string body;
  DWORD avail = 0;
  while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
    std::string chunk(avail, '\0');
    DWORD read = 0;
    if (!WinHttpReadData(hRequest, chunk.data(), avail, &read) || read == 0)
      break;
    chunk.resize(read);
    body += chunk;
  }
  res.body = body;
  res.ok = (statusCode >= 200 && statusCode < 300);

  WinHttpCloseHandle(hRequest);
  WinHttpCloseHandle(hConnect);
  WinHttpCloseHandle(hSession);
  return res;
}

std::string extractJsonStringField(const std::string &json, const std::string &key) {
  const std::string needle = "\"" + key + "\"";
  auto pos = json.find(needle);
  if (pos == std::string::npos)
    return {};
  pos = json.find(':', pos + needle.size());
  if (pos == std::string::npos)
    return {};
  pos = json.find('"', pos + 1);
  if (pos == std::string::npos)
    return {};
  const auto end = json.find('"', pos + 1);
  if (end == std::string::npos)
    return {};
  return json.substr(pos + 1, end - pos - 1);
}

std::vector<fs::path> pickImagesDialog() {
  std::vector<fs::path> out;
  wchar_t fileBuf[4096] = {};
  OPENFILENAMEW ofn{};
  ofn.lStructSize = sizeof(ofn);
  ofn.lpstrFilter = L"Image Files (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0All Files (*.*)\0*.*\0";
  ofn.lpstrFile = fileBuf;
  ofn.nMaxFile = DWORD(std::size(fileBuf));
  ofn.lpstrTitle = L"診断するコース画面のスクリーンショットを選択してください";
  ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
  if (GetOpenFileNameW(&ofn)) {
    out.emplace_back(fileBuf);
  }
  return out;
}

} // namespace

int wmain(int argc, wchar_t *argv[]) {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
  winrt::init_apartment(winrt::apartment_type::multi_threaded);

  Gdiplus::GdiplusStartupInput gdiInput;
  ULONG_PTR gdiToken = 0;
  Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr);

  bool noPause = false;
  bool noUpload = false;
  std::string saveJsonPath;
  std::string note;
  std::vector<fs::path> imagePaths;

  for (int i = 1; i < argc; ++i) {
    const std::wstring arg = argv[i];
    if (arg == L"--no-pause") {
      noPause = true;
    } else if (arg == L"--no-upload") {
      noUpload = true;
    } else if (arg == L"--save-json" && i + 1 < argc) {
      saveJsonPath = wideToUtf8(argv[++i]);
    } else if (arg == L"--note" && i + 1 < argc) {
      note = wideToUtf8(argv[++i]);
    } else if (fs::exists(arg) && fs::is_regular_file(arg)) {
      imagePaths.emplace_back(arg);
    }
  }

  std::cout << "======================================================\n";
  std::cout << "  Lounge即時 コース認識 自動診断ツール (v" << kToolVersion << ")\n";
  std::cout << "======================================================\n";
  std::cout << "自動で環境診断とコース文字起こしテストを実行し、\n";
  std::cout << "結果のみを開発者のOracleサーバーへ送信します。\n";
  std::cout << "※ APIキー・配信キー・パスワード等は一切読み込みません。\n\n";

  std::cout << "[1/3] 環境・OCR情報を収集しています...\n";
  OcrEnvInfo ocrInfo;
  winrt::Windows::Media::Ocr::OcrEngine engine{nullptr};
  try {
    using namespace winrt::Windows::Media::Ocr;
    using namespace winrt::Windows::Globalization;
    Language ja(L"ja");
    ocrInfo.japaneseAvailable = OcrEngine::IsLanguageSupported(ja);
    engine = OcrEngine::TryCreateFromLanguage(ja);
    if (engine) {
      ocrInfo.engineSource = "ja";
      ocrInfo.engineUsedLang = wideToUtf8(engine.RecognizerLanguage().LanguageTag().c_str());
    } else {
      engine = OcrEngine::TryCreateFromUserProfileLanguages();
      if (engine) {
        ocrInfo.engineSource = "user_profile";
        ocrInfo.engineUsedLang = wideToUtf8(engine.RecognizerLanguage().LanguageTag().c_str());
      } else {
        ocrInfo.engineSource = "none";
      }
    }
    for (auto const &lang : OcrEngine::AvailableRecognizerLanguages()) {
      ocrInfo.availableLanguages.push_back(wideToUtf8(lang.LanguageTag().c_str()));
    }
    for (auto const &lang : winrt::Windows::System::UserProfile::GlobalizationPreferences::Languages()) {
      ocrInfo.userProfileLanguages.push_back(wideToUtf8(lang.c_str()));
    }
  } catch (winrt::hresult_error const &e) {
    ocrInfo.error = wideToUtf8(e.message().c_str());
  } catch (...) {
    ocrInfo.error = "unknown_winrt_error";
  }

  std::cout << "  - 日本語 OCR パック: " << (ocrInfo.japaneseAvailable ? "OK (利用可能)" : "NG (未インストール!)") << "\n";
  std::cout << "  - 使用OCRエンジン言語: " << (ocrInfo.engineUsedLang.empty() ? "なし" : ocrInfo.engineUsedLang) << "\n";

  std::vector<ImageDiagSummary> imgResults;
  if (imagePaths.empty()) {
    std::cout << "[2/3] 組み込みコース画像で文字起こしテストを実行しています (3 枚)...\n";
    const std::array<std::pair<const char *, const wchar_t *>, 3> syntheticCases = {{
        {"ドルフィンみさき", L"ドルフィンみさき"},
        {"SFCマリオサーキット3", L"SFCマリオサーキット3"},
        {"ワリオスノーマウンテン", L"ワリオスノーマウンテン"},
    }};
    for (size_t i = 0; i < syntheticCases.size(); ++i) {
      const auto buf = renderSyntheticCourseScreen(syntheticCases[i].second);
      const std::string label = "synthetic_" + std::to_string(i + 1);
      auto r = analyzeImageBuf(label, syntheticCases[i].first, buf, engine);
      const bool ok = (r.pass1Match == syntheticCases[i].first ||
                       r.pass2Match == syntheticCases[i].first ||
                       r.pass3Match == syntheticCases[i].first);
      std::cout << "  - " << syntheticCases[i].first << ": "
                << (ok ? "OK" : "NG")
                << " (画面判定=" << (r.isCourseScreen ? "OK" : "NG")
                << " / P1=" << (r.pass1Match.empty() ? "-" : r.pass1Match)
                << " / P2=" << (r.pass2Match.empty() ? "-" : r.pass2Match)
                << " / P3=" << (r.pass3Match.empty() ? "-" : r.pass3Match) << ")\n";
      imgResults.push_back(std::move(r));
    }
  } else {
    std::cout << "[2/3] 指定された画像を診断しています (" << imagePaths.size() << " 枚)...\n";
    for (size_t i = 0; i < std::min<size_t>(3, imagePaths.size()); ++i) {
      auto r = analyzeImage(imagePaths[i], engine);
      std::cout << "  - " << r.fileName << ": 画面判定=" << (r.isCourseScreen ? "OK" : "NG")
                << " (" << r.screenReason << ")"
                << " / P1=" << (r.pass1Match.empty() ? "-" : r.pass1Match)
                << " / P2=" << (r.pass2Match.empty() ? "-" : r.pass2Match)
                << " / P3=" << (r.pass3Match.empty() ? "-" : r.pass3Match) << "\n";
      imgResults.push_back(std::move(r));
    }
  }

  wchar_t localeBuf[LOCALE_NAME_MAX_LENGTH] = {};
  GetUserDefaultLocaleName(localeBuf, LOCALE_NAME_MAX_LENGTH);
  const int screenW = GetSystemMetrics(SM_CXSCREEN);
  const int screenH = GetSystemMetrics(SM_CYSCREEN);

  auto strVecJson = [](const std::vector<std::string> &v) {
    std::string out = "[";
    for (size_t i = 0; i < v.size(); ++i) {
      if (i > 0)
        out += ",";
      out += jsonStr(v[i]);
    }
    out += "]";
    return out;
  };

  std::ostringstream payload;
  payload << "{"
          << "\"tool_version\":" << jsonStr(kToolVersion)
          << ",\"note\":" << jsonStr(note)
          << ",\"environment\":{"
          << "\"windows_version\":" << jsonStr(getWindowsVersion())
          << ",\"user_locale\":" << jsonStr(wideToUtf8(localeBuf))
          << ",\"primary_screen\":" << jsonStr(std::to_string(screenW) + "x" + std::to_string(screenH))
          << ",\"obs_running\":" << (isProcessRunning(L"obs64.exe") ? "true" : "false")
          << "}"
          << ",\"ocr\":{"
          << "\"japanese_available\":" << (ocrInfo.japaneseAvailable ? "true" : "false")
          << ",\"engine_source\":" << jsonStr(ocrInfo.engineSource)
          << ",\"engine_used_lang\":" << jsonStr(ocrInfo.engineUsedLang)
          << ",\"available_languages\":" << strVecJson(ocrInfo.availableLanguages)
          << ",\"user_profile_languages\":" << strVecJson(ocrInfo.userProfileLanguages)
          << ",\"error\":" << jsonStr(ocrInfo.error)
          << "}"
          << ",\"plugins\":" << collectPluginInfoJson()
          << ",\"obs_video\":" << collectObsVideoJson()
          << ",\"obs_logs\":" << collectObsLogLinesJson()
          << ",\"images\":[";
  for (size_t i = 0; i < imgResults.size(); ++i) {
    if (i > 0)
      payload << ",";
    payload << imgResults[i].json;
  }
  payload << "]}";

  const std::string json = payload.str();

  if (!saveJsonPath.empty()) {
    std::ofstream out(saveJsonPath, std::ios::binary);
    out.write(json.data(), std::streamsize(json.size()));
    std::cout << "\n診断JSONを保存しました: " << saveJsonPath << "\n";
  }

  if (!noUpload) {
    std::cout << "[3/3] Oracleサーバーへ送信しています...\n";
    const auto up = uploadJson(json);
    if (up.ok) {
      std::cout << "\n======================================================\n";
      std::cout << "  送信完了しました！ありがとうございました。\n";
      std::cout << "  このまま閉じて大丈夫です。\n";
      std::cout << "======================================================\n";
    } else {
      SYSTEMTIME st{};
      GetLocalTime(&st);
      char fname[64];
      std::snprintf(fname, sizeof(fname), "course-diag-%04d%02d%02d-%02d%02d%02d.json",
                    st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
      std::ofstream out(fname, std::ios::binary);
      out.write(json.data(), std::streamsize(json.size()));
      std::cout << "\n[送信失敗] HTTP=" << up.statusCode << " " << up.error << "\n";
      std::cout << "代わりにローカルへ保存しました: " << fname << "\n";
      std::cout << "このファイルを開発者へ送ってください。\n";
    }
  }

  Gdiplus::GdiplusShutdown(gdiToken);

  if (!noPause) {
    std::cout << "\nEnterキーを押すと終了します..." << std::flush;
    std::string dummy;
    std::getline(std::cin, dummy);
  }
  return 0;
}
