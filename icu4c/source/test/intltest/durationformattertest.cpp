// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

#include <stdlib.h>

#include "unicode/utypes.h"

#if !UCONFIG_NO_FORMATTING

#include "unicode/durationformatter.h"
#include "unicode/localpointer.h"
#include "unicode/ulistformatter.h"
#include "unicode/unum.h"
#include "cmemory.h"
#include "cstring.h"
#include "durationformattertest.h"

// The expected strings were checked against Intl.DurationFormat in V8
// (Node 24.24, ICU 78.3), which follows the same ECMA-402 algorithm.

namespace {

struct DurationCase {
    const char* locale;
    UDurationFormatStyle style;
    // Unit options as "unit=style" or "unitDisplay=auto|always" pairs, or "fd=N".
    const char* options;
    int64_t fields[UDURFMT_UNIT_NANOSECONDS + 1];
    const char16_t* expected;
};

UDurationFormatUnitStyle unitStyleFromName(const char* name) {
    static const char* names[] = {"long", "short", "narrow", "numeric", "2-digit"};
    for (int32_t i = 0; i < UPRV_LENGTHOF(names); i++) {
        if (uprv_strcmp(name, names[i]) == 0) {
            return static_cast<UDurationFormatUnitStyle>(i);
        }
    }
    return UDURFMT_UNIT_STYLE_UNDEFINED;
}

int32_t unitFromName(const char* name, int32_t length) {
    static const char* names[] = {"years", "months", "weeks", "days", "hours", "minutes",
                                  "seconds", "milliseconds", "microseconds", "nanoseconds"};
    for (int32_t i = 0; i < UPRV_LENGTHOF(names); i++) {
        if (static_cast<int32_t>(uprv_strlen(names[i])) == length &&
                uprv_strncmp(name, names[i], length) == 0) {
            return i;
        }
    }
    return -1;
}

/** Parses "hours=numeric secondsDisplay=always fd=3" into options. */
icu::DurationFormatOptions parseOptions(UDurationFormatStyle style, const char* text) {
    icu::DurationFormatOptions options;
    options.setStyle(style);
    char buffer[200];
    uprv_strcpy(buffer, text);
    for (char* item = buffer; *item != 0;) {
        char* end = item;
        while (*end != 0 && *end != ' ') {
            end++;
        }
        char* next = *end == 0 ? end : end + 1;
        *end = 0;
        char* value = uprv_strchr(item, '=');
        *value++ = 0;
        const char* display = uprv_strstr(item, "Display");
        if (uprv_strcmp(item, "fd") == 0) {
            options.setFractionalDigits(atoi(value));
        } else if (display != nullptr) {
            const int32_t unit = unitFromName(item, static_cast<int32_t>(display - item));
            options.setUnitDisplay(static_cast<UDurationFormatUnit>(unit),
                uprv_strcmp(value, "always") == 0 ? UDURFMT_DISPLAY_ALWAYS : UDURFMT_DISPLAY_AUTO);
        } else {
            const int32_t unit = unitFromName(item, static_cast<int32_t>(uprv_strlen(item)));
            options.setUnitStyle(static_cast<UDurationFormatUnit>(unit), unitStyleFromName(value));
        }
        item = next;
    }
    return options;
}

icu::Duration makeDuration(const int64_t (&fields)[UDURFMT_UNIT_NANOSECONDS + 1]) {
    icu::Duration duration;
    for (int32_t unit = 0; unit <= UDURFMT_UNIT_NANOSECONDS; unit++) {
        duration.set(static_cast<UDurationFormatUnit>(unit), fields[unit]);
    }
    return duration;
}

}  // namespace

void DurationFormatterTest::runIndexedTest(int32_t index, UBool exec, const char*& name, char* /*par*/) {
    if (exec) {
        logln("TestSuite DurationFormatterTest: ");
    }
    TESTCASE_AUTO_BEGIN;
    TESTCASE_AUTO(TestStyles);
    TESTCASE_AUTO(TestNegative);
    TESTCASE_AUTO(TestFractional);
    TESTCASE_AUTO(TestUnitOptions);
    TESTCASE_AUTO(TestLocales);
    TESTCASE_AUTO(TestInvalidOptions);
    TESTCASE_AUTO(TestInvalidDurations);
    TESTCASE_AUTO(TestFormattedValue);
    TESTCASE_AUTO(TestValueObjects);
    TESTCASE_AUTO_END;
}

void DurationFormatterTest::check(const char* table, int32_t index, const char* locale,
                                  const icu::DurationFormatOptions& options,
                                  const icu::Duration& duration, const char16_t* expected) {
    IcuTestErrorCode status(*this, "check");
    icu::LocalPointer<icu::DurationFormatter> fmt(
        icu::DurationFormatter::createInstance(icu::Locale::forLanguageTag(locale, status), options, status));
    if (status.errDataIfFailureAndReset("%s[%d]: createInstance(%s)", table, index, locale)) {
        return;
    }
    icu::UnicodeString result;
    fmt->format(duration, result, status);
    if (status.errIfFailureAndReset("%s[%d]: format", table, index)) {
        return;
    }
    assertEquals(icu::UnicodeString(table, -1, US_INV) + u"[" + Int64ToUnicodeString(index) + u"] " + locale,
                 icu::UnicodeString(expected), result);
}

#define CHECK_CASES(cases) \
    for (int32_t i = 0; i < UPRV_LENGTHOF(cases); i++) { \
        const DurationCase& c = cases[i]; \
        check(#cases, i, c.locale, parseOptions(c.style, c.options), makeDuration(c.fields), c.expected); \
    }

namespace {

// BEGIN GENERATED TABLES
// Generated by tablas.py from the comparison with V8.

const DurationCase kStyleCases[] = {
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u""},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u""},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u""},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u"0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, u"1 second"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, u"1 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, u"1s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 1, 0, 0, 0}, u"0:00:01"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hr, 5 min, 3 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h 5m 3s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hr, 5 min"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2h 5m"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "", {1, 2, 3, 3, 4, 5, 6, 7, 8, 9}, u"1 year, 2 months, 3 weeks, 3 days, 4 hours, 5 minutes, 6 seconds, 7 milliseconds, 8 microseconds, 9 nanoseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {1, 2, 3, 3, 4, 5, 6, 7, 8, 9}, u"1 yr, 2 mths, 3 wks, 3 days, 4 hr, 5 min, 6 sec, 7 ms, 8 \u03BCs, 9 ns"},
    {"en", UDURFMT_STYLE_NARROW, "", {1, 2, 3, 3, 4, 5, 6, 7, 8, 9}, u"1y 2m 3w 3d 4h 5m 6s 7ms 8\u03BCs 9ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {1, 2, 3, 3, 4, 5, 6, 7, 8, 9}, u"1 yr, 2 mths, 3 wks, 3 days, 4:05:06.007008009"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 1, 0, 5, 0, 0, 0, 0}, u"1 day, 5 minutes"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 1, 0, 5, 0, 0, 0, 0}, u"1 day, 5 min"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 1, 0, 5, 0, 0, 0, 0}, u"1d 5m"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 1, 0, 5, 0, 0, 0, 0}, u"1 day, 0:05:00"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"5 seconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"5 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"5s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1 second, 500 milliseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1 sec, 500 ms"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1s 500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01.5"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 0, 1234, 0, 0}, u"1,234 milliseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 0, 1234, 0, 0}, u"1,234 ms"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 0, 1234, 0, 0}, u"1,234ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 1234, 0, 0}, u"0:00:01.234"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500 microseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500 \u03BCs"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00.0015"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456,789 nanoseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456,789 ns"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456,789ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00.123456789"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 100, 1000, 10000, 0, 0, 0}, u"100 hours, 1,000 minutes, 10,000 seconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 100, 1000, 10000, 0, 0, 0}, u"100 hr, 1,000 min, 10,000 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 100, 1000, 10000, 0, 0, 0}, u"100h 1,000m 10,000s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 100, 1000, 10000, 0, 0, 0}, u"100:1000:10000"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 104249991374, 0, 0, 0, 0, 0, 0}, u"104,249,991,374 days"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 104249991374, 0, 0, 0, 0, 0, 0}, u"104,249,991,374 days"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 104249991374, 0, 0, 0, 0, 0, 0}, u"104,249,991,374d"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 104249991374, 0, 0, 0, 0, 0, 0}, u"104,249,991,374 days, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "", {4294967295, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u"4,294,967,295 years"},
    {"en", UDURFMT_STYLE_SHORT, "", {4294967295, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u"4,294,967,295 yrs"},
    {"en", UDURFMT_STYLE_NARROW, "", {4294967295, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u"4,294,967,295y"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {4294967295, 0, 0, 0, 0, 0, 0, 0, 0, 0}, u"4,294,967,295 yrs, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 9007199254740991, 0, 0, 0}, u"9,007,199,254,740,991 seconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 9007199254740991, 0, 0, 0}, u"9,007,199,254,740,991 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 9007199254740991, 0, 0, 0}, u"9,007,199,254,740,991s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 9007199254740991, 0, 0, 0}, u"0:00:9007199254740991"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 2, 1, 0, 0, 0, 0, 0, 0}, u"2 weeks, 1 day"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 2, 1, 0, 0, 0, 0, 0, 0}, u"2 wks, 1 day"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 2, 1, 0, 0, 0, 0, 0, 0}, u"2w 1d"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 2, 1, 0, 0, 0, 0, 0, 0}, u"2 wks, 1 day, 0:00:00"},
};

const DurationCase kNegativeCases[] = {
    {"en", UDURFMT_STYLE_LONG, "", {-1, -2, -3, -3, -4, -5, -6, -7, -8, -9}, u"-1 year, 2 months, 3 weeks, 3 days, 4 hours, 5 minutes, 6 seconds, 7 milliseconds, 8 microseconds, 9 nanoseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {-1, -2, -3, -3, -4, -5, -6, -7, -8, -9}, u"-1 yr, 2 mths, 3 wks, 3 days, 4 hr, 5 min, 6 sec, 7 ms, 8 \u03BCs, 9 ns"},
    {"en", UDURFMT_STYLE_NARROW, "", {-1, -2, -3, -3, -4, -5, -6, -7, -8, -9}, u"-1y 2m 3w 3d 4h 5m 6s 7ms 8\u03BCs 9ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {-1, -2, -3, -3, -4, -5, -6, -7, -8, -9}, u"-1 yr, 2 mths, 3 wks, 3 days, 4:05:06.007008009"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, -2, -5, 0, 0, 0, 0}, u"-2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, -2, -5, 0, 0, 0, 0}, u"-2 hr, 5 min"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, -2, -5, 0, 0, 0, 0}, u"-2h 5m"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, -2, -5, 0, 0, 0, 0}, u"-2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, -5, 0, 0, 0, 0}, u"-5 minutes"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, -5, 0, 0, 0, 0}, u"-5 min"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, -5, 0, 0, 0, 0}, u"-5m"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, -5, 0, 0, 0, 0}, u"-0:05:00"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, -1, 0, 0, 0}, u"-1 second"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, -1, 0, 0, 0}, u"-1 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, -1, 0, 0, 0}, u"-1s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, -1, 0, 0, 0}, u"-0:00:01"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 0, -500, 0, 0}, u"-500 milliseconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 0, -500, 0, 0}, u"-500 ms"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 0, -500, 0, 0}, u"-500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, -500, 0, 0}, u"-0:00:00.5"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, -1}, u"-1 nanosecond"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, -1}, u"-1 ns"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, -1}, u"-1ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 0, 0, -1}, u"-0:00:00.000000001"},
    {"en", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 day, 3 seconds"},
    {"en", UDURFMT_STYLE_SHORT, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 day, 3 sec"},
    {"en", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1d 3s"},
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 day, 0:00:03"},
};

const DurationCase kFractionalCases[] = {
    {"en", UDURFMT_STYLE_NARROW, "fd=0", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1s 500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=0", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01"},
    {"en", UDURFMT_STYLE_NARROW, "fd=0", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59s 999ms 999\u03BCs 999ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=0", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"0:00:59"},
    {"en", UDURFMT_STYLE_NARROW, "fd=0", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=0", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00"},
    {"en", UDURFMT_STYLE_NARROW, "fd=0", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456,789ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=0", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00"},
    {"en", UDURFMT_STYLE_NARROW, "fd=3", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1s 500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=3", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01.500"},
    {"en", UDURFMT_STYLE_NARROW, "fd=3", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59s 999ms 999\u03BCs 999ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=3", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"0:00:59.999"},
    {"en", UDURFMT_STYLE_NARROW, "fd=3", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=3", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00.001"},
    {"en", UDURFMT_STYLE_NARROW, "fd=3", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456,789ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=3", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00.123"},
    {"en", UDURFMT_STYLE_NARROW, "fd=9", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1s 500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=9", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01.500000000"},
    {"en", UDURFMT_STYLE_NARROW, "fd=9", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59s 999ms 999\u03BCs 999ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=9", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"0:00:59.999999999"},
    {"en", UDURFMT_STYLE_NARROW, "fd=9", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=9", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00.001500000"},
    {"en", UDURFMT_STYLE_NARROW, "fd=9", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456,789ns"},
    {"en", UDURFMT_STYLE_DIGITAL, "fd=9", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00.123456789"},
    {"en", UDURFMT_STYLE_NARROW, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1.5s"},
    {"en", UDURFMT_STYLE_DIGITAL, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01.5"},
    {"en", UDURFMT_STYLE_NARROW, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59.999999999s"},
    {"en", UDURFMT_STYLE_DIGITAL, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"0:00:59.999999999"},
    {"en", UDURFMT_STYLE_NARROW, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0.0015s"},
    {"en", UDURFMT_STYLE_DIGITAL, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00.0015"},
    {"en", UDURFMT_STYLE_NARROW, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0.123456789s"},
    {"en", UDURFMT_STYLE_DIGITAL, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00.123456789"},
    {"en", UDURFMT_STYLE_NARROW, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1s 500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01.5"},
    {"en", UDURFMT_STYLE_NARROW, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59s 999.999999ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"0:00:59.999999999"},
    {"en", UDURFMT_STYLE_NARROW, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1.5ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00.0015"},
    {"en", UDURFMT_STYLE_NARROW, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123.456789ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "microseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00.123456789"},
    {"en", UDURFMT_STYLE_NARROW, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1s 500ms"},
    {"en", UDURFMT_STYLE_DIGITAL, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"0:00:01.5"},
    {"en", UDURFMT_STYLE_NARROW, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59s 999ms 999.999\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"0:00:59.999999999"},
    {"en", UDURFMT_STYLE_NARROW, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"1,500\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 1500, 0}, u"0:00:00.0015"},
    {"en", UDURFMT_STYLE_NARROW, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"123,456.789\u03BCs"},
    {"en", UDURFMT_STYLE_DIGITAL, "nanoseconds=numeric", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0:00:00.123456789"},
    {"en", UDURFMT_STYLE_LONG, "seconds=long milliseconds=numeric fd=2", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1.50 seconds"},
    {"en", UDURFMT_STYLE_NARROW, "seconds=long milliseconds=numeric fd=2", {0, 0, 0, 0, 0, 0, 1, 500, 0, 0}, u"1.50 seconds"},
    {"en", UDURFMT_STYLE_LONG, "seconds=long milliseconds=numeric fd=2", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59.99 seconds"},
    {"en", UDURFMT_STYLE_NARROW, "seconds=long milliseconds=numeric fd=2", {0, 0, 0, 0, 0, 0, 59, 999, 999, 999}, u"59.99 seconds"},
    {"en", UDURFMT_STYLE_LONG, "seconds=long milliseconds=numeric fd=2", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0.12 seconds"},
    {"en", UDURFMT_STYLE_NARROW, "seconds=long milliseconds=numeric fd=2", {0, 0, 0, 0, 0, 0, 0, 0, 0, 123456789}, u"0.12 seconds"},
    // V8 rounds through a double here: 0:00:9007199254740.99
    {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 9007199254740991, 0, 0}, u"0:00:9007199254740.991"},
    // V8 rounds through a double here: 0:00:9007199254740.990000000
    {"en", UDURFMT_STYLE_DIGITAL, "fd=9", {0, 0, 0, 0, 0, 0, 0, 9007199254740991, 0, 0}, u"0:00:9007199254740.991000000"},
};

const DurationCase kUnitOptionCases[] = {
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0 hours"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 hours, 5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "minutesDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutesDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "minutesDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutesDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "minutesDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutesDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "minutesDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 minutes, 5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutesDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "secondsDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "secondsDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "secondsDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "secondsDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "secondsDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes, 0 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "secondsDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "secondsDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "secondsDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "hours=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "hours=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "hours=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "hours=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "minutes=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutes=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "minutes=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5:03"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutes=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "minutes=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutes=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "minutes=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:05"},
    {"en", UDURFMT_STYLE_DIGITAL, "minutes=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 1 day:0
    {"en", UDURFMT_STYLE_LONG, "seconds=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 2 hours, 5 minutes:3
    {"en", UDURFMT_STYLE_LONG, "seconds=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 3"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 2 hours, 5 minutes:0
    {"en", UDURFMT_STYLE_LONG, "seconds=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes, 0"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "seconds=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"5"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "hours=2-digit", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 00:00:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=2-digit", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 00:00:00"},
    {"en", UDURFMT_STYLE_LONG, "hours=2-digit", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"02:05:03"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=2-digit", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"02:05:03"},
    {"en", UDURFMT_STYLE_LONG, "hours=2-digit", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"02:05:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=2-digit", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"02:05:00"},
    {"en", UDURFMT_STYLE_LONG, "hours=2-digit", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"00:00:05"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=2-digit", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"00:00:05"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 1 day:00
    {"en", UDURFMT_STYLE_LONG, "seconds=2-digit", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 00"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=2-digit", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 2 hours, 5 minutes:03
    {"en", UDURFMT_STYLE_LONG, "seconds=2-digit", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 03"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=2-digit", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 2 hours, 5 minutes:00
    {"en", UDURFMT_STYLE_LONG, "seconds=2-digit", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes, 00"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=2-digit", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "seconds=2-digit", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"05"},
    {"en", UDURFMT_STYLE_DIGITAL, "seconds=2-digit", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "hours=long minutes=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0 hours, 0:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=long minutes=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0 hours, 0:00"},
    {"en", UDURFMT_STYLE_LONG, "hours=long minutes=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5:03"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=long minutes=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5:03"},
    {"en", UDURFMT_STYLE_LONG, "hours=long minutes=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=long minutes=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5:00"},
    {"en", UDURFMT_STYLE_LONG, "hours=long minutes=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 hours, 0:05"},
    {"en", UDURFMT_STYLE_DIGITAL, "hours=long minutes=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 hours, 0:05"},
    {"en", UDURFMT_STYLE_LONG, "days=long hours=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "days=long hours=numeric", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "days=long hours=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0 days, 2:05:03"},
    {"en", UDURFMT_STYLE_DIGITAL, "days=long hours=numeric", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0 days, 2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "days=long hours=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0 days, 2:05:00"},
    {"en", UDURFMT_STYLE_DIGITAL, "days=long hours=numeric", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0 days, 2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "days=long hours=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 days, 0:00:05"},
    {"en", UDURFMT_STYLE_DIGITAL, "days=long hours=numeric", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 days, 0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "years=narrow days=long", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"0y, 1 day"},
    {"en", UDURFMT_STYLE_DIGITAL, "years=narrow days=long", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"0y, 1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "years=narrow days=long", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0y, 0 days, 2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "years=narrow days=long", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0y, 0 days, 2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "years=narrow days=long", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0y, 0 days, 2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "years=narrow days=long", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0y, 0 days, 2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "years=narrow days=long", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0y, 0 days, 5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "years=narrow days=long", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0y, 0 days, 0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=auto", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day"},
    // No separator after a non-numeric unit (FormatNumericSeconds step 2). V8: 1 day:00:00
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=auto", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 00:00"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=auto", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=auto", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=auto", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=auto", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "hoursDisplay=auto", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "hoursDisplay=auto", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"00:05"},
    {"en", UDURFMT_STYLE_LONG, "daysDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day"},
    {"en", UDURFMT_STYLE_DIGITAL, "daysDisplay=always", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"1 day, 0:00:00"},
    {"en", UDURFMT_STYLE_LONG, "daysDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0 days, 2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "daysDisplay=always", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0 days, 2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "daysDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0 days, 2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "daysDisplay=always", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0 days, 2:05:00"},
    {"en", UDURFMT_STYLE_LONG, "daysDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 days, 5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "daysDisplay=always", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 days, 0:00:05"},
    {"en", UDURFMT_STYLE_LONG, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"0 years, 1 day"},
    {"en", UDURFMT_STYLE_DIGITAL, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 1, 0, 0, 0, 0, 0, 0}, u"0 yrs, 1 day, 0:00"},
    {"en", UDURFMT_STYLE_LONG, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0 years, 2 hours, 5 minutes, 3 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"0 yrs, 2:05:03"},
    {"en", UDURFMT_STYLE_LONG, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0 years, 2 hours, 5 minutes"},
    {"en", UDURFMT_STYLE_DIGITAL, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 0, 2, 5, 0, 0, 0, 0}, u"0 yrs, 2:05"},
    {"en", UDURFMT_STYLE_LONG, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 years, 5 seconds"},
    {"en", UDURFMT_STYLE_DIGITAL, "yearsDisplay=always secondsDisplay=auto", {0, 0, 0, 0, 0, 0, 5, 0, 0, 0}, u"0 yrs, 0:00:05"},
};

const DurationCase kLocaleCases[] = {
    {"ar", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0633\u0627\u0639\u062A\u0627\u0646\u060C \u06485 \u062F\u0642\u0627\u0626\u0642\u060C \u06483 \u062B\u0648\u0627\u0646"},
    {"ar", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u0633 \u06485 \u062F \u06483 \u062B"},
    {"ar", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"ar", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u064A\u0648\u0645 \u06483 \u062B\u0648\u0627\u0646"},
    {"ar", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E-1 \u064A \u06483 \u062B"},
    {"ar", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u064A\u0648\u0645 \u06480:00:03"},
    {"ar-u-nu-latn", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0633\u0627\u0639\u062A\u0627\u0646\u060C \u06485 \u062F\u0642\u0627\u0626\u0642\u060C \u06483 \u062B\u0648\u0627\u0646"},
    {"ar-u-nu-latn", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u0633 \u06485 \u062F \u06483 \u062B"},
    {"ar-u-nu-latn", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"ar-u-nu-latn", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u064A\u0648\u0645 \u06483 \u062B\u0648\u0627\u0646"},
    {"ar-u-nu-latn", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E-1 \u064A \u06483 \u062B"},
    {"ar-u-nu-latn", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u064A\u0648\u0645 \u06480:00:03"},
    {"bn", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u09E8 \u0998\u09A3\u09CD\u099F\u09BE, \u09EB \u09AE\u09BF\u09A8\u09BF\u099F, \u09E9 \u09B8\u09C7\u0995\u09C7\u09A8\u09CD\u09A1"},
    {"bn", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u09E8 \u0998\u0983, \u09EB \u09AE\u09BF\u0983, \u09E9 \u09B8\u09C7\u0983"},
    {"bn", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u09E8:\u09E6\u09EB:\u09E6\u09E9"},
    {"bn", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u09E7 \u09A6\u09BF\u09A8, \u09E9 \u09B8\u09C7\u0995\u09C7\u09A8\u09CD\u09A1"},
    {"bn", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u09E7 \u09A6\u09BF\u09A8, \u09E9 \u09B8\u09C7\u0983"},
    {"bn", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u09E7 \u09A6\u09BF\u09A8, \u09E6:\u09E6\u09E6:\u09E6\u09E9"},
    {"da", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 timer, 5 minutter og 3 sekunder"},
    {"da", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 t, 5 m og 3 s"},
    {"da", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2.05.03"},
    {"da", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dag og 3 sekunder"},
    {"da", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 d og 3 s"},
    {"da", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dag og 0.00.03"},
    {"de", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 Stunden, 5 Minuten und 3 Sekunden"},
    {"de", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h, 5 Min. und 3 Sek."},
    {"de", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"de", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 Tag, 3 Sekunden"},
    {"de", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 T, 3 Sek."},
    {"de", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 Tg., 0:00:03"},
    {"en-u-nu-arab", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0662 hours, \u0665 minutes, \u0663 seconds"},
    {"en-u-nu-arab", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0662h \u0665m \u0663s"},
    {"en-u-nu-arab", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0662:\u0660\u0665:\u0660\u0663"},
    {"en-u-nu-arab", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u061C-\u0661 day, \u0663 seconds"},
    {"en-u-nu-arab", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u061C-\u0661d \u0663s"},
    {"en-u-nu-arab", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u061C-\u0661 day, \u0660:\u0660\u0660:\u0660\u0663"},
    {"es", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 horas, 5 minutos y 3 segundos"},
    {"es", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h 5min 3s"},
    {"es", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"es", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 d\u00EDa y 3 segundos"},
    {"es", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1d 3s"},
    {"es", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 d y 0:00:03"},
    {"fa", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u06F2 \u0633\u0627\u0639\u062A\u060C\u200F \u06F5 \u062F\u0642\u06CC\u0642\u0647\u060C \u0648 \u06F3 \u062B\u0627\u0646\u06CC\u0647"},
    {"fa", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u06F2h \u06F5m \u06F3s"},
    {"fa", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u06F2:\u06F0\u06F5:\u06F0\u06F3"},
    {"fa", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E\u2212\u06F1 \u0631\u0648\u0632 \u0648 \u06F3 \u062B\u0627\u0646\u06CC\u0647"},
    {"fa", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E\u2212\u06F1 \u0631\u0648\u0632 \u06F3s"},
    {"fa", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E\u2212\u06F1 \u0631\u0648\u0632\u060C\u200F \u06F0:\u06F0\u06F0:\u06F0\u06F3"},
    {"fi", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 tuntia, 5 minuuttia ja 3 sekuntia"},
    {"fi", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2t 5min 3s"},
    {"fi", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2.05.03"},
    {"fi", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u22121 p\u00E4iv\u00E4 ja 3 sekuntia"},
    {"fi", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u22121pv 3s"},
    {"fi", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u22121 pv, 0.00.03"},
    {"fr", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2\u00A0heures, 5 minutes et 3\u00A0secondes"},
    {"fr", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h 5min 3s"},
    {"fr", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"fr", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\u00A0jour et 3\u00A0secondes"},
    {"fr", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1j 3s"},
    {"fr", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\u202Fj et 0:00:03"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): \u05e9\u05e2\u05ea\u05d9\u05d9\u05dd, 5 \u05d3\u05e7\u05d5\u05ea \u05d5-3 \u05e9\u05e0\u05d9\u05d5\u05ea
    {"he", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u05E9\u05E2\u05EA\u05D9\u05D9\u05DD, 5 \u05D3\u05E7\u05D5\u05EA, 3 \u05E9\u05E0\u05D9\u05D5\u05EA"},
    {"he", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u05E9\u05E2\u05F3 5 \u05D3\u05E7\u05F3 3 \u05E9\u05E0\u05F3"},
    {"he", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"he", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E-1 \u05D9\u05D5\u05DD, 3 \u05E9\u05E0\u05D9\u05D5\u05EA"},
    {"he", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E-1 \u05D9\u05F3 3 \u05E9\u05E0\u05F3"},
    {"he", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u200E-1 \u05D9\u05D5\u05DD, 0:00:03"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): 2 \u0918\u0902\u091f\u0947, 5 \u092e\u093f\u0928\u091f, \u0914\u0930 3 \u0938\u0947\u0915\u0902\u0921
    {"hi", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u0918\u0902\u091F\u0947, 5 \u092E\u093F\u0928\u091F \u0914\u0930 3 \u0938\u0947\u0915\u0902\u0921"},
    {"hi", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u0918\u0902, 5 \u092E\u093F 3 \u0938\u0947"},
    {"hi", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"hi", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u0926\u093F\u0928 \u0914\u0930 3 \u0938\u0947\u0915\u0902\u0921"},
    {"hi", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u0926\u093F 3 \u0938\u0947"},
    {"hi", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u0926\u093F\u0928, 0:00:03"},
    {"it", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 ore, 5 minuti e 3 secondi"},
    {"it", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h 5min 3s"},
    {"it", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"it", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 giorno e 3 secondi"},
    {"it", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1g 3s"},
    {"it", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 giorno e 0:00:03"},
    {"ja", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u6642\u9593 5 \u5206 3 \u79D2"},
    {"ja", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h5m3s"},
    {"ja", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"ja", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u65E5 3 \u79D2"},
    {"ja", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1d3s"},
    {"ja", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u65E5 0:00:03"},
    {"ko", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2\uC2DC\uAC04 5\uBD84 3\uCD08"},
    {"ko", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2\uC2DC\uAC04 5\uBD84 3\uCD08"},
    {"ko", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"ko", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\uC77C 3\uCD08"},
    {"ko", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\uC77C 3\uCD08"},
    {"ko", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\uC77C 0:00:03"},
    {"mr", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0968 \u0924\u093E\u0938, \u096B \u092E\u093F\u0928\u093F\u091F\u0947, \u0969 \u0938\u0947\u0915\u0902\u0926"},
    {"mr", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0968\u0924\u093E \u096B\u092E\u093F \u0969\u0938\u0947"},
    {"mr", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0968:\u0966\u096B:\u0966\u0969"},
    {"mr", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u0967 \u0926\u093F\u0935\u0938, \u0969 \u0938\u0947\u0915\u0902\u0926"},
    {"mr", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u0967\u0926\u093F \u0969\u0938\u0947"},
    {"mr", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u0967 \u0926\u093F\u0935\u0938, \u0966:\u0966\u0966:\u0966\u0969"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): \u1042 \u1014\u102c\u101b\u102e- \u1045 \u1019\u102d\u1014\u1005\u103a\u1014\u103e\u1004\u1037\u103a \u1043 \u1005\u1000\u1039\u1000\u1014\u1037\u103a
    {"my", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u1042 \u1014\u102C\u101B\u102E\u104A \u1045 \u1019\u102D\u1014\u1005\u103A\u104A \u1043 \u1005\u1000\u1039\u1000\u1014\u1037\u103A"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): \u1042 \u1014\u102c\u101b\u102e \u1045 \u1019\u102d\u1014\u1005\u103a\u1014\u103e\u1004\u1037\u103a \u1043 s
    {"my", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u1042 \u1014\u102C\u101B\u102E\u104A \u1045 \u1019\u102D\u1014\u1005\u103A\u104A \u1043 s"},
    {"my", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u1042:\u1040\u1045:\u1040\u1043"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): -\u1041 \u101b\u1000\u103a\u1014\u103e\u1004\u1037\u103a \u1043 \u1005\u1000\u1039\u1000\u1014\u1037\u103a
    {"my", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u1041 \u101B\u1000\u103A\u104A \u1043 \u1005\u1000\u1039\u1000\u1014\u1037\u103A"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): -\u1041 \u101b\u1000\u103a\u1014\u103e\u1004\u1037\u103a \u1043 s
    {"my", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u1041 \u101B\u1000\u103A\u104A \u1043 s"},
    // CLDR 49 data. V8 in Node 24 (CLDR 48): -\u1041 \u101b\u1000\u103a\u1014\u103e\u1004\u1037\u103a \u1040:\u1040\u1040:\u1040\u1043
    {"my", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u1041 \u101B\u1000\u103A\u104A \u1040:\u1040\u1040:\u1040\u1043"},
    {"nl", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 uur, 5 minuten en 3 seconden"},
    {"nl", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 u, 5 m, 3 s"},
    {"nl", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"nl", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dag en 3 seconden"},
    {"nl", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 d, 3 s"},
    {"nl", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dag, 0:00:03"},
    {"pl", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 godziny, 5 minut i 3 sekundy"},
    {"pl", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 h, 5 min i 3 s"},
    {"pl", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"pl", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dzie\u0144 i 3 sekundy"},
    {"pl", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 d. i 3 s"},
    {"pl", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dzie\u0144 i 0:00:03"},
    {"pt", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 horas, 5 minutos e 3 segundos"},
    {"pt", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 h 5 min 3 s"},
    {"pt", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"pt", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dia e 3 segundos"},
    {"pt", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dia 3 s"},
    {"pt", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 dia e 0:00:03"},
    {"ru", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u0447\u0430\u0441\u0430 5 \u043C\u0438\u043D\u0443\u0442 3 \u0441\u0435\u043A\u0443\u043D\u0434\u044B"},
    {"ru", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 \u0447 5 \u043C\u0438\u043D 3 \u0441"},
    {"ru", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"ru", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u0434\u0435\u043D\u044C 3 \u0441\u0435\u043A\u0443\u043D\u0434\u044B"},
    {"ru", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u0434. 3 \u0441"},
    {"ru", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 \u0434\u043D. 0:00:03"},
    {"sv", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 timmar, 5 minuter, 3 sekunder"},
    {"sv", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2h 5m 3s"},
    {"sv", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"sv", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u22121 dygn, 3 sekunder"},
    {"sv", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u22121d 3s"},
    {"sv", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"\u22121 d, 0:00:03"},
    {"th-u-nu-thai", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0E52 \u0E0A\u0E31\u0E48\u0E27\u0E42\u0E21\u0E07 \u0E55 \u0E19\u0E32\u0E17\u0E35 \u0E41\u0E25\u0E30 \u0E53 \u0E27\u0E34\u0E19\u0E32\u0E17\u0E35"},
    {"th-u-nu-thai", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0E52\u0E0A\u0E21. \u0E55\u0E19\u0E32\u0E17\u0E35 \u0E53\u0E27\u0E34"},
    {"th-u-nu-thai", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"\u0E52:\u0E50\u0E55:\u0E50\u0E53"},
    {"th-u-nu-thai", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u0E51 \u0E27\u0E31\u0E19 \u0E41\u0E25\u0E30 \u0E53 \u0E27\u0E34\u0E19\u0E32\u0E17\u0E35"},
    {"th-u-nu-thai", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u0E51\u0E27\u0E31\u0E19 \u0E53\u0E27\u0E34"},
    {"th-u-nu-thai", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-\u0E51 \u0E27\u0E31\u0E19 \u0E50:\u0E50\u0E50:\u0E50\u0E53"},
    {"tr", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2 saat 5 dakika 3 saniye"},
    {"tr", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2s 5d 3sn"},
    {"tr", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"tr", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 g\u00FCn 3 saniye"},
    {"tr", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1g 3sn"},
    {"tr", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1 g\u00FCn 0:00:03"},
    {"zh", UDURFMT_STYLE_LONG, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2\u5C0F\u65F65\u5206\u949F3\u79D2\u949F"},
    {"zh", UDURFMT_STYLE_NARROW, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2\u5C0F\u65F65\u5206\u949F3\u79D2"},
    {"zh", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 2, 5, 3, 0, 0, 0}, u"2:05:03"},
    {"zh", UDURFMT_STYLE_LONG, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\u59293\u79D2\u949F"},
    {"zh", UDURFMT_STYLE_NARROW, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\u59293\u79D2"},
    {"zh", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, -1, 0, 0, -3, 0, 0, 0}, u"-1\u59290:00:03"},
};

// END GENERATED TABLES

}  // namespace

void DurationFormatterTest::TestStyles() {
    CHECK_CASES(kStyleCases);
}

void DurationFormatterTest::TestNegative() {
    CHECK_CASES(kNegativeCases);
}

void DurationFormatterTest::TestFractional() {
    CHECK_CASES(kFractionalCases);
    // The exact sum of the subsecond units carries into the seconds.
    static const DurationCase kCarryCases[] = {
        {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 0, 999, 1000, 0}, u"0:00:01"},
        {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, 1, 999, 999, 1000}, u"0:00:02"},
        {"en", UDURFMT_STYLE_NARROW, "milliseconds=numeric", {0, 0, 0, 0, 0, 0, 1, 999, 999, 1000}, u"2s"},
        {"en", UDURFMT_STYLE_DIGITAL, "fd=3", {0, 0, 0, 0, 0, 0, 0, 0, 999999, 1001}, u"0:00:01.000"},
        {"en", UDURFMT_STYLE_DIGITAL, "", {0, 0, 0, 0, 0, 0, -1, -999, -999, -1000}, u"-0:00:02"},
    };
    CHECK_CASES(kCarryCases);
}

void DurationFormatterTest::TestUnitOptions() {
    CHECK_CASES(kUnitOptionCases);
}

void DurationFormatterTest::TestLocales() {
    CHECK_CASES(kLocaleCases);
}

void DurationFormatterTest::TestInvalidOptions() {
    static const struct {
        UDurationFormatStyle style;
        const char* options;
    } cases[] = {
        // A text unit after a numeric one (ValidateDurationUnitStyle step 3).
        {UDURFMT_STYLE_LONG, "hours=numeric minutes=long"},
        {UDURFMT_STYLE_DIGITAL, "milliseconds=long"},
        {UDURFMT_STYLE_DIGITAL, "seconds=long milliseconds=numeric"},
        // A text unit after a fractional one (step 2).
        {UDURFMT_STYLE_LONG, "milliseconds=numeric microseconds=long"},
        // A fractional unit that must always be shown (step 1).
        {UDURFMT_STYLE_LONG, "milliseconds=numeric millisecondsDisplay=always"},
        // 2-digit is only for hours, minutes and seconds.
        {UDURFMT_STYLE_LONG, "days=2-digit"},
        {UDURFMT_STYLE_LONG, "milliseconds=2-digit"},
        {UDURFMT_STYLE_LONG, "fd=10"},
        {UDURFMT_STYLE_LONG, "fd=-2"},
    };
    for (int32_t i = 0; i < UPRV_LENGTHOF(cases); i++) {
        UErrorCode status = U_ZERO_ERROR;
        icu::LocalPointer<icu::DurationFormatter> fmt(icu::DurationFormatter::createInstance(
            icu::Locale::getEnglish(), parseOptions(cases[i].style, cases[i].options), status));
        assertEquals(icu::UnicodeString(u"case ") + Int64ToUnicodeString(i) + u": " + cases[i].options,
                     u_errorName(U_ILLEGAL_ARGUMENT_ERROR), u_errorName(status));
        assertTrue("no formatter on error", fmt.isNull());
    }
}

void DurationFormatterTest::TestInvalidDurations() {
    IcuTestErrorCode status(*this, "TestInvalidDurations");
    icu::LocalPointer<icu::DurationFormatter> fmt(icu::DurationFormatter::createInstance(
        icu::Locale::getEnglish(), icu::DurationFormatOptions(), status));
    if (status.errDataIfFailureAndReset("createInstance")) {
        return;
    }
    static const int64_t cases[][UDURFMT_UNIT_NANOSECONDS + 1] = {
        // Mixed signs.
        {0, 0, 0, 0, 1, -1, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, -1, },
        // |years|, |months| and |weeks| must be below 2^32.
        {4294967296LL, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, -4294967296LL, 0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 4294967296LL, 0, 0, 0, 0, 0, 0, 0},
        // The days to nanoseconds, in seconds, must be below 2^53.
        {0, 0, 0, 0, 0, 0, 9007199254740992LL, 0, 0, 0},
        {0, 0, 0, 104249991375LL, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0, 0, 9007199254740991LL, 1000, 0, 0},
        // No overflow on the extremes of int64_t.
        {0, 0, 0, 0, INT64_MAX, 0, 0, 0, 0, 0},
        {0, 0, 0, INT64_MIN, 0, 0, 0, 0, 0, 0},
    };
    // The second case is valid: a lone negative value.
    for (int32_t i = 0; i < UPRV_LENGTHOF(cases); i++) {
        icu::UnicodeString result;
        fmt->format(makeDuration(cases[i]), result, status);
        if (i == 1) {
            status.errIfFailureAndReset("case 1");
            assertEquals("case 1", u"-1 ns", result);
            continue;
        }
        assertEquals(icu::UnicodeString(u"case ") + Int64ToUnicodeString(i),
                     u_errorName(U_ILLEGAL_ARGUMENT_ERROR), u_errorName(status));
        status.reset();
    }
    // The limits themselves are valid.
    icu::UnicodeString result;
    fmt->format(icu::Duration().set(UDURFMT_UNIT_YEARS, 4294967295LL)
                    .set(UDURFMT_UNIT_SECONDS, 9007199254740991LL), result, status);
    status.errIfFailureAndReset("limits");
    // INT64_MIN nanoseconds is only about 9.2e9 seconds: valid.
    result.remove();
    fmt->format(icu::Duration().set(UDURFMT_UNIT_NANOSECONDS, INT64_MIN), result, status);
    status.errIfFailureAndReset("INT64_MIN nanoseconds");
    assertEquals("INT64_MIN nanoseconds", u"-9,223,372,036,854,775,808 ns", result);
}

void DurationFormatterTest::TestValueObjects() {
    Duration a;
    a.set(UDURFMT_UNIT_HOURS, 2).set(UDURFMT_UNIT_NANOSECONDS, -1);
    Duration b(a);
    assertTrue("copied Duration is equal", a == b);
    assertFalse("copied Duration is not unequal", a != b);
    b.set(UDURFMT_UNIT_NANOSECONDS, 0);
    assertTrue("changed Duration is unequal", a != b);
    assertEquals("copy is independent", static_cast<int64_t>(-1), a.get(UDURFMT_UNIT_NANOSECONDS));
    b = a;
    assertTrue("assigned Duration is equal", a == b);
    assertTrue("empty Durations are equal", Duration() == Duration());

    DurationFormatOptions o;
    o.setStyle(UDURFMT_STYLE_DIGITAL).setFractionalDigits(3);
    DurationFormatOptions p(o);
    assertTrue("copied options are equal", o == p);
    assertFalse("copied options are not unequal", o != p);
    p.setUnitStyle(UDURFMT_UNIT_SECONDS, UDURFMT_UNIT_STYLE_NUMERIC);
    assertTrue("unit style makes options unequal", o != p);
    p = o;
    assertTrue("assigned options are equal", o == p);
    p.setUnitDisplay(UDURFMT_UNIT_HOURS, UDURFMT_DISPLAY_ALWAYS);
    assertTrue("unit display makes options unequal", o != p);
    p = o;
    p.setFractionalDigits(2);
    assertTrue("fractional digits make options unequal", o != p);
    p = o;
    p.setStyle(UDURFMT_STYLE_LONG);
    assertTrue("style makes options unequal", o != p);
    assertTrue("default options are equal", DurationFormatOptions() == DurationFormatOptions());
}

void DurationFormatterTest::TestFormattedValue() {
    IcuTestErrorCode status(*this, "TestFormattedValue");
    {
        icu::LocalPointer<icu::DurationFormatter> fmt(icu::DurationFormatter::createInstance(
            icu::Locale::getEnglish(), icu::DurationFormatOptions().setStyle(UDURFMT_STYLE_LONG), status));
        if (status.errDataIfFailureAndReset("createInstance long")) {
            return;
        }
        icu::FormattedDuration result = fmt->formatToValue(
            icu::Duration().set(UDURFMT_UNIT_HOURS, 2).set(UDURFMT_UNIT_MINUTES, 5), status);
        static const UFieldPositionWithCategory expected[] = {
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_HOURS, 0, 7},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 0, 1},
            {UFIELD_CATEGORY_NUMBER, UNUM_MEASURE_UNIT_FIELD, 2, 7},
            {UFIELD_CATEGORY_LIST, ULISTFMT_LITERAL_FIELD, 7, 9},
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_MINUTES, 9, 18},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 9, 10},
            {UFIELD_CATEGORY_NUMBER, UNUM_MEASURE_UNIT_FIELD, 11, 18},
        };
        checkMixedFormattedValue(u"long", result, u"2 hours, 5 minutes", expected,
                                 UPRV_LENGTHOF(expected));
    }
    {
        icu::LocalPointer<icu::DurationFormatter> fmt(icu::DurationFormatter::createInstance(
            icu::Locale::getEnglish(), icu::DurationFormatOptions().setStyle(UDURFMT_STYLE_DIGITAL), status));
        if (status.errDataIfFailureAndReset("createInstance digital")) {
            return;
        }
        icu::FormattedDuration result = fmt->formatToValue(
            icu::Duration().set(UDURFMT_UNIT_HOURS, -2).set(UDURFMT_UNIT_MINUTES, -5)
                .set(UDURFMT_UNIT_MILLISECONDS, -30), status);
        static const UFieldPositionWithCategory expected[] = {
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_HOURS, 0, 2},
            {UFIELD_CATEGORY_NUMBER, UNUM_SIGN_FIELD, 0, 1},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 1, 2},
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_MINUTES, 3, 5},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 3, 5},
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_SECONDS, 6, 11},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 6, 8},
            {UFIELD_CATEGORY_NUMBER, UNUM_DECIMAL_SEPARATOR_FIELD, 8, 9},
            {UFIELD_CATEGORY_NUMBER, UNUM_FRACTION_FIELD, 9, 11},
        };
        checkMixedFormattedValue(u"digital", result, u"-2:05:00.03", expected,
                                 UPRV_LENGTHOF(expected));
    }
}

#endif /* #if !UCONFIG_NO_FORMATTING */
