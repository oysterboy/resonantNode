/*
NodeEventLog on the host: the ring the gateway reads one node at a time for the field timeline. Events are numbered
from 1; a read from any seq returns what is still held, from the oldest when the asked seq was overwritten; a full
ring keeps the newest. Runs in native-test-behavior.
*/
#include <unity.h>

#include "../../src/behavior/ResonantBehavior.h"
#include "../../src/modes/resonant/ResonantNodeEvents.h"

using node_events::Event;
using node_events::EventLog;
using node_events::Kind;

void setUp() {}
void tearDown() {}

void test_events_are_numbered_and_read_from_a_seq() {
    EventLog log;
    TEST_ASSERT_TRUE(log.begin(8));
    log.add(Kind::Idle, 1000, 3000);
    log.add(Kind::Heard, 1500, 3250, 0, 'c');
    log.add(Kind::Answer, 2100, 3000, 3250);
    TEST_ASSERT_EQUAL_UINT32(4, log.next());
    Event out[8];
    TEST_ASSERT_EQUAL(2, log.read(2, out, 8));
    TEST_ASSERT_EQUAL_UINT32(2, out[0].seq);
    TEST_ASSERT_EQUAL('H', out[0].kind);
    TEST_ASSERT_EQUAL('c', out[0].how);
    TEST_ASSERT_EQUAL_UINT32(3, out[1].seq);
    TEST_ASSERT_EQUAL_UINT16(3250, out[1].ref);
    TEST_ASSERT_EQUAL(0, log.read(4, out, 8));  // nothing new
}

void test_a_full_ring_keeps_the_newest() {
    EventLog log;
    log.begin(4);
    for (uint32_t i = 0; i < 10; ++i) {
        log.add(Kind::Rest, i * 100, 0);
    }
    TEST_ASSERT_EQUAL_UINT32(7, log.oldest());
    Event out[8];
    TEST_ASSERT_EQUAL(4, log.read(1, out, 8));  // asked from 1, gets 7..10
    TEST_ASSERT_EQUAL_UINT32(7, out[0].seq);
    TEST_ASSERT_EQUAL_UINT32(900, out[3].ms);
    TEST_ASSERT_EQUAL(2, log.read(9, out, 2));
}

void test_read_is_capped_and_an_unstarted_log_is_empty() {
    EventLog off;
    off.add(Kind::Idle, 1, 3000);
    Event out[4];
    TEST_ASSERT_EQUAL(0, off.read(1, out, 4));
    EventLog log;
    log.begin(16);
    for (uint32_t i = 0; i < 6; ++i) {
        log.add(Kind::Move, i, 2500 + 50 * i, 0, 'g');
    }
    TEST_ASSERT_EQUAL(3, log.read(1, out, 3));
    TEST_ASSERT_EQUAL_UINT16(2600, out[2].hz);
}

// Only an answer to a heard train is logged as one that answers: a beat of the firefly clock, an idle call and a call
// on an operator's word carry their own letter and no note answered.
void test_each_call_is_logged_by_why_it_was_played() {
    using Source = ResonantBehavior::ChirpRequestSource;
    struct {
        Source source;
        char kind;
        char how;
        bool answers;
    } const cases[] = {
        {Source::HeardPattern, 'A', '-', true}, {Source::Again, 'A', 'a', false}, {Source::Idle, 'I', '-', false},
        {Source::Firefly, 'B', '-', false},     {Source::Call, 'C', 'c', false},  {Source::SelfTest, 'C', 't', false},
    };
    for (const auto& c : cases) {
        const node_events::CallEvent e = node_events::callEvent(c.source);
        TEST_ASSERT_EQUAL(c.kind, static_cast<char>(e.kind));
        TEST_ASSERT_EQUAL(c.how, e.how);
        TEST_ASSERT_EQUAL(c.answers, e.answersTrain);
    }
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_events_are_numbered_and_read_from_a_seq);
    RUN_TEST(test_a_full_ring_keeps_the_newest);
    RUN_TEST(test_read_is_capped_and_an_unstarted_log_is_empty);
    RUN_TEST(test_each_call_is_logged_by_why_it_was_played);
    return UNITY_END();
}
