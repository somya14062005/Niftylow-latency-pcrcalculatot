#include "NiftyEdgeTypes.hpp"
#include <iostream>
#include <cmath>
#include <cassert>
#include <limits>

enum class Sentiment { BULLISH, BEARISH, NEUTRAL, INVALID };
struct PcrResult { double pcr; Sentiment sentiment; bool is_valid; };

inline PcrResult compute_pcr_and_sentiment(double total_call_oi, double total_put_oi) {
    if (total_call_oi <= 0.0) {
        return { std::numeric_limits<double>::quiet_NaN(), Sentiment::INVALID, false };
    }
    double pcr = total_put_oi / total_call_oi;
    Sentiment sentiment = Sentiment::NEUTRAL;
    if (pcr > 1.15) sentiment = Sentiment::BULLISH;
    else if (pcr < 0.85) sentiment = Sentiment::BEARISH;
    return { pcr, sentiment, true };
}

void test_abi_layout() {
    std::cout << "[TEST] Running ABI Layout checks...\n";
    static_assert(sizeof(NiftyEdge::OptionContract) == 64, "OptionContract must be 64 bytes");
    static_assert(alignof(NiftyEdge::OptionContract) == 64, "OptionContract must be 64-byte aligned");
    assert(sizeof(NiftyEdge::OptionContract) == 64);
    std::cout << "[PASS] ABI Layout verified: OptionContract is 64 bytes.\n";
}

void test_pcr_thresholds() {
    std::cout << "[TEST] Running PCR Threshold checks...\n";
    auto r1 = compute_pcr_and_sentiment(1000.0, 1200.0);
    assert(r1.is_valid && r1.sentiment == Sentiment::BULLISH);
    auto r2 = compute_pcr_and_sentiment(1000.0, 800.0);
    assert(r2.is_valid && r2.sentiment == Sentiment::BEARISH);
    auto r3 = compute_pcr_and_sentiment(1000.0, 1150.0);
    assert(r3.is_valid && r3.sentiment == Sentiment::NEUTRAL);
    auto r4 = compute_pcr_and_sentiment(1000.0, 850.0);
    assert(r4.is_valid && r4.sentiment == Sentiment::NEUTRAL);
    std::cout << "[PASS] PCR Thresholds verified successfully.\n";
}

void test_division_by_zero() {
    std::cout << "[TEST] Running Division-by-Zero / Invalid OI checks...\n";
    auto r = compute_pcr_and_sentiment(0.0, 500000.0);
    assert(!r.is_valid);
    assert(r.sentiment == Sentiment::INVALID);
    assert(std::isnan(r.pcr));
    std::cout << "[PASS] Division-by-Zero correctly handled as INVALID / NaN.\n";
}

int main() {
    std::cout << "=== NiftyEdge Unit Test Suite ===\n";
    test_abi_layout();
    test_pcr_thresholds();
    test_division_by_zero();
    std::cout << "=== ALL TESTS PASSED SUCCESSFULLY ===\n";
    return 0;
}
