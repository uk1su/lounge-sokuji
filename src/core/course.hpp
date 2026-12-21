#pragma once

#include <QImage>
#include <QString>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace quickscore {

const std::vector<std::string> &canonicalCourseNames();

struct CourseDebugInfo {
  bool engineAvailable{false};
  std::string engineLang;
  std::string engineError;
  int width{0};
  int height{0};
  int bgLuma{0};
  std::string pass1Raw;
  std::string pass2Raw;
  std::string pass3Raw;
  std::string bestCandidate;
  int bestScore{0};
  int secondScore{0};
  std::optional<std::string> matched;
};

class CourseRecognizer {
public:
  CourseRecognizer();
  ~CourseRecognizer();

  static bool isJapaneseOcrAvailable();
  static bool isCourseScreen(const QImage &source);
  static std::string describeCourseScreenCheck(const QImage &source);
  static std::optional<std::string> matchCourseName(const std::string &rawOcrText);
  static std::optional<std::string> resolveCourseInput(const std::string &rawInput);
  std::optional<std::string> recognize(const QImage &source);
  CourseDebugInfo recognizeWithDebug(const QImage &source);

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

class CourseGate {
public:
  std::optional<std::string> observe(const std::optional<std::string> &detectedCourse,
                                     uint64_t nowMs, bool allow = true);
  void reset();
  bool locked() const { return locked_; }
  const std::string &lastCourse() const { return candidate_; }

private:
  bool locked_{false};
  std::string candidate_;
  std::string sentCourse_;
  int stableCount_{0};
  int missCount_{0};
  uint64_t lastTimeMs_{0};
};

} // namespace quickscore
