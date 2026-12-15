// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

/* C API TEST for UDurationFormatter */

#include "unicode/utypes.h"

#if !UCONFIG_NO_FORMATTING

#include "unicode/udurationformatter.h"
#include "unicode/ulistformatter.h"
#include "unicode/unum.h"
#include "unicode/ustring.h"
#include "cformtst.h"
#include "cintltst.h"
#include "cmemory.h"

static void TestUDurFmtFormat(void);
static void TestUDurFmtPreflight(void);
static void TestUDurFmtToValue(void);
static void TestUDurFmtInvalid(void);
static void TestUDurFmtArguments(void);

void addUDurFmtTest(TestNode** root);

#define TESTCASE(x) addTest(root, &x, "tsformat/udurfmttest/" #x)

void addUDurFmtTest(TestNode** root)
{
    TESTCASE(TestUDurFmtFormat);
    TESTCASE(TestUDurFmtPreflight);
    TESTCASE(TestUDurFmtToValue);
    TESTCASE(TestUDurFmtInvalid);
    TESTCASE(TestUDurFmtArguments);
}

/* 2 hours, 5 minutes and 3 seconds */
static const int64_t fieldsHMS[] = {0, 0, 0, 0, 2, 5, 3};

typedef struct {
    UDurationFormatStyle style;
    const char* expected;
} StyleCase;

static void TestUDurFmtFormat(void) {
    static const StyleCase cases[] = {
        {UDURFMT_STYLE_LONG, "2 hours, 5 minutes, 3 seconds"},
        {UDURFMT_STYLE_SHORT, "2 hr, 5 min, 3 sec"},
        {UDURFMT_STYLE_NARROW, "2h 5m 3s"},
        {UDURFMT_STYLE_DIGITAL, "2:05:03"},
    };
    for (int32_t i = 0; i < UPRV_LENGTHOF(cases); i++) {
        UErrorCode status = U_ZERO_ERROR;
        UDurationFormatter* fmt = udurfmt_open("en", cases[i].style, &status);
        UChar result[64];
        UChar expected[64];
        int32_t length = udurfmt_format(fmt, fieldsHMS, UPRV_LENGTHOF(fieldsHMS),
                                        result, UPRV_LENGTHOF(result), &status);
        if (U_FAILURE(status)) {
            log_data_err("udurfmt style %d: %s (Are you missing data?)\n", cases[i].style, u_errorName(status));
        } else {
            u_unescape(cases[i].expected, expected, UPRV_LENGTHOF(expected));
            if (length != u_strlen(expected) || u_strcmp(result, expected) != 0) {
                log_err("udurfmt style %d: got \"%s\", expected \"%s\"\n",
                        cases[i].style, aescstrdup(result, length), cases[i].expected);
            }
        }
        udurfmt_close(fmt);
    }
}

static void TestUDurFmtPreflight(void) {
    UErrorCode status = U_ZERO_ERROR;
    UDurationFormatter* fmt = udurfmt_open("en", UDURFMT_STYLE_LONG, &status);
    if (U_FAILURE(status)) {
        log_data_err("udurfmt_open: %s (Are you missing data?)\n", u_errorName(status));
        return;
    }
    int32_t length = udurfmt_format(fmt, fieldsHMS, UPRV_LENGTHOF(fieldsHMS), NULL, 0, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR || length != 29) {
        log_err("udurfmt_format preflight: got %d and %s, expected 29 and U_BUFFER_OVERFLOW_ERROR\n",
                length, u_errorName(status));
    }
    /* Fields past fieldCount are 0. */
    status = U_ZERO_ERROR;
    UChar result[64];
    length = udurfmt_format(fmt, fieldsHMS, 5, result, UPRV_LENGTHOF(result), &status);
    if (U_FAILURE(status) || length != 7) {
        log_err("udurfmt_format with 5 fields: got %d and %s, expected \"2 hours\"\n",
                length, u_errorName(status));
    }
    udurfmt_close(fmt);
}

static void TestUDurFmtToValue(void) {
    UErrorCode status = U_ZERO_ERROR;
    UDurationFormatter* fmt = udurfmt_open("en", UDURFMT_STYLE_LONG, &status);
    UFormattedDuration* result = udurfmt_openResult(&status);
    static const int64_t fields[] = {0, 0, 0, 0, 2, 5};
    udurfmt_formatToResult(fmt, fields, UPRV_LENGTHOF(fields), result, &status);
    if (U_FAILURE(status)) {
        log_data_err("udurfmt_formatToResult: %s (Are you missing data?)\n", u_errorName(status));
    } else {
        static const UFieldPositionWithCategory expectedFieldPositions[] = {
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_HOURS, 0, 7},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 0, 1},
            {UFIELD_CATEGORY_NUMBER, UNUM_MEASURE_UNIT_FIELD, 2, 7},
            {UFIELD_CATEGORY_LIST, ULISTFMT_LITERAL_FIELD, 7, 9},
            {UFIELD_CATEGORY_DURATION_SPAN, UDURFMT_UNIT_MINUTES, 9, 18},
            {UFIELD_CATEGORY_NUMBER, UNUM_INTEGER_FIELD, 9, 10},
            {UFIELD_CATEGORY_NUMBER, UNUM_MEASURE_UNIT_FIELD, 11, 18},
        };
        checkMixedFormattedValue(
            "TestUDurFmtToValue",
            udurfmt_resultAsValue(result, &status),
            u"2 hours, 5 minutes",
            expectedFieldPositions,
            UPRV_LENGTHOF(expectedFieldPositions));
    }
    udurfmt_closeResult(result);
    udurfmt_close(fmt);
}

static void TestUDurFmtInvalid(void) {
    /* A long style after a numeric one is a RangeError in ECMA-402. */
    UErrorCode status = U_ZERO_ERROR;
    UDurationFormatUnitStyle styles[] = {
        UDURFMT_UNIT_STYLE_UNDEFINED, UDURFMT_UNIT_STYLE_UNDEFINED, UDURFMT_UNIT_STYLE_UNDEFINED,
        UDURFMT_UNIT_STYLE_UNDEFINED, UDURFMT_UNIT_STYLE_NUMERIC, UDURFMT_UNIT_STYLE_LONG,
    };
    UDurationFormatter* fmt = udurfmt_openWithOptions(
        "en", UDURFMT_STYLE_SHORT, styles, NULL, UPRV_LENGTHOF(styles), -1, &status);
    if (status != U_ILLEGAL_ARGUMENT_ERROR || fmt != NULL) {
        log_err("udurfmt_openWithOptions numeric then long: got %s\n", u_errorName(status));
    }
    udurfmt_close(fmt);

    /* Mixed signs and too many fields. */
    status = U_ZERO_ERROR;
    fmt = udurfmt_open("en", UDURFMT_STYLE_SHORT, &status);
    if (U_FAILURE(status)) {
        log_data_err("udurfmt_open: %s (Are you missing data?)\n", u_errorName(status));
        return;
    }
    static const int64_t mixed[] = {0, 0, 0, 0, 1, -1};
    UChar result[64];
    udurfmt_format(fmt, mixed, UPRV_LENGTHOF(mixed), result, UPRV_LENGTHOF(result), &status);
    if (status != U_ILLEGAL_ARGUMENT_ERROR) {
        log_err("udurfmt_format with mixed signs: got %s\n", u_errorName(status));
    }
    status = U_ZERO_ERROR;
    static const int64_t eleven[11] = {0};
    udurfmt_format(fmt, eleven, UPRV_LENGTHOF(eleven), result, UPRV_LENGTHOF(result), &status);
    if (status != U_ILLEGAL_ARGUMENT_ERROR) {
        log_err("udurfmt_format with 11 fields: got %s\n", u_errorName(status));
    }
    udurfmt_close(fmt);
}

static void TestUDurFmtArguments(void) {
    /* Per-unit display: hours always shown. */
    UErrorCode status = U_ZERO_ERROR;
    UDurationFormatDisplay displays[] = {
        UDURFMT_DISPLAY_UNDEFINED, UDURFMT_DISPLAY_UNDEFINED, UDURFMT_DISPLAY_UNDEFINED,
        UDURFMT_DISPLAY_UNDEFINED, UDURFMT_DISPLAY_ALWAYS,
    };
    UDurationFormatter* fmt = udurfmt_openWithOptions(
        "en", UDURFMT_STYLE_SHORT, NULL, displays, UPRV_LENGTHOF(displays), -1, &status);
    if (U_FAILURE(status)) {
        log_data_err("udurfmt_openWithOptions: %s (Are you missing data?)\n", u_errorName(status));
        return;
    }
    static const int64_t oneMinute[] = {0, 0, 0, 0, 0, 1};
    UChar result[64];
    int32_t length = udurfmt_format(fmt, oneMinute, UPRV_LENGTHOF(oneMinute), result,
                                    UPRV_LENGTHOF(result), &status);
    assertSuccess("udurfmt_format with hoursDisplay", &status);
    assertUEquals("udurfmt_format with hoursDisplay", u"0 hr, 1 min", result);
    assertIntEquals("length with hoursDisplay", 11, length);

    /* An incoming failure is kept and nothing is done. */
    status = U_PARSE_ERROR;
    length = udurfmt_format(fmt, oneMinute, UPRV_LENGTHOF(oneMinute), result, UPRV_LENGTHOF(result), &status);
    assertIntEquals("udurfmt_format after failure", -1, length);
    assertIntEquals("status kept by udurfmt_format", U_PARSE_ERROR, status);

    /* No buffer but a nonzero capacity. */
    status = U_ZERO_ERROR;
    length = udurfmt_format(fmt, oneMinute, UPRV_LENGTHOF(oneMinute), NULL, 5, &status);
    assertIntEquals("udurfmt_format(NULL, 5)", -1, length);
    assertIntEquals("udurfmt_format(NULL, 5) status", U_ILLEGAL_ARGUMENT_ERROR, status);

    /* formatToResult without a result object, and with too many fields. */
    status = U_ZERO_ERROR;
    udurfmt_formatToResult(fmt, oneMinute, UPRV_LENGTHOF(oneMinute), NULL, &status);
    assertIntEquals("udurfmt_formatToResult(NULL)", U_ILLEGAL_ARGUMENT_ERROR, status);
    status = U_ZERO_ERROR;
    UFormattedDuration* fd = udurfmt_openResult(&status);
    assertSuccess("udurfmt_openResult", &status);
    static const int64_t eleven[11] = {0};
    udurfmt_formatToResult(fmt, eleven, UPRV_LENGTHOF(eleven), fd, &status);
    assertIntEquals("udurfmt_formatToResult with 11 fields", U_ILLEGAL_ARGUMENT_ERROR, status);
    udurfmt_closeResult(fd);
    udurfmt_close(fmt);

    /* udurfmt_openWithOptions: incoming failure and unit counts out of range. */
    status = U_PARSE_ERROR;
    fmt = udurfmt_openWithOptions("en", UDURFMT_STYLE_SHORT, NULL, NULL, 0, -1, &status);
    if (fmt != NULL || status != U_PARSE_ERROR) {
        log_err("udurfmt_openWithOptions after failure: got %s\n", u_errorName(status));
    }
    udurfmt_close(fmt);
    static const int32_t badCounts[] = {-1, 11};
    for (int32_t i = 0; i < UPRV_LENGTHOF(badCounts); i++) {
        status = U_ZERO_ERROR;
        fmt = udurfmt_openWithOptions("en", UDURFMT_STYLE_SHORT, NULL, NULL, badCounts[i], -1, &status);
        if (fmt != NULL || status != U_ILLEGAL_ARGUMENT_ERROR) {
            log_err("udurfmt_openWithOptions with %d units: got %s\n", badCounts[i], u_errorName(status));
        }
        udurfmt_close(fmt);
    }
}

#endif /* #if !UCONFIG_NO_FORMATTING */
