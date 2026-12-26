/*
NetFrame on the host (PAR-013): encode/decode round trip, rejects,
target matching, the remote command allowlist and the repeat filter. The filter
across a sender's reboot (critique D1.3 / D4.3): it remembers only the last seq
per sender, so a sender that restarts its count drops exactly the first command
of its new life whose seq equals the last of the old one; NodeNet::begin() seeds
the count from esp_random() so that this is a 1-in-65535 event, not "one command
per boot". Runs in native-test-behavior.
*/
#include <unity.h>

#include <string>
#include <vector>

#include "../../src/net/NetFrame.h"
#include "../../src/net/RemoteCommandPolicy.h"
#include "../../src/net/ReplyJoiner.h"
#include "../../src/net/ReplyTally.h"

void setUp() {}
void tearDown() {}

void test_command_round_trip() {
    net::Frame f;
    f.type = net::FrameType::Command;
    f.netId = 0x52;
    f.seq = 0xBEEF;
    net::setTarget(f, "*");
    const char* text = "PARAM SET behavior.rest_ms 6000";
    net::setText(f, text, strlen(text));
    uint8_t buf[net::kMaxFrameBytes];
    const size_t len = net::encode(f, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT32(net::kHeaderBytes + strlen(text), len);
    net::Frame g;
    TEST_ASSERT_TRUE(net::decode(buf, len, g));
    TEST_ASSERT_EQUAL(net::FrameType::Command, g.type);
    TEST_ASSERT_EQUAL_UINT8(0x52, g.netId);
    TEST_ASSERT_EQUAL_UINT16(0xBEEF, g.seq);
    TEST_ASSERT_EQUAL_STRING("*", g.target);
    TEST_ASSERT_EQUAL_STRING(text, g.text);
    TEST_ASSERT_TRUE(g.last);
}

void test_reply_part_and_long_text_is_cut_to_one_frame() {
    net::Frame f;
    f.type = net::FrameType::Reply;
    f.part = 3;
    f.last = false;
    net::setTarget(f, "E3-long-name");  // cut to 8
    char text[400];
    memset(text, 'x', sizeof(text));
    TEST_ASSERT_EQUAL_UINT32(net::kMaxText, net::setText(f, text, sizeof(text)));
    uint8_t buf[net::kMaxFrameBytes];
    const size_t len = net::encode(f, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT32(net::kMaxFrameBytes, len);
    net::Frame g;
    TEST_ASSERT_TRUE(net::decode(buf, len, g));
    TEST_ASSERT_EQUAL_UINT8(3, g.part);
    TEST_ASSERT_FALSE(g.last);
    TEST_ASSERT_EQUAL_STRING("E3-long-", g.target);
    TEST_ASSERT_EQUAL_UINT32(net::kMaxText, g.textLen);
}

void test_decode_rejects_foreign_or_broken_frames() {
    net::Frame f;
    net::setTarget(f, "E1");
    net::setText(f, "PARAM DUMP", 10);
    uint8_t buf[net::kMaxFrameBytes];
    const size_t len = net::encode(f, buf, sizeof(buf));
    net::Frame g;
    TEST_ASSERT_FALSE(net::decode(buf, net::kHeaderBytes - 1, g));  // short
    buf[0] = 'X';
    TEST_ASSERT_FALSE(net::decode(buf, len, g));  // magic
    buf[0] = 'R';
    buf[2] = 9;
    TEST_ASSERT_FALSE(net::decode(buf, len, g));  // version
    buf[2] = net::kVersion;
    buf[3] = 7;
    TEST_ASSERT_FALSE(net::decode(buf, len, g));  // type
    buf[3] = 1;
    buf[net::kHeaderBytes + 2] = '\n';
    TEST_ASSERT_FALSE(net::decode(buf, len, g));  // a second line hidden in the text
}

void test_targets_and_allowlist() {
    TEST_ASSERT_TRUE(net::targetMatches("*", "E2"));
    TEST_ASSERT_TRUE(net::targetMatches("e2", "E2"));
    TEST_ASSERT_FALSE(net::targetMatches("E3", "E2"));
    TEST_ASSERT_FALSE(net::targetMatches("", "E2"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("PARAM SET output.silent 1"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("param save"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("PARAM DUMP"));  // its reply is paced by the sender
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("RB STATUS"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("WHISPER STATUS"));  // the WHISPER family is remote-allowed like ECHO
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("WHISPERING"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("WHISPER STATUS"));  // the WHISPER family is remote-allowed like ECHO
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("WHISPERING"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("RB CALL"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("LIGHT hsb 120 100 50"));  // the rings tested by radio (#102)
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("light auto"));
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("LIGHTS"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("SELFTEST"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("NET PING"));
    TEST_ASSERT_TRUE(net::remoteCommandAllowed("ECHO STATUS"));  // the echo shell (ECHO-003)
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("ECHOSTATUS"));
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("NET * PARAM SET x 1"));  // the radio does not address itself
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("NET STATUS"));
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("PARAMSET x"));
    TEST_ASSERT_FALSE(net::remoteCommandAllowed("SELFTESTX"));
    TEST_ASSERT_TRUE(net::remoteCommandNeedsOneTarget("SELFTEST chirp n=5"));
    TEST_ASSERT_FALSE(net::remoteCommandNeedsOneTarget("RB STATUS"));
}

void test_seq_filter_drops_repeats_per_sender() {
    net::SeqFilter filter;
    const uint8_t a[6] = {1, 2, 3, 4, 5, 6};
    const uint8_t b[6] = {6, 5, 4, 3, 2, 1};
    TEST_ASSERT_TRUE(filter.accept(a, 10));
    TEST_ASSERT_FALSE(filter.accept(a, 10));  // the repeat of one broadcast
    TEST_ASSERT_TRUE(filter.accept(b, 10));   // another sender, same number
    TEST_ASSERT_TRUE(filter.accept(a, 11));
    TEST_ASSERT_FALSE(filter.accept(a, 11));
}

// One command's copies go a gap apart, and a second command typed at the same moment waits for them: its copies never
// mix with the first's, so a node that lost the first copies still runs the two in order, each once.
void test_command_copies_are_spread_and_never_mix() {
    const uint8_t gw[6] = {1, 2, 3, 4, 5, 6};
    const uint32_t gap = net::CommandCopies::kGapMs;
    net::CommandCopies copies;
    struct Copy {
        uint32_t at;
        uint16_t seq;
    };
    std::vector<Copy> air;
    for (uint16_t seq = 1; seq <= 2; ++seq) {
        for (int i = 0; i < net::CommandCopies::kCount; ++i) {
            air.push_back({copies.nextAt(1000, i == 0), seq});
        }
    }
    TEST_ASSERT_EQUAL_UINT32(1000, air[0].at);
    TEST_ASSERT_EQUAL_UINT32(1000 + gap, air[1].at);
    TEST_ASSERT_EQUAL_UINT32(1000 + 2 * gap, air[2].at);
    for (size_t i = 1; i < air.size(); ++i) {
        TEST_ASSERT_TRUE(air[i].at >= air[i - 1].at && air[i].seq >= air[i - 1].seq);
    }
    // A burst of interference as long as the first two copies: the third still arrives.
    net::SeqFilter filter;
    std::vector<uint16_t> ran;
    for (const Copy& c : air) {
        if (c.at >= 1000 + 2 * gap && filter.accept(gw, c.seq)) {
            ran.push_back(c.seq);
        }
    }
    TEST_ASSERT_EQUAL(2, ran.size());
    TEST_ASSERT_EQUAL_UINT16(1, ran[0]);
    TEST_ASSERT_EQUAL_UINT16(2, ran[1]);
    // Later, and across the clock's wrap: at once again; never 0.
    TEST_ASSERT_EQUAL_UINT32(5000, copies.nextAt(5000, true));
    net::CommandCopies wrap;
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFFUL - 39, wrap.nextAt(0xFFFFFFFFUL - 39, true));
    TEST_ASSERT_EQUAL_UINT32(1, wrap.nextAt(0xFFFFFFFFUL - 39, false));
}

namespace {
// The lines NetGateway prints, one per finished tally.
std::vector<std::string> tallied(net::ReplyTally& t, uint32_t nowMs) {
    std::vector<std::string> out;
    t.service(
        nowMs,
        [&](uint16_t seq, unsigned answered, unsigned known) {
            out.push_back(std::to_string(seq) + ": " + std::to_string(answered) + "/" + std::to_string(known));
        },
        [&](const char* name) { out.back() += std::string(" ") + name; }, [] {});
    return out;
}
}  // namespace

// A command to all that a node missed is named once the wait is over: the nodes heard before that did not answer it.
void test_reply_tally_names_who_did_not_answer() {
    const uint32_t wait = net::ReplyTally::kWaitMs;
    net::ReplyTally t;
    t.sent(7, 1000);
    t.reply("R1", 7);
    t.reply("R1", 7);  // a long reply's second frame
    t.reply("R2", 7);
    t.heard("R12");  // only a log line of it came
    TEST_ASSERT_EQUAL(0, tallied(t, 1000 + wait - 1).size());
    std::vector<std::string> said = tallied(t, 1000 + wait);
    TEST_ASSERT_EQUAL(1, said.size());
    TEST_ASSERT_EQUAL_STRING("7: 2/3 R12", said[0].c_str());
    TEST_ASSERT_EQUAL(0, tallied(t, 1000 + 2 * wait).size());  // said once

    // Two commands under way: each answer counts for its own seq, and a reply to one node's command for none.
    t.sent(8, 20000);
    t.sent(9, 20500);
    t.reply("R1", 8);
    t.reply("R2", 9);
    t.reply("R12", 9);
    t.reply("R1", 9);
    t.reply("R2", 10);
    said = tallied(t, 20500 + wait);
    TEST_ASSERT_EQUAL(2, said.size());
    TEST_ASSERT_EQUAL_STRING("8: 1/3 R2 R12", said[0].c_str());
    TEST_ASSERT_EQUAL_STRING("9: 3/3", said[1].c_str());
}

// More nodes than places, or more commands than tallies: nothing is written outside, the newest are kept.
void test_reply_tally_is_bounded() {
    net::ReplyTally t;
    t.sent(1, 0);
    for (unsigned i = 0; i < net::ReplyTally::kNodes + 5; ++i) {
        t.reply(("N" + std::to_string(i)).c_str(), 1);
    }
    TEST_ASSERT_EQUAL_STRING("1: 20/20", tallied(t, net::ReplyTally::kWaitMs)[0].c_str());
    for (uint16_t seq = 1; seq <= net::ReplyTally::kOpen + 2; ++seq) {
        t.sent(seq, 10000);
    }
    const std::vector<std::string> said = tallied(t, 20000);
    TEST_ASSERT_EQUAL(net::ReplyTally::kOpen, said.size());
    TEST_ASSERT_EQUAL('3', said[0][0]);
}

// A sender reboots and counts from 1 again (NodeNet before D1.3): its first command
// is dropped when the old life ended on seq 1, then the count runs on. Only the last
// seq is remembered, so a reboot after more than one command loses nothing.
void test_seq_filter_across_a_sender_restart_at_seq_1() {
    net::SeqFilter filter;
    const uint8_t gw[6] = {0x24, 0x6F, 0x28, 1, 2, 3};
    // Old life: one command, broadcast three times (CommandCopies).
    TEST_ASSERT_TRUE(filter.accept(gw, 1));
    TEST_ASSERT_FALSE(filter.accept(gw, 1));
    TEST_ASSERT_FALSE(filter.accept(gw, 1));
    // Reboot, the first command of the new life has seq 1 again: every copy dropped.
    TEST_ASSERT_FALSE(filter.accept(gw, 1));
    TEST_ASSERT_FALSE(filter.accept(gw, 1));
    TEST_ASSERT_FALSE(filter.accept(gw, 1));
    TEST_ASSERT_TRUE(filter.accept(gw, 2));  // the next one runs

    net::SeqFilter f2;
    for (uint16_t s = 1; s <= 5; ++s) {
        TEST_ASSERT_TRUE(f2.accept(gw, s));
    }
    // Reboot after five: 1..5 of the new life all run (each differs from the one before).
    for (uint16_t s = 1; s <= 5; ++s) {
        TEST_ASSERT_TRUE(f2.accept(gw, s));
        TEST_ASSERT_FALSE(f2.accept(gw, s));
    }
}

// What the random start buys: the new life's first command runs for every start
// except the one equal to the old life's last seq.
void test_seq_filter_random_start_runs_the_first_command() {
    const uint8_t gw[6] = {0x24, 0x6F, 0x28, 1, 2, 3};
    const uint16_t lastOfOldLife = 0x3A41;
    uint32_t dropped = 0;
    for (uint32_t start = 1; start <= 0xFFFF; ++start) {  // NodeNet never uses seq 0
        net::SeqFilter filter;
        filter.accept(gw, lastOfOldLife);
        if (!filter.accept(gw, static_cast<uint16_t>(start))) {
            ++dropped;
            TEST_ASSERT_EQUAL_UINT16(lastOfOldLife, start);
        }
    }
    TEST_ASSERT_EQUAL_UINT32(1, dropped);
}

// kSenders slots, oldest replaced: after eight other senders a repeat is no longer
// recognized and runs twice. Fewer senders than that stay inside, e.g. five nodes plus a gateway.
void test_seq_filter_forgets_a_sender_after_ksenders_others() {
    net::SeqFilter filter;
    const uint8_t a[6] = {0xA, 0, 0, 0, 0, 1};
    TEST_ASSERT_TRUE(filter.accept(a, 77));
    for (uint8_t i = 0; i < net::SeqFilter::kSenders - 1; ++i) {
        const uint8_t other[6] = {0xB, 0, 0, 0, 0, i};
        TEST_ASSERT_TRUE(filter.accept(other, 1));
    }
    TEST_ASSERT_FALSE(filter.accept(a, 77));  // seven others: still remembered
    const uint8_t eighth[6] = {0xC, 0, 0, 0, 0, 0};
    TEST_ASSERT_TRUE(filter.accept(eighth, 1));
    TEST_ASSERT_TRUE(filter.accept(a, 77));  // its slot was reused
}

// The gateway joins a reply stream: line ends inside frames, a long line across frames.
void test_line_joiner_rebuilds_lines_across_frames() {
    net::LineJoiner<64> j;
    char got[4][65];
    int n = 0;
    auto emit = [&](const char* line, size_t len) {
        memcpy(got[n], line, len);
        got[n][len] = '\0';
        ++n;
    };
    const char f1[] = "first\x1F"
                      "second-sta";
    const char f2[] = "rts-here\x1F"
                      "third";
    j.feed(f1, sizeof(f1) - 1, false, emit);
    TEST_ASSERT_EQUAL_INT(1, n);
    j.feed(f2, sizeof(f2) - 1, true, emit);
    TEST_ASSERT_EQUAL_INT(3, n);
    TEST_ASSERT_EQUAL_STRING("first", got[0]);
    TEST_ASSERT_EQUAL_STRING("second-starts-here", got[1]);
    TEST_ASSERT_EQUAL_STRING("third", got[2]);
}

// After a lost frame the gateway flushes the partial line instead of gluing it to the next one
// (code-review-2026-10-30 N-M-B).
void test_line_joiner_flush_keeps_a_partial_line_apart() {
    net::LineJoiner<64> j;
    char got[4][65];
    int n = 0;
    auto emit = [&](const char* line, size_t len) {
        memcpy(got[n], line, len);
        got[n][len] = '\0';
        ++n;
    };
    const char f1[] = "value=1 then-cut";
    j.feed(f1, sizeof(f1) - 1, false, emit);
    j.flush(emit);  // the next frame was lost
    const char f3[] = "PARAM path=x\x1f";
    j.feed(f3, sizeof(f3) - 1, true, emit);
    TEST_ASSERT_EQUAL_INT(2, n);
    TEST_ASSERT_EQUAL_STRING("value=1 then-cut", got[0]);
    TEST_ASSERT_EQUAL_STRING("PARAM path=x", got[1]);
    j.flush(emit);  // nothing pending: no line
    TEST_ASSERT_EQUAL_INT(2, n);
}

// The Log frame: a node's console line, round trip with its name as the target.
void test_log_frame_round_trip() {
    net::Frame f;
    f.type = net::FrameType::Log;
    f.seq = 77;
    net::setTarget(f, "E4");
    net::setText(f, "RB emit accepted source=idle", 28);
    uint8_t buf[net::kMaxFrameBytes];
    const size_t len = net::encode(f, buf, sizeof(buf));
    net::Frame g;
    TEST_ASSERT_TRUE(net::decode(buf, len, g));
    TEST_ASSERT_EQUAL(static_cast<int>(net::FrameType::Log), static_cast<int>(g.type));
    TEST_ASSERT_EQUAL_STRING("E4", g.target);
    TEST_ASSERT_EQUAL_STRING("RB emit accepted source=idle", g.text);
}

// The mirror: whole lines only, its own "NET " lines kept home, a long line cut to one frame, off at rate 0.
void test_log_mirror_lines_and_filters() {
    static char got[4][net::kMaxText + 1];
    static size_t gotLen[4];
    static int n;
    n = 0;
    auto emit = [](const char* line, size_t len) {
        memcpy(got[n], line, len);
        got[n][len] = '\0';
        gotLen[n] = len;
        ++n;
    };
    net::LogMirror m;
    const char off[] = "RB verdict=x\n";
    m.feed(reinterpret_cast<const uint8_t*>(off), sizeof(off) - 1, 0, emit);
    TEST_ASSERT_EQUAL_INT(0, n);  // rate 0: off
    m.setRate(5);
    const char a[] = "RB emit acc";
    const char b[] = "epted\r\nNET log from=E1 x\nRB verdict=y\n";
    m.feed(reinterpret_cast<const uint8_t*>(a), sizeof(a) - 1, 0, emit);
    TEST_ASSERT_EQUAL_INT(0, n);  // no newline yet
    m.feed(reinterpret_cast<const uint8_t*>(b), sizeof(b) - 1, 0, emit);
    TEST_ASSERT_EQUAL_INT(2, n);
    TEST_ASSERT_EQUAL_STRING("RB emit accepted", got[0]);
    TEST_ASSERT_EQUAL_STRING("RB verdict=y", got[1]);
    static char longLine[400];
    memset(longLine, 'k', sizeof(longLine) - 1);
    longLine[sizeof(longLine) - 1] = '\n';
    m.feed(reinterpret_cast<const uint8_t*>(longLine), sizeof(longLine), 0, emit);
    TEST_ASSERT_EQUAL_INT(3, n);
    TEST_ASSERT_EQUAL_UINT32(net::kMaxText, gotLen[2]);
}

// The rate: a burst of `rate` lines, then one per 1000 / rate ms; the rest counted as dropped.
void test_log_mirror_rate() {
    static int n;
    n = 0;
    auto emit = [](const char*, size_t) { ++n; };
    net::LogMirror m;
    m.setRate(2);
    const char line[] = "RB x\n";
    for (int i = 0; i < 5; ++i) {
        m.feed(reinterpret_cast<const uint8_t*>(line), sizeof(line) - 1, 1000, emit);
    }
    TEST_ASSERT_EQUAL_INT(2, n);
    TEST_ASSERT_EQUAL_UINT32(3, m.dropped());
    m.feed(reinterpret_cast<const uint8_t*>(line), sizeof(line) - 1, 1499, emit);
    TEST_ASSERT_EQUAL_INT(2, n);  // 499 ms: under one line's worth at 2 / s
    m.feed(reinterpret_cast<const uint8_t*>(line), sizeof(line) - 1, 1500, emit);
    TEST_ASSERT_EQUAL_INT(3, n);
    m.feed(reinterpret_cast<const uint8_t*>(line), sizeof(line) - 1, 90000, emit);
    m.feed(reinterpret_cast<const uint8_t*>(line), sizeof(line) - 1, 90000, emit);
    m.feed(reinterpret_cast<const uint8_t*>(line), sizeof(line) - 1, 90000, emit);
    TEST_ASSERT_EQUAL_INT(5, n);  // a long pause refills the burst, not more
}

// The gateway's reassembly as it would print it, one string per line.
static std::vector<std::string> gJoined;
static void feedJoiner(net::ReplyJoiner& j, const char* name, uint16_t seq, unsigned part, bool last,
                       const std::string& text) {
    net::Frame f;
    f.type = net::FrameType::Reply;
    f.seq = seq;
    f.part = static_cast<uint8_t>(part);
    f.last = last;
    net::setTarget(f, name);
    net::setText(f, text.c_str(), text.size());
    j.feed(
        f,
        [](const char* n, uint16_t, uint8_t, bool gap, const char* line, size_t len) {
            gJoined.push_back(std::string(n) + (gap ? " gap " : " ") + std::string(line, len));
        },
        [](const char* n, uint16_t, unsigned parts, unsigned missing) {
            gJoined.push_back(std::string(n) + " done " + std::to_string(parts) + " missing " +
                              std::to_string(missing));
        });
}
static const std::string kEol(1, net::kLineEnd);

// Every node of the field answers `NET *` at once, one frame each in turn: with a slot per node each line stays whole.
void test_reply_joiner_interleaved_field() {
    gJoined.clear();
    net::ReplyJoiner j(16);
    for (unsigned part = 0; part < 4; ++part) {
        for (int node = 1; node <= 16; ++node) {
            const std::string name = "R" + std::to_string(node);
            feedJoiner(j, name.c_str(), 7, part, part == 3, "p" + std::to_string(part));
        }
    }
    TEST_ASSERT_EQUAL_UINT32(32, gJoined.size());
    for (int node = 1; node <= 16; ++node) {
        const std::string name = "R" + std::to_string(node);
        TEST_ASSERT_EQUAL_STRING((name + " p0p1p2p3").c_str(), gJoined[2 * (node - 1)].c_str());
        TEST_ASSERT_EQUAL_STRING((name + " done 4 missing 0").c_str(), gJoined[2 * (node - 1) + 1].c_str());
    }
}

// More nodes than slots: finished replies give way first; a reply cut short shows as a gap at both ends.
void test_reply_joiner_more_nodes_than_slots() {
    gJoined.clear();
    net::ReplyJoiner j(2);
    feedJoiner(j, "R1", 7, 0, false, "one ");
    feedJoiner(j, "R2", 7, 0, true, "two");
    feedJoiner(j, "R3", 7, 0, true, "three");  // takes R2's slot, not R1's
    feedJoiner(j, "R1", 7, 1, true, "whole");
    TEST_ASSERT_EQUAL_STRING("R1 one whole", gJoined[4].c_str());
    gJoined.clear();
    feedJoiner(j, "R1", 8, 0, false, "head");
    feedJoiner(j, "R2", 8, 0, false, "x");
    feedJoiner(j, "R3", 8, 0, false, "y");  // both slots busy: one line is cut
    TEST_ASSERT_EQUAL_UINT32(1, gJoined.size());
    TEST_ASSERT_EQUAL_STRING("R1 gap head", gJoined[0].c_str());
    feedJoiner(j, "R1", 8, 1, true, "tail");
    TEST_ASSERT_EQUAL_STRING("R1 gap tail", gJoined[2].c_str());
    TEST_ASSERT_EQUAL_STRING("R1 done 2 missing 1", gJoined[3].c_str());
}

// A frame that arrives twice is no loss (bench/sessions/2026-12-18-short-call/lag_2026-12-19, seq 56324 and 56755).
void test_reply_joiner_drops_a_repeated_frame() {
    gJoined.clear();
    net::ReplyJoiner j(4);
    feedJoiner(j, "R9", 7, 0, false, "RBT 0 aa");
    feedJoiner(j, "R9", 7, 1, false, "bb" + kEol + "RBT 1 cc");
    feedJoiner(j, "R9", 7, 1, false, "bb" + kEol + "RBT 1 cc");
    feedJoiner(j, "R9", 7, 2, true, "dd" + kEol);
    feedJoiner(j, "R9", 7, 2, true, "dd" + kEol);
    TEST_ASSERT_EQUAL_UINT32(3, gJoined.size());
    TEST_ASSERT_EQUAL_STRING("R9 RBT 0 aabb", gJoined[0].c_str());
    TEST_ASSERT_EQUAL_STRING("R9 RBT 1 ccdd", gJoined[1].c_str());
    TEST_ASSERT_EQUAL_STRING("R9 done 3 missing 0", gJoined[2].c_str());
}

// A lost frame: both pieces of the cut line are marked, the lines after it are whole again.
void test_reply_joiner_marks_both_sides_of_a_loss() {
    gJoined.clear();
    net::ReplyJoiner j(4);
    feedJoiner(j, "R1", 7, 0, false, "a=1" + kEol + "value=25");
    feedJoiner(j, "R1", 7, 2, true, "00 b=2" + kEol + "c=3" + kEol);
    TEST_ASSERT_EQUAL_UINT32(5, gJoined.size());
    TEST_ASSERT_EQUAL_STRING("R1 a=1", gJoined[0].c_str());
    TEST_ASSERT_EQUAL_STRING("R1 gap value=25", gJoined[1].c_str());
    TEST_ASSERT_EQUAL_STRING("R1 gap 00 b=2", gJoined[2].c_str());
    TEST_ASSERT_EQUAL_STRING("R1 c=3", gJoined[3].c_str());
    TEST_ASSERT_EQUAL_STRING("R1 done 3 missing 1", gJoined[4].c_str());
}

// The part number is 8 bits: a reply longer than 256 frames goes on.
void test_reply_joiner_part_number_wraps() {
    gJoined.clear();
    net::ReplyJoiner j(4);
    for (unsigned part = 0; part < 300; ++part) {
        feedJoiner(j, "R1", 7, part, part == 299, part % 2 == 0 ? "x" : kEol);
    }
    TEST_ASSERT_EQUAL_UINT32(151, gJoined.size());
    TEST_ASSERT_EQUAL_STRING("R1 done 300 missing 0", gJoined.back().c_str());
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_command_round_trip);
    RUN_TEST(test_reply_part_and_long_text_is_cut_to_one_frame);
    RUN_TEST(test_decode_rejects_foreign_or_broken_frames);
    RUN_TEST(test_targets_and_allowlist);
    RUN_TEST(test_seq_filter_drops_repeats_per_sender);
    RUN_TEST(test_command_copies_are_spread_and_never_mix);
    RUN_TEST(test_reply_tally_names_who_did_not_answer);
    RUN_TEST(test_reply_tally_is_bounded);
    RUN_TEST(test_seq_filter_across_a_sender_restart_at_seq_1);
    RUN_TEST(test_seq_filter_random_start_runs_the_first_command);
    RUN_TEST(test_seq_filter_forgets_a_sender_after_ksenders_others);
    RUN_TEST(test_line_joiner_rebuilds_lines_across_frames);
    RUN_TEST(test_line_joiner_flush_keeps_a_partial_line_apart);
    RUN_TEST(test_log_frame_round_trip);
    RUN_TEST(test_log_mirror_lines_and_filters);
    RUN_TEST(test_log_mirror_rate);
    RUN_TEST(test_reply_joiner_interleaved_field);
    RUN_TEST(test_reply_joiner_more_nodes_than_slots);
    RUN_TEST(test_reply_joiner_drops_a_repeated_frame);
    RUN_TEST(test_reply_joiner_marks_both_sides_of_a_loss);
    RUN_TEST(test_reply_joiner_part_number_wraps);
    return UNITY_END();
}
