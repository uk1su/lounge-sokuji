#include "scoring.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <set>
#include <sstream>

namespace quickscore {
namespace {
std::string escapeJson(const std::string &value)
{
  std::ostringstream out;
  for (const unsigned char ch : value) {
    switch (ch) {
    case '\\': out << "\\\\"; break;
    case '"': out << "\\\""; break;
    case '\n': out << "\\n"; break;
    case '\r': out << "\\r"; break;
    case '\t': out << "\\t"; break;
    default:
      if (ch < 0x20) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << int(ch);
      else out << ch;
    }
  }
  return out.str();
}
bool trySolveUnknownStandings(const std::vector<Standing> &partial,
                              const std::map<std::string, int> &targetPoints,
                              const std::vector<std::string> &tags,
                              int playersPerTeam,
                              std::vector<Standing> &solved)
{
  if (partial.size() != 12) return false;
  const std::set<std::string> allowed(tags.begin(), tags.end());
  std::vector<size_t> unknownIndices;
  std::map<std::string, int> neededCount;
  std::map<std::string, int> neededPoints = targetPoints;
  for (const auto &t : tags) neededCount[t] = playersPerTeam;

  solved = partial;
  for (size_t i = 0; i < 12; ++i) {
    solved[i].rank = int(i + 1);
    const int pts = kMarioKartPoints[i];
    const auto &tag = partial[i].tag;
    if (!tag.empty() && allowed.count(tag) && partial[i].confidence >= 0.75 &&
        neededCount[tag] > 0 && neededPoints[tag] >= pts) {
      --neededCount[tag];
      neededPoints[tag] -= pts;
    } else {
      solved[i].tag.clear();
      unknownIndices.push_back(i);
    }
  }

  auto dfs = [&](auto &self, size_t uIdx) -> bool {
    if (uIdx == unknownIndices.size()) {
      for (const auto &t : tags) {
        if (neededCount[t] != 0 || neededPoints[t] != 0) return false;
      }
      return true;
    }
    const size_t row = unknownIndices[uIdx];
    const int pts = kMarioKartPoints[row];
    for (const auto &t : tags) {
      if (neededCount[t] <= 0 || neededPoints[t] < pts) continue;
      --neededCount[t];
      neededPoints[t] -= pts;
      solved[row].tag = t;
      solved[row].confidence = 1.0;
      if (self(self, uIdx + 1)) return true;
      neededPoints[t] += pts;
      ++neededCount[t];
      solved[row].tag.clear();
    }
    return false;
  };
  if (dfs(dfs, 0))
    return true;

  // Fallback when an overflow team has a misnamed player ranked ahead of real teammates:
  // allow reassigning rows from overflow teams to deficit teams ONLY if the resulting
  // 12-player assignment matching targetPoints is strictly unique.
  std::map<std::string, int> rawCounts;
  for (const auto &t : tags) rawCounts[t] = 0;
  for (const auto &s : partial) {
    if (!s.tag.empty() && allowed.count(s.tag))
      ++rawCounts[s.tag];
  }
  std::vector<std::string> deficitTags;
  std::set<std::string> overflowTags;
  for (const auto &t : tags) {
    if (rawCounts[t] < playersPerTeam) deficitTags.push_back(t);
    else if (rawCounts[t] > playersPerTeam) overflowTags.insert(t);
  }
  if (deficitTags.empty() || overflowTags.empty())
    return false;

  std::vector<size_t> candidateRows;
  std::map<std::string, int> baseCount;
  std::map<std::string, int> basePoints = targetPoints;
  for (const auto &t : tags) baseCount[t] = playersPerTeam;

  std::vector<Standing> baseSolved = partial;
  for (size_t i = 0; i < 12; ++i) {
    baseSolved[i].rank = int(i + 1);
    const auto &tag = partial[i].tag;
    if (!tag.empty() && allowed.count(tag) && !overflowTags.count(tag) &&
        partial[i].confidence >= 0.75) {
      --baseCount[tag];
      basePoints[tag] -= kMarioKartPoints[i];
      if (baseCount[tag] < 0 || basePoints[tag] < 0)
        return false;
    } else {
      candidateRows.push_back(i);
    }
  }
  std::vector<std::string> flexTags = deficitTags;
  for (const auto &t : overflowTags)
    flexTags.push_back(t);

  int solutionCount = 0;
  std::vector<Standing> uniqueSolution;
  std::vector<Standing> work = baseSolved;
  auto uniqueDfs = [&](auto &self, size_t idx) -> void {
    if (solutionCount > 1)
      return;
    if (idx == candidateRows.size()) {
      for (const auto &t : tags) {
        if (baseCount[t] != 0 || basePoints[t] != 0)
          return;
      }
      ++solutionCount;
      if (solutionCount == 1)
        uniqueSolution = work;
      return;
    }
    const size_t row = candidateRows[idx];
    const int pts = kMarioKartPoints[row];
    for (const auto &t : flexTags) {
      if (baseCount[t] <= 0 || basePoints[t] < pts)
        continue;
      --baseCount[t];
      basePoints[t] -= pts;
      work[row].tag = t;
      work[row].confidence = 1.0;
      self(self, idx + 1);
      basePoints[t] += pts;
      ++baseCount[t];
    }
  };
  uniqueDfs(uniqueDfs, 0);
  if (solutionCount == 1) {
    solved = std::move(uniqueSolution);
    return true;
  }
  return false;
}
} // namespace

bool reconstructFirstRaceFromPreScores(const std::vector<Standing> &currentStandings,
                                       const std::array<int, 12> &prePoints,
                                       std::vector<Standing> &outRace1Standings)
{
  if (currentStandings.size() != 12)
    return false;
  std::vector<Standing> recovered(12);
  std::array<bool, 12> usedRank{};
  for (size_t i = 0; i < 12; ++i) {
    const int pts = prePoints[i];
    int foundRank = 0;
    for (int r = 1; r <= 12; ++r) {
      if (kMarioKartPoints[size_t(r - 1)] == pts) {
        foundRank = r;
        break;
      }
    }
    if (foundRank == 0 || usedRank[size_t(foundRank - 1)])
      return false;
    usedRank[size_t(foundRank - 1)] = true;
    recovered[size_t(foundRank - 1)] = {foundRank, currentStandings[i].tag, 1.0};
  }
  outRace1Standings = std::move(recovered);
  return true;
}

std::map<std::string, int> scoreRace(const std::vector<Standing> &standings)
{
  std::map<std::string, int> result;
  for (const auto &standing : standings) {
    if (standing.rank >= 1 && standing.rank <= 12 && !standing.tag.empty())
      result[standing.tag] += kMarioKartPoints[static_cast<size_t>(standing.rank - 1)];
  }
  return result;
}

ValidationResult validateRace(const std::vector<Standing> &standings,
                              const std::vector<std::string> &teamTags,
                              int playersPerTeam,
                              double minimumConfidence)
{
  ValidationResult result{true, {}};
  const auto fail = [&](std::string message) {
    result.ok = false;
    result.errors.emplace_back(std::move(message));
  };

  if (standings.size() != 12) fail("12人分の順位がありません");
  if (teamTags.empty() || playersPerTeam <= 0 || static_cast<int>(teamTags.size()) * playersPerTeam != 12)
    fail("対戦形式とチーム数が12人構成になっていません");

  std::set<int> ranks;
  std::map<std::string, int> counts;
  const std::set<std::string> allowed(teamTags.begin(), teamTags.end());
  for (const auto &standing : standings) {
    if (standing.rank < 1 || standing.rank > 12 || !ranks.insert(standing.rank).second)
      fail("順位1〜12に重複または欠落があります");
    if (allowed.find(standing.tag) == allowed.end())
      fail("未登録のタグがあります: " + standing.tag);
    else
      ++counts[standing.tag];
    if (!std::isfinite(standing.confidence) || standing.confidence > 1.0 || standing.confidence < minimumConfidence)
      fail(std::to_string(standing.rank) + "位の認識信頼度が低すぎます");
  }
  for (const auto &tag : teamTags) {
    if (counts[tag] != playersPerTeam)
      fail("タグ " + tag + " の人数が " + std::to_string(playersPerTeam) + " 人ではありません");
  }

  const auto scored = scoreRace(standings);
  const int total = std::accumulate(scored.begin(), scored.end(), 0,
                                    [](int sum, const auto &entry) { return sum + entry.second; });
  if (total != 82) fail("得点合計が82点ではありません");

  std::sort(result.errors.begin(), result.errors.end());
  result.errors.erase(std::unique(result.errors.begin(), result.errors.end()), result.errors.end());
  return result;
}

void Session::configure(std::vector<std::string> tags, int playersPerTeam)
{
  tags_ = std::move(tags);
  playersPerTeam_ = playersPerTeam;
}

bool Session::renameTags(const std::vector<std::string> &newTags)
{
  if (tags_.empty() || newTags.size() != tags_.size())
    return false;
  std::set<std::string> uniqueCheck;
  for (const auto &t : newTags) {
    if (t.empty() || !uniqueCheck.insert(t).second)
      return false;
  }
  std::map<std::string, std::string> remap;
  for (size_t i = 0; i < tags_.size(); ++i)
    remap[tags_[i]] = newTags[i];

  const auto mapTag = [&](std::string &tag) {
    auto it = remap.find(tag);
    if (it != remap.end())
      tag = it->second;
  };
  const auto mapScores = [&](const std::map<std::string, int> &in) {
    std::map<std::string, int> out;
    for (const auto &[k, v] : in) {
      auto it = remap.find(k);
      out[it != remap.end() ? it->second : k] += v;
    }
    return out;
  };

  for (auto &race : races_) {
    for (auto &s : race.standings)
      mapTag(s.tag);
    race.points = mapScores(race.points);
  }
  for (auto &s : pendingFirstRaceStandings_)
    mapTag(s.tag);
  teamAdjustments_ = mapScores(teamAdjustments_);
  teamScoreOffsets_ = mapScores(teamScoreOffsets_);
  tags_ = newTags;
  return true;
}

bool Session::hasAutoConfirmedRace() const
{
  return std::any_of(races_.begin(), races_.end(), [](const RaceResult &race) {
    return race.raceSpan == 1 && !race.corrected && race.standings.size() == 12;
  });
}

ValidationResult Session::validate(const std::vector<Standing> &standings) const
{
  return validateRace(standings, tags_, playersPerTeam_);
}

bool Session::commit(std::vector<Standing> standings, bool corrected, ValidationResult *failure,
                     std::string course, int selfRank)
{
  auto validation = validate(standings);
  if (!validation.ok) {
    if (failure) *failure = std::move(validation);
    return false;
  }
  RaceResult race;
  race.raceSpan = 1;
  race.number = static_cast<int>(effectiveRaceCount()) + 1;
  race.selfRank = (selfRank >= 1 && selfRank <= 12) ? selfRank : 0;
  race.points = scoreRace(standings);
  race.standings = std::move(standings);
  race.corrected = corrected;
  race.course = std::move(course);
  races_.push_back(std::move(race));
  renumberRaces();
  return true;
}

bool Session::replaceRace(size_t index, std::vector<Standing> standings, bool corrected,
                          ValidationResult *failure)
{
  if (index >= races_.size() || races_[index].raceSpan != 1) return false;
  auto validation = validate(standings);
  if (!validation.ok) {
    if (failure) *failure = std::move(validation);
    return false;
  }
  races_[index].points = scoreRace(standings);
  races_[index].standings = std::move(standings);
  races_[index].corrected = corrected;
  teamAdjustments_.clear();
  renumberRaces();
  return true;
}

bool Session::setRaceCourse(size_t index, std::string course)
{
  if (index >= races_.size() || races_[index].raceSpan != 1) return false;
  races_[index].course = std::move(course);
  return true;
}

void Session::deferFirstRace(std::vector<Standing> partialStandings, std::string course,
                             int selfRank)
{
  if (!races_.empty() || pendingFirstRace_) return;
  pendingFirstRace_ = true;
  pendingFirstRaceSelfRank_ = (selfRank >= 1 && selfRank <= 12) ? selfRank : 0;
  pendingFirstRaceStandings_ = std::move(partialStandings);
  pendingFirstRaceCourse_ = std::move(course);
}

bool Session::resolvePendingFirstRaceManually(std::vector<Standing> standings, bool corrected,
                                              ValidationResult *failure)
{
  if (!pendingFirstRace_) return false;
  auto validation = validate(standings);
  if (!validation.ok) {
    if (failure) *failure = std::move(validation);
    return false;
  }
  RaceResult race;
  race.number = 1;
  race.selfRank = pendingFirstRaceSelfRank_;
  race.points = scoreRace(standings);
  race.standings = std::move(standings);
  race.corrected = corrected;
  race.course = std::move(pendingFirstRaceCourse_);
  races_.insert(races_.begin(), std::move(race));
  pendingFirstRace_ = false;
  pendingFirstRaceSelfRank_ = 0;
  pendingFirstRaceStandings_.clear();
  pendingFirstRaceCourse_.clear();
  teamAdjustments_.clear();
  renumberRaces();
  return true;
}

bool Session::resolvePendingFirstRaceFromPreScores(const std::vector<Standing> &currentStandings,
                                                   const std::array<int, 12> &prePoints,
                                                   bool *exactStandings)
{
  if (exactStandings) *exactStandings = false;
  if (!pendingFirstRace_ || !races_.empty() || currentStandings.size() != 12)
    return false;

  std::vector<Standing> recovered;
  if (reconstructFirstRaceFromPreScores(currentStandings, prePoints, recovered) &&
      validate(recovered).ok) {
    if (resolvePendingFirstRaceManually(std::move(recovered), true)) {
      if (exactStandings) *exactStandings = true;
      return true;
    }
  }

  int sum = 0;
  std::map<std::string, int> priorTotals;
  for (const auto &t : tags_)
    priorTotals[t] = 0;
  for (size_t i = 0; i < 12; ++i) {
    if (prePoints[i] < 0)
      return false;
    sum += prePoints[i];
    if (priorTotals.count(currentStandings[i].tag))
      priorTotals[currentStandings[i].tag] += prePoints[i];
  }
  if (sum != 82)
    return false;
  return reconcileWithCumulativeTotals(priorTotals, 1);
}

bool Session::reconcileWithCumulativeTotals(const std::map<std::string, int> &gameTotals,
                                            int gameRaceCount, bool *changed)
{
  if (changed) *changed = false;
  if (tags_.empty() || gameRaceCount <= 0 || gameTotals.size() != tags_.size()) return false;
  int sum = 0;
  for (const auto &t : tags_) {
    const auto it = gameTotals.find(t);
    if (it == gameTotals.end() || it->second < 0) return false;
    sum += it->second;
  }
  if (sum != 82 * gameRaceCount) return false;

  if (pendingFirstRace_ && gameRaceCount == static_cast<int>(effectiveRaceCount())) {
    const auto committed = committedTotals();
    std::map<std::string, int> race1Points;
    bool allNonNegative = true;
    for (const auto &t : tags_) {
      const int diff = gameTotals.at(t) - (committed.count(t) ? committed.at(t) : 0);
      race1Points[t] = diff;
      if (diff < 0) allNonNegative = false;
    }

    RaceResult r1;
    r1.number = 1;
    r1.raceSpan = 1;
    r1.selfRank = pendingFirstRaceSelfRank_;
    r1.corrected = true;
    r1.course = std::move(pendingFirstRaceCourse_);
    if (allNonNegative) {
      std::vector<Standing> solved;
      if (trySolveUnknownStandings(pendingFirstRaceStandings_, race1Points, tags_, playersPerTeam_,
                                   solved)) {
        r1.standings = std::move(solved);
        r1.points = scoreRace(r1.standings);
      } else {
        r1.standings = pendingFirstRaceStandings_;
        r1.points = std::move(race1Points);
      }
      teamAdjustments_.clear();
    } else {
      for (const auto &t : tags_) r1.points[t] = 0;
      r1.standings = pendingFirstRaceStandings_;
      for (const auto &t : tags_) {
        const int adj = gameTotals.at(t) - (committed.count(t) ? committed.at(t) : 0);
        if (adj != 0) teamAdjustments_[t] = adj;
      }
    }

    races_.insert(races_.begin(), std::move(r1));
    pendingFirstRace_ = false;
    pendingFirstRaceSelfRank_ = 0;
    pendingFirstRaceStandings_.clear();
    pendingFirstRaceCourse_.clear();
    renumberRaces();
    if (changed) *changed = true;
    return true;
  }

  if (!pendingFirstRace_ && races_.size() == 1 && races_[0].raceSpan == 1 &&
      !races_[0].corrected && inGameScoreOffset_ == 0 && gameRaceCount >= 2) {
    const auto &firstPts = races_[0].points;
    std::map<std::string, int> priorPoints;
    bool ok = true;
    int priorSum = 0;
    for (const auto &t : tags_) {
      const int committedPt = firstPts.count(t) ? firstPts.at(t) : 0;
      const int priorPt = gameTotals.at(t) - committedPt;
      if (priorPt < 0) {
        ok = false;
        break;
      }
      priorPoints[t] = priorPt;
      priorSum += priorPt;
    }
    const int priorRaces = gameRaceCount - 1;
    if (ok && priorSum == 82 * priorRaces) {
      RaceResult summary;
      summary.number = priorRaces;
      summary.raceSpan = priorRaces;
      summary.corrected = true;
      summary.points = std::move(priorPoints);
      summary.label = priorRaces == 1 ? std::string()
                                      : ("1〜" + std::to_string(priorRaces));
      races_.insert(races_.begin(), std::move(summary));
      teamAdjustments_.clear();
      renumberRaces();
      if (changed) *changed = true;
      return true;
    }
  }

  if (!pendingFirstRace_ && inGameScoreOffset_ == 0 &&
      gameRaceCount == static_cast<int>(effectiveRaceCount())) {
    const auto current = totals();
    if (current == gameTotals) return true;
    const auto committed = committedTotals();

    // Check if the discrepancy is a clean 2-team swap (+delta for teamGain, -delta for teamLose)
    // in a single past race (e.g., an auto-filled tag was actually swapped with another team).
    std::string teamGain, teamLose;
    int swapDelta = 0;
    int nonZeroTeams = 0;
    for (const auto &t : tags_) {
      const int delta = gameTotals.at(t) - (committed.count(t) ? committed.at(t) : 0);
      if (delta != 0) {
        ++nonZeroTeams;
        if (delta > 0) {
          teamGain = t;
          swapDelta = delta;
        } else {
          teamLose = t;
        }
      }
    }
    if (nonZeroTeams == 2 && !teamGain.empty() && !teamLose.empty() &&
        (gameTotals.at(teamLose) - (committed.count(teamLose) ? committed.at(teamLose) : 0)) ==
            -swapDelta) {
      struct SwapCandidate {
        size_t raceIdx;
        size_t loseIdx;
        size_t gainIdx;
      };
      std::vector<SwapCandidate> candidates;
      constexpr std::array<int, 12> kPts{15, 12, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
      for (size_t ri = 0; ri < races_.size(); ++ri) {
        const auto &r = races_[ri];
        if (r.corrected || r.raceSpan != 1 || r.standings.size() != 12)
          continue;
        for (size_t i = 0; i < 12; ++i) {
          if (r.standings[i].tag != teamLose || r.standings[i].rank < 1 || r.standings[i].rank > 12)
            continue;
          const int ptLose = kPts[size_t(r.standings[i].rank - 1)];
          for (size_t j = 0; j < 12; ++j) {
            if (r.standings[j].tag != teamGain || r.standings[j].rank < 1 ||
                r.standings[j].rank > 12)
              continue;
            const int ptGain = kPts[size_t(r.standings[j].rank - 1)];
            if (ptLose - ptGain == swapDelta) {
              candidates.push_back({ri, i, j});
            }
          }
        }
      }
      if (candidates.size() > 1) {
        std::vector<SwapCandidate> lowConf;
        for (const auto &c : candidates) {
          const auto &r = races_[c.raceIdx];
          if (r.standings[c.loseIdx].confidence < 0.99 || r.standings[c.gainIdx].confidence < 0.99)
            lowConf.push_back(c);
        }
        if (lowConf.size() == 1)
          candidates = std::move(lowConf);
      }
      if (candidates.size() == 1) {
        const auto &c = candidates[0];
        auto &r = races_[c.raceIdx];
        std::swap(r.standings[c.loseIdx].tag, r.standings[c.gainIdx].tag);
        r.points = scoreRace(r.standings);
        r.corrected = true;
        teamAdjustments_.clear();
        if (changed) *changed = true;
        return true;
      }
    }

    teamAdjustments_.clear();
    for (const auto &t : tags_) {
      const int delta = gameTotals.at(t) - (committed.count(t) ? committed.at(t) : 0);
      if (delta != 0) teamAdjustments_[t] = delta;
    }
    if (changed) *changed = true;
    return true;
  }

  return false;
}

bool Session::importPriorSummary(int priorRaces, const std::map<std::string, int> &priorTotals,
                                 std::string label)
{
  if (priorRaces < 1 || !races_.empty() || pendingFirstRace_ || tags_.empty())
    return false;
  int sum = 0;
  std::map<std::string, int> cleanTotals;
  for (const auto &t : tags_) {
    const auto it = priorTotals.find(t);
    if (it == priorTotals.end() || it->second < 0)
      return false;
    cleanTotals[t] = it->second;
    sum += it->second;
  }
  if (sum != 82 * priorRaces)
    return false;

  RaceResult summary;
  summary.raceSpan = priorRaces;
  summary.number = priorRaces;
  summary.corrected = true;
  summary.points = std::move(cleanTotals);
  summary.label = !label.empty() ? std::move(label)
                                 : (priorRaces == 1
                                        ? std::string()
                                        : ("1〜" + std::to_string(priorRaces)));
  races_.push_back(std::move(summary));
  teamAdjustments_.clear();
  renumberRaces();
  return true;
}

bool Session::restoreRaceAndAdjustments(RaceResult race, bool prepend)
{
  if (prepend) races_.insert(races_.begin(), std::move(race));
  else races_.push_back(std::move(race));
  renumberRaces();
  return true;
}

void Session::setTeamAdjustments(std::map<std::string, int> adjustments)
{
  teamAdjustments_ = std::move(adjustments);
}

void Session::setTeamScoreOffsets(std::map<std::string, int> offsets)
{
  teamScoreOffsets_ = std::move(offsets);
}

void Session::setInGameScoreOffset(int offset)
{
  inGameScoreOffset_ = std::max(0, offset);
}

void Session::addInGameScoreOffset(int delta)
{
  inGameScoreOffset_ = std::max(0, inGameScoreOffset_ + delta);
}

void Session::recordScoreReset(int totalDrop, const std::map<std::string, int> &preTeamTotals)
{
  if (totalDrop <= 0)
    return;
  const auto committed = committedTotals();
  int preSum = 0;
  for (const auto &entry : preTeamTotals)
    preSum += entry.second;

  if (preTeamTotals.empty() || preSum == 0) {
    inGameScoreOffset_ = 82 * static_cast<int>(effectiveRaceCount());
    teamScoreOffsets_.clear();
    for (const auto &t : tags_) {
      const int v = committed.count(t) ? committed.at(t) : 0;
      if (v != 0)
        teamScoreOffsets_[t] = v;
    }
    return;
  }

  if (!hasValidTeamScoreOffsets()) {
    inGameScoreOffset_ += totalDrop;
    teamScoreOffsets_.clear();
    return;
  }

  std::map<std::string, int> nextOffsets = teamScoreOffsets_;
  int deltaSum = 0;
  bool valid = true;
  for (const auto &t : tags_) {
    const int expected =
        (committed.count(t) ? committed.at(t) : 0) - (nextOffsets.count(t) ? nextOffsets.at(t) : 0);
    const int actual = preTeamTotals.count(t) ? preTeamTotals.at(t) : 0;
    const int drop = expected - actual;
    if (drop < 0) {
      valid = false;
      break;
    }
    if (drop > 0)
      nextOffsets[t] += drop;
    deltaSum += drop;
  }
  if (valid && deltaSum == totalDrop) {
    teamScoreOffsets_ = std::move(nextOffsets);
    inGameScoreOffset_ += totalDrop;
  } else {
    inGameScoreOffset_ += totalDrop;
    teamScoreOffsets_.clear();
  }
}

bool Session::hasValidTeamScoreOffsets() const
{
  if (inGameScoreOffset_ == 0)
    return true;
  if (teamScoreOffsets_.empty())
    return false;
  int sum = 0;
  for (const auto &entry : teamScoreOffsets_) {
    if (entry.second < 0)
      return false;
    sum += entry.second;
  }
  return sum == inGameScoreOffset_;
}

std::map<std::string, int> Session::expectedPreTeamTotals() const
{
  auto result = committedTotals();
  for (const auto &t : tags_) {
    const int off = teamScoreOffsets_.count(t) ? teamScoreOffsets_.at(t) : 0;
    result[t] = std::max(0, result[t] - off);
  }
  return result;
}

bool Session::insertSkippedRaces(int skippedCount, const std::map<std::string, int> &skippedTotals)
{
  if (skippedCount < 1 || tags_.empty())
    return false;
  int sum = 0;
  std::map<std::string, int> cleanTotals;
  for (const auto &t : tags_) {
    const auto it = skippedTotals.find(t);
    if (it == skippedTotals.end() || it->second < 0)
      return false;
    cleanTotals[t] = it->second;
    sum += it->second;
  }
  if (sum != 82 * skippedCount)
    return false;

  const int startNo = static_cast<int>(effectiveRaceCount()) + 1;
  const int endNo = startNo + skippedCount - 1;
  RaceResult skipped;
  skipped.raceSpan = skippedCount;
  skipped.number = endNo;
  skipped.corrected = true;
  skipped.points = std::move(cleanTotals);
  if (skippedCount > 1)
    skipped.label = std::to_string(startNo) + "〜" + std::to_string(endNo);
  races_.push_back(std::move(skipped));
  teamAdjustments_.clear();
  renumberRaces();
  return true;
}

size_t Session::effectiveRaceCount() const
{
  size_t count = pendingFirstRace_ ? 1 : 0;
  for (const auto &race : races_)
    count += static_cast<size_t>(std::max(1, race.raceSpan));
  return count;
}

void Session::renumberRaces()
{
  int nextRace = pendingFirstRace_ ? 2 : 1;
  for (auto &r : races_) {
    const int span = std::max(1, r.raceSpan);
    nextRace += span - 1;
    r.number = nextRace;
    ++nextRace;
  }
}

bool Session::undo()
{
  if (!races_.empty()) {
    races_.pop_back();
    teamAdjustments_.clear();
    return true;
  }
  if (pendingFirstRace_) {
    pendingFirstRace_ = false;
    pendingFirstRaceStandings_.clear();
    pendingFirstRaceCourse_.clear();
    teamAdjustments_.clear();
    return true;
  }
  return false;
}

void Session::reset()
{
  races_.clear();
  teamAdjustments_.clear();
  teamScoreOffsets_.clear();
  inGameScoreOffset_ = 0;
  pendingFirstRace_ = false;
  pendingFirstRaceSelfRank_ = 0;
  pendingFirstRaceStandings_.clear();
  pendingFirstRaceCourse_.clear();
}

std::map<std::string, int> Session::committedTotals() const
{
  std::map<std::string, int> result;
  for (const auto &tag : tags_) result[tag] = 0;
  for (const auto &race : races_)
    for (const auto &entry : race.points) result[entry.first] += entry.second;
  return result;
}

std::map<std::string, int> Session::totals() const
{
  auto result = committedTotals();
  for (const auto &entry : teamAdjustments_) result[entry.first] += entry.second;
  return result;
}

std::string Session::toJson() const
{
  std::ostringstream out;
  out << "{\n  \"playersPerTeam\": " << playersPerTeam_ << ",\n  \"teams\": [";
  for (size_t i = 0; i < tags_.size(); ++i) {
    if (i) out << ", ";
    out << '"' << escapeJson(tags_[i]) << '"';
  }
  out << "],\n  \"inGameScoreOffset\": " << inGameScoreOffset_
      << ",\n  \"pendingFirstRace\": " << (pendingFirstRace_ ? "true" : "false")
      << ",\n  \"pendingFirstRaceSelfRank\": " << pendingFirstRaceSelfRank_
      << ",\n  \"pendingFirstRaceCourse\": \"" << escapeJson(pendingFirstRaceCourse_)
      << "\",\n  \"pendingFirstRaceStandings\": [";
  for (size_t j = 0; j < pendingFirstRaceStandings_.size(); ++j) {
    if (j) out << ',';
    const auto &s = pendingFirstRaceStandings_[j];
    out << "{\"rank\":" << s.rank << ",\"tag\":\"" << escapeJson(s.tag)
        << "\",\"confidence\":" << std::fixed << std::setprecision(3) << s.confidence << '}';
  }
  out << "],\n  \"teamAdjustments\": {";
  bool firstAdj = true;
  for (const auto &entry : teamAdjustments_) {
    if (!firstAdj) out << ',';
    firstAdj = false;
    out << '"' << escapeJson(entry.first) << "\": " << entry.second;
  }
  out << "},\n  \"teamScoreOffsets\": {";
  bool firstOff = true;
  for (const auto &entry : teamScoreOffsets_) {
    if (!firstOff) out << ',';
    firstOff = false;
    out << '"' << escapeJson(entry.first) << "\": " << entry.second;
  }
  out << "},\n  \"races\": [";
  for (size_t i = 0; i < races_.size(); ++i) {
    const auto &race = races_[i];
    if (i) out << ',';
    out << "\n    {\"number\": " << race.number << ", \"raceSpan\": " << std::max(1, race.raceSpan);
    if (race.selfRank >= 1 && race.selfRank <= 12)
      out << ", \"selfRank\": " << race.selfRank;
    out << ", \"label\": \"" << escapeJson(race.label) << "\", \"corrected\": "
        << (race.corrected ? "true" : "false") << ", \"course\": \""
        << escapeJson(race.course) << "\", \"points\": {";
    bool firstPt = true;
    for (const auto &entry : race.points) {
      if (!firstPt) out << ',';
      firstPt = false;
      out << '"' << escapeJson(entry.first) << "\": " << entry.second;
    }
    out << "}, \"standings\": [";
    for (size_t j = 0; j < race.standings.size(); ++j) {
      if (j) out << ',';
      const auto &s = race.standings[j];
      out << "{\"rank\":" << s.rank << ",\"tag\":\"" << escapeJson(s.tag)
          << "\",\"confidence\":" << std::fixed << std::setprecision(3) << s.confidence << '}';
    }
    out << "]}";
  }
  out << "\n  ]\n}\n";
  return out.str();
}

bool trySolveUnknownStandings(const std::vector<Standing> &partial,
                              const std::map<std::string, int> &targetPoints,
                              const std::vector<std::string> &tags,
                              int playersPerTeam,
                              std::vector<Standing> &solved)
{
  if (partial.size() != 12) return false;
  const std::set<std::string> allowed(tags.begin(), tags.end());
  std::vector<size_t> unknownIndices;
  std::map<std::string, int> neededCount;
  std::map<std::string, int> neededPoints = targetPoints;
  for (const auto &t : tags) neededCount[t] = playersPerTeam;

  solved = partial;
  for (size_t i = 0; i < 12; ++i) {
    solved[i].rank = int(i + 1);
    const int pts = kMarioKartPoints[i];
    const auto &tag = partial[i].tag;
    if (!tag.empty() && allowed.count(tag) && partial[i].confidence >= 0.75 &&
        neededCount[tag] > 0 && neededPoints[tag] >= pts) {
      --neededCount[tag];
      neededPoints[tag] -= pts;
    } else {
      solved[i].tag.clear();
      unknownIndices.push_back(i);
    }
  }

  auto dfs = [&](auto &self, size_t uIdx) -> bool {
    if (uIdx == unknownIndices.size()) {
      for (const auto &t : tags) {
        if (neededCount[t] != 0 || neededPoints[t] != 0) return false;
      }
      return true;
    }
    const size_t row = unknownIndices[uIdx];
    const int pts = kMarioKartPoints[row];
    for (const auto &t : tags) {
      if (neededCount[t] <= 0 || neededPoints[t] < pts) continue;
      --neededCount[t];
      neededPoints[t] -= pts;
      solved[row].tag = t;
      solved[row].confidence = 1.0;
      if (self(self, uIdx + 1)) return true;
      neededPoints[t] += pts;
      ++neededCount[t];
      solved[row].tag.clear();
    }
    return false;
  };
  return dfs(dfs, 0);
}
} // namespace quickscore
