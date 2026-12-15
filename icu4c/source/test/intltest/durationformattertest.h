// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

#ifndef __DURATIONFORMATTERTEST_H__
#define __DURATIONFORMATTERTEST_H__

#include "unicode/utypes.h"

#if !UCONFIG_NO_FORMATTING

#include "unicode/durationformatter.h"
#include "intltest.h"
#include "itformat.h"

class DurationFormatterTest : public IntlTestWithFieldPosition {
  public:
    void runIndexedTest(int32_t index, UBool exec, const char*& name, char* par = nullptr) override;

    void TestStyles();
    void TestNegative();
    void TestFractional();
    void TestUnitOptions();
    void TestLocales();
    void TestInvalidOptions();
    void TestInvalidDurations();
    void TestFormattedValue();
    void TestValueObjects();

  private:
    void check(const char* table, int32_t index, const char* locale,
               const icu::DurationFormatOptions& options, const icu::Duration& duration,
               const char16_t* expected);
};

#endif /* #if !UCONFIG_NO_FORMATTING */

#endif
