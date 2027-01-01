/*
 * Copyright (c) 2024 Launch Initiative
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "f_core/utils/c_hashmap.h"
#include "f_core/utils/debouncer.hpp"
#include "f_core/utils/n_saturate.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/ztest.h>

ZTEST(debouncer, test_working_good) {
    using Timestamp = uint32_t;
    using Value = float;
    Value timeOver = 100; //ms
    Value valOver = 10.0; //meters or something

    CDebouncer<ThresholdDirection::Over, Timestamp, Value> db(timeOver, valOver);

    zassert_equal(db.Passed(), false, "Have no data. shouldn't be passing");
    // first sample
    db.Feed(0, 5.0);
    zassert_equal(db.Passed(), false, "Have only one point. shouldn't be passing");

    // second sample
    db.Feed(100, 15.0);
    zassert_equal(db.Passed(), false, "2 points. 1 under, 1 over. shouldn't be passing");
    // second sample
    db.Feed(150, 15.0);
    zassert_equal(db.Passed(), false, "2 points. both over but less than time. shouldn't be passing");

    db.Feed(201, 15.0);
    zassert_equal(db.Passed(), true, "2 points. both over with enough time. should be passing");
}
ZTEST(debouncer, test_working_zig_zag) {
    using Timestamp = uint32_t;
    using Value = float;
    Value timeOver = 100; //ms
    Value valOver = 10.0; //meters or something

    CDebouncer<ThresholdDirection::Over, Timestamp, Value> db(timeOver, valOver);

    zassert_equal(db.Passed(), false, "Have no data. shouldn't be passing");
    // first sample
    db.Feed(0, 5.0);
    zassert_equal(db.Passed(), false, "Have only one point. shouldn't be passing");

    // second sample
    db.Feed(100, 15.0);
    zassert_equal(db.Passed(), false, "2 points. 1 under, 1 over. shouldn't be passing");
    // second sample
    db.Feed(150, 5.0);
    zassert_equal(db.Passed(), false, "fell back under. shouldn't be passing");

    db.Feed(100, 15.0);
    zassert_equal(db.Passed(), false, "2 points. 1 under, 1 over. shouldn't be passing");
}
ZTEST(debouncer, test_simulated_flight) {
    using Timestamp = float;
    using Value = float;
    Value timeOver = 0.25;
    Value valOver = 4.0; //meters or something
    auto flight = [](Timestamp t) -> Value { return (-2 * t * t + 6 * t); };

    CDebouncer<ThresholdDirection::Over, Timestamp, Value> db(timeOver, valOver);

    for (float t = 0; t < 2; t += 0.001f) {
        Value v = flight(t);
        db.Feed(t, v);
        printf("%.3f\t%.3f: %d\n", static_cast<double>(t), static_cast<double>(v), int(db.Passed()));

        if (t < 1.0f + timeOver) {
            zassert_false(db.Passed(), "havent achieved height + timeOver seconds: t=%f, h=%f", static_cast<double>(t), static_cast<double>(v));
        }
        float epsilon = 0.001f;
        if (t > 1.0f + timeOver + epsilon) {
            zassert_true(db.Passed(), "have achieved height for timeOver seconds: t=%f, h=%f", static_cast<double>(t), static_cast<double>(v));
        }
    }
}

ZTEST_SUITE(debouncer, NULL, NULL, NULL, NULL, NULL);

ZTEST(hashmap, test_insert_and_capacity) {
    CHashMap<int, int, 2> map;
    zassert_true(map.Insert(1, 10));
    zassert_false(map.Insert(1, 11), "duplicate key");
    zassert_true(map.Insert(2, 20));
    zassert_false(map.Insert(3, 30), "over capacity");
    zassert_equal(map.Size(), 2);
    zassert_equal(map.Get(1).value(), 10);
    zassert_false(map.Get(3).has_value());
}

ZTEST(hashmap, test_remove) {
    CHashMap<int, int> map = {{1, 10}, {2, 20}, {3, 30}};
    zassert_false(map.Remove(9));
    zassert_equal(map.Size(), 3, "missing key changed the size");
    zassert_true(map.Remove(1));
    zassert_equal(map.Size(), 2);
    zassert_false(map.Contains(1));
    zassert_equal(map.Get(3).value(), 30);

    zassert_true(map.Remove(2));
    zassert_true(map.Remove(3));
    zassert_false(map.Remove(3));
    zassert_equal(map.Size(), 0);
}

ZTEST_SUITE(hashmap, NULL, NULL, NULL, NULL, NULL);

ZTEST(saturate, test_in_range_is_unchanged) {
    zassert_equal(NSaturate::ToInt16(0.0f), 0);
    zassert_equal(NSaturate::ToInt16(12345.9f), 12345);
    zassert_equal(NSaturate::ToInt16(-12345.9f), -12345);
}

ZTEST(saturate, test_boundaries) {
    zassert_equal(NSaturate::ToInt16(32767.0f), INT16_MAX);
    zassert_equal(NSaturate::ToInt16(32768.0f), INT16_MAX);
    zassert_equal(NSaturate::ToInt16(-32768.0f), INT16_MIN);
    zassert_equal(NSaturate::ToInt16(-32769.0f), INT16_MIN);
}

ZTEST(saturate, test_non_finite) {
    zassert_equal(NSaturate::ToInt16(INFINITY), INT16_MAX);
    zassert_equal(NSaturate::ToInt16(-INFINITY), INT16_MIN);
    zassert_equal(NSaturate::ToInt16(NAN), 0);
}

ZTEST_SUITE(saturate, NULL, NULL, NULL, NULL, NULL);
