#include "scoring.hpp"

#include <cassert>
#include <iostream>

using quickscore::Standing;

int main()
{
  quickscore::Session session;
  session.configure({"A", "B", "C", "D"}, 3);
  std::vector<Standing> valid{{1, "A", .99}, {2, "B", .98}, {3, "A", .97}, {4, "C", .99},
                              {5, "B", .96}, {6, "D", .99}, {7, "A", .95}, {8, "C", .99},
                              {9, "B", .94}, {10, "D", .99}, {11, "C", .93}, {12, "D", .92}};
  assert(session.validate(valid).ok);
  assert(session.commit(valid, false));
  const auto totals = session.totals();
  assert(totals.at("A") == 31);
  assert(totals.at("B") == 24);
  assert(totals.at("C") == 16);
  assert(totals.at("D") == 11);

  auto invalid = valid;
  invalid.back().tag = "A";
  assert(!session.validate(invalid).ok);
  assert(!session.commit(invalid, false));
  assert(session.races().size() == 1);
  assert(session.undo());
  assert(session.races().empty());
  assert(!session.undo());

  // 1) Defer Race 1 with an unknown player (rank 2 = +12 pts), commit Race 2,
  //    then recover Race 1 via Screen 2 cumulative totals (82 * 2 = 164).
  auto partialR1 = valid;
  partialR1[1].tag.clear();
  partialR1[1].confidence = 0.0;
  session.deferFirstRace(partialR1);
  assert(session.hasPendingFirstRace());
  assert(session.effectiveRaceCount() == 1);

  assert(session.commit(valid, false));
  assert(session.races().size() == 1);
  assert(session.races()[0].number == 2);
  assert(session.effectiveRaceCount() == 2);

  const std::map<std::string, int> screen2GameTotals{
      {"A", 62}, {"B", 48}, {"C", 32}, {"D", 22}};
  bool reconciledChanged = false;
  assert(session.reconcileWithCumulativeTotals(screen2GameTotals, 2, &reconciledChanged));
  assert(reconciledChanged);
  assert(!session.hasPendingFirstRace());
  assert(session.races().size() == 2);
  assert(session.races()[0].number == 1);
  assert(session.races()[1].number == 2);
  assert(session.races()[0].corrected);
  assert(session.races()[0].standings[1].tag == "B");
  assert(session.totals() == screen2GameTotals);

  // 2) Replace Race 1 manually (simulating correcting a wrong tag earlier) and
  //    then reconcile against cumulative Screen 2 totals.
  auto fixedR1 = valid;
  std::swap(fixedR1[0].tag, fixedR1[1].tag); // swaps A (+15) and B (+12) => A-3, B+3
  assert(session.replaceRace(0, fixedR1, true));
  assert(session.totals().at("A") == 59);
  assert(session.totals().at("B") == 51);
  // If Screen 2 shows game totals are still 62 / 48, reconciliation adjusts delta cleanly:
  reconciledChanged = false;
  assert(session.reconcileWithCumulativeTotals(screen2GameTotals, 2, &reconciledChanged));
  assert(reconciledChanged);
  assert(session.totals() == screen2GameTotals);
  assert(session.teamAdjustments().at("A") == 3);
  assert(session.teamAdjustments().at("B") == -3);

  // 3) Course preservation + 12-race match count
  quickscore::Session twelve;
  twelve.configure({"A", "B", "C", "D"}, 3);
  for (int i = 0; i < 12; ++i) {
    assert(twelve.commit(valid, false, nullptr, i == 0 ? "ウォーターパーク" : "ビッグブルー"));
  }
  assert(twelve.races().size() == 12);
  assert(twelve.races()[0].course == "ウォーターパーク");
  assert(twelve.toJson().find("\"course\": \"ウォーターパーク\"") != std::string::npos);

  // 4) Late start at 3R: import 1-2R summary (span=2, 164 pts), commit 3R..12R -> 12 effective races
  quickscore::Session late;
  late.configure({"A", "B", "C", "D"}, 3);
  const std::map<std::string, int> prior2R{{"A", 50}, {"B", 44}, {"C", 38}, {"D", 32}};
  assert(late.importPriorSummary(2, prior2R));
  assert(late.races().size() == 1);
  assert(late.races()[0].raceSpan == 2);
  assert(late.races()[0].number == 2);
  assert(late.races()[0].label == "1〜2");
  assert(late.effectiveRaceCount() == 2);
  for (int r = 3; r <= 12; ++r)
    assert(late.commit(valid, false));
  assert(late.races().size() == 11);
  assert(late.races().back().number == 12);
  assert(late.effectiveRaceCount() == 12);
  assert(late.totals().at("A") == 50 + 31 * 10);

  // 5) Late start fallback reconciliation when 3R committed before summary
  quickscore::Session lateFallback;
  lateFallback.configure({"A", "B", "C", "D"}, 3);
  assert(lateFallback.commit(valid, false));
  assert(lateFallback.races().size() == 1);
  assert(lateFallback.races()[0].number == 1);
  const std::map<std::string, int> after3RGameTotals{
      {"A", 50 + 31}, {"B", 44 + 24}, {"C", 38 + 16}, {"D", 32 + 11}};
  bool fallbackChanged = false;
  assert(lateFallback.reconcileWithCumulativeTotals(after3RGameTotals, 3, &fallbackChanged));
  assert(fallbackChanged);
  assert(lateFallback.races().size() == 2);
  assert(lateFallback.races()[0].raceSpan == 2);
  assert(lateFallback.races()[0].label == "1〜2");
  assert(lateFallback.races()[1].number == 3);
  assert(lateFallback.effectiveRaceCount() == 3);
  assert(lateFallback.totals() == after3RGameTotals);

  // 6) In-game 0-pt reset offset (DC / Room crash) preserves Sokuji totals and blocks bogus audit
  lateFallback.addInGameScoreOffset(246);
  assert(lateFallback.inGameScoreOffset() == 246);
  bool blockedAuditChanged = true;
  assert(!lateFallback.reconcileWithCumulativeTotals(after3RGameTotals, 3, &blockedAuditChanged));
  assert(!blockedAuditChanged);
  assert(lateFallback.totals() == after3RGameTotals);

  // 7) Auto-confirmed balanced race unlocks single-deficit elimination only after an uncorrected single race
  quickscore::Session gateSession;
  gateSession.configure({"A", "B", "C", "D"}, 3);
  assert(!gateSession.hasAutoConfirmedRace());
  assert(gateSession.commit(valid, true)); // manual correction should not unlock auto-elimination yet
  assert(!gateSession.hasAutoConfirmedRace());
  assert(gateSession.commit(valid, false)); // uncorrected single race unlocks it
  assert(gateSession.hasAutoConfirmedRace());
  gateSession.reset();
  assert(!gateSession.hasAutoConfirmedRace());

  // 8) 2-team swap reconciliation from cumulative totals (e.g., 1R auto-fill E->D was actually
  //    swapped with 1st-place A, revealed by Race 2 cumulative totals)
  quickscore::Session swapSession;
  swapSession.configure({"A", "B", "C", "D"}, 3);
  std::vector<quickscore::Standing> r1Recorded{
      {1, "A", 1.0},  {2, "A", 1.0},  {3, "A", 1.0},  {4, "B", 1.0},
      {5, "B", 1.0},  {6, "B", 1.0},  {7, "C", 1.0},  {8, "C", 1.0},
      {9, "C", 1.0},  {10, "D", 1.0}, {11, "D", 1.0}, {12, "D", 0.95}};
  assert(swapSession.commit(r1Recorded, false));
  // True Race 1 had 1st=D (15pt) and 12th=A (1pt), so A is -14 and D is +14 vs recorded.
  // Recorded R1: A=37, B=24, C=15, D=6. True R1: A=23, B=24, C=15, D=20.
  // Race 2: A=25, B=20, C=20, D=17 -> True cumulative after 2R: A=48, B=44, C=35, D=37.
  std::vector<quickscore::Standing> r2Valid{
      {1, "A", 1.0},  {2, "B", 1.0},  {3, "C", 1.0},  {4, "D", 1.0},
      {5, "D", 1.0},  {6, "C", 1.0},  {7, "A", 1.0},  {8, "B", 1.0},
      {9, "A", 1.0},  {10, "B", 1.0}, {11, "C", 1.0}, {12, "D", 1.0}};
  assert(swapSession.commit(r2Valid, false));
  auto trueAfter2R = swapSession.totals();
  trueAfter2R["A"] -= 14;
  trueAfter2R["D"] += 14;
  bool swapChanged = false;
  assert(swapSession.reconcileWithCumulativeTotals(trueAfter2R, 2, &swapChanged));
  assert(swapChanged);
  assert(swapSession.totals() == trueAfter2R);
  assert(swapSession.teamAdjustments().empty());
  assert(swapSession.races()[0].standings[0].tag == "D");
  assert(swapSession.races()[0].standings[11].tag == "A");

  // 9) Exact 1R reconstruction from 2R pre-race scores (even when R1 had misnamed player AA★ as A)
  quickscore::Session pending1R;
  pending1R.configure({"k", "A", "B", "C"}, 3);
  std::vector<quickscore::Standing> r1Partial{
      {1, "k", 1.0},  {2, "A", 1.0},  {3, "C", 1.0},  {4, "k", 1.0},
      {5, "C", 1.0},  {6, "k", 1.0},  {7, "A", 1.0},  {8, "A", 1.0},
      {9, "A", 0.95}, {10, "B", 1.0}, {11, "B", 1.0}, {12, "C", 1.0}};
  pending1R.deferFirstRace(r1Partial, "ウォーターパーク", 1);
  assert(pending1R.hasPendingFirstRace());
  std::vector<quickscore::Standing> r2Fixed{
      {1, "B", 1.0},  {2, "k", 1.0},  {3, "B", 1.0},  {4, "B", 1.0},
      {5, "k", 1.0},  {6, "k", 1.0},  {7, "A", 1.0},  {8, "C", 1.0},
      {9, "C", 1.0},  {10, "C", 1.0}, {11, "A", 1.0}, {12, "A", 1.0}};
  const std::array<int, 12> r2PrePoints{{3, 15, 2, 4, 7, 9, 12, 1, 8, 10, 5, 6}};
  bool exact1R = false;
  assert(pending1R.resolvePendingFirstRaceFromPreScores(r2Fixed, r2PrePoints, &exact1R));
  assert(exact1R);
  assert(!pending1R.hasPendingFirstRace());
  assert(pending1R.commit(r2Fixed, false));
  assert(pending1R.races().size() == 2);
  assert(pending1R.races()[0].number == 1);
  assert(pending1R.races()[0].label.empty());
  assert(pending1R.races()[0].course == "ウォーターパーク");
  assert(pending1R.races()[0].standings[8].tag == "B");
  assert(pending1R.races()[0].points.at("k") == 31);
  assert(pending1R.races()[0].points.at("A") == 23);
  assert(pending1R.races()[0].points.at("B") == 9);
  assert(pending1R.races()[0].points.at("C") == 19);
  assert(pending1R.totals().at("k") == 58);
  assert(pending1R.totals().at("B") == 43);
  assert(pending1R.totals().at("A") == 32);
  assert(pending1R.totals().at("C") == 31);

  // 10) Summary labels never contain "合計"
  quickscore::Session labelCheck;
  labelCheck.configure({"A", "B", "C", "D"}, 3);
  assert(labelCheck.importPriorSummary(1, {{"A", 31}, {"B", 24}, {"C", 16}, {"D", 11}}));
  assert(labelCheck.races()[0].label.empty());
  labelCheck.reset();
  assert(labelCheck.importPriorSummary(3, {{"A", 90}, {"B", 60}, {"C", 50}, {"D", 46}}));
  assert(labelCheck.races()[0].label == "1〜3");

  // 11) Single-player DC -> CPU -> reconnect -> skipped race recovery lifecycle
  quickscore::Session dcSession;
  dcSession.configure({"A", "B", "C", "D"}, 3);
  assert(dcSession.commit(valid, false)); // R1: A=31, B=24, C=16, D=11 (total 82)
  assert(dcSession.commit(valid, false)); // R2: A=62, B=48, C=32, D=22 (total 164)
  // On R3 pre-scores, 1 player on B DC'd before R3 and was replaced by CPU starting at 0 (lost 15 pts on B)
  const std::map<std::string, int> r3PreTotals{{"A", 62}, {"B", 33}, {"C", 32}, {"D", 22}};
  dcSession.recordScoreReset(164 - 149, r3PreTotals);
  assert(dcSession.inGameScoreOffset() == 15);
  assert(dcSession.hasValidTeamScoreOffsets());
  assert(dcSession.teamScoreOffsets().at("B") == 15);
  assert(dcSession.expectedPreTeamTotals() == r3PreTotals);
  assert(dcSession.commit(valid, false)); // R3: A=93, B=72, C=48, D=33 (in-game expected: A=93, B=57, C=48, D=33)

  // R4 was skipped; on R5 pre-scores, in-game totals reflect R4 played (A=124, B=81, C=64, D=44 -> sum=313)
  const std::map<std::string, int> r5PreInGame{{"A", 124}, {"B", 81}, {"C", 64}, {"D", 44}};
  const auto committed3 = dcSession.committedTotals();
  std::map<std::string, int> r4SkippedTotals;
  for (const auto &t : dcSession.tags()) {
    const int off = dcSession.teamScoreOffsets().count(t) ? dcSession.teamScoreOffsets().at(t) : 0;
    r4SkippedTotals[t] = (r5PreInGame.at(t) + off) - committed3.at(t);
  }
  assert(dcSession.insertSkippedRaces(1, r4SkippedTotals));
  assert(dcSession.races().back().number == 4);
  assert(dcSession.races().back().label.empty());
  assert(dcSession.commit(valid, false)); // R5
  assert(dcSession.races().back().number == 5);

  // 2 skipped races (R6..R7) -> label "6〜7"
  assert(dcSession.insertSkippedRaces(2, {{"A", 62}, {"B", 48}, {"C", 32}, {"D", 22}}));
  assert(dcSession.races().back().number == 7);
  assert(dcSession.races().back().label == "6〜7");

  std::cout << "quickscore core tests passed\n";
}
