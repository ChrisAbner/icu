// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

#include "unicode/utypes.h"

#if !UCONFIG_NO_FORMATTING

#include "unicode/appendable.h"
#include "unicode/durationformatter.h"
#include "unicode/listformatter.h"
#include "unicode/measunit.h"
#include "unicode/numberformatter.h"
#include "unicode/numsys.h"
#include "unicode/ures.h"
#include "cmemory.h"
#include "formatted_string_builder.h"
#include "formattedval_impl.h"
#include "number_decimalquantity.h"
#include "number_utypes.h"
#include "uassert.h"
#include "uresimp.h"

// The algorithm follows ECMA-402, "DurationFormat Objects":
// https://tc39.es/ecma402/#durationformat-objects
// The names of the ECMA-402 operations are given in the comments.

U_NAMESPACE_BEGIN

using number::IntegerWidth;
using number::LocalizedNumberFormatter;
using number::NumberFormatter;
using number::Precision;
using number::impl::UFormattedNumberData;

namespace {

constexpr int32_t kUnitCount = UDURFMT_UNIT_NANOSECONDS + 1;

/** The resolved style of a field: UDurationFormatUnitStyle plus "fractional". */
enum ResolvedStyle {
    STYLE_LONG,
    STYLE_SHORT,
    STYLE_NARROW,
    STYLE_NUMERIC,
    STYLE_TWO_DIGIT,
    STYLE_FRACTIONAL,
    STYLE_NONE  // prevStyle before the first field that sets it
};

bool isNumericStyle(ResolvedStyle style) {
    return style == STYLE_NUMERIC || style == STYLE_TWO_DIGIT;
}

bool isUnit(UDurationFormatUnit unit) {
    return unit >= UDURFMT_UNIT_YEARS && unit <= UDURFMT_UNIT_NANOSECONDS;
}

// IsFractionalSecondUnitName
bool isFractionalSecondUnit(int32_t unit) {
    return unit >= UDURFMT_UNIT_MILLISECONDS;
}

MeasureUnit measureUnitFor(int32_t unit) {
    switch (unit) {
        case UDURFMT_UNIT_YEARS: return MeasureUnit::getYear();
        case UDURFMT_UNIT_MONTHS: return MeasureUnit::getMonth();
        case UDURFMT_UNIT_WEEKS: return MeasureUnit::getWeek();
        case UDURFMT_UNIT_DAYS: return MeasureUnit::getDay();
        case UDURFMT_UNIT_HOURS: return MeasureUnit::getHour();
        case UDURFMT_UNIT_MINUTES: return MeasureUnit::getMinute();
        case UDURFMT_UNIT_SECONDS: return MeasureUnit::getSecond();
        case UDURFMT_UNIT_MILLISECONDS: return MeasureUnit::getMillisecond();
        case UDURFMT_UNIT_MICROSECONDS: return MeasureUnit::getMicrosecond();
        default: return MeasureUnit::getNanosecond();
    }
}

/** Absolute value of an int64_t, without overflow for INT64_MIN. */
uint64_t magnitude(int64_t value) {
    return value < 0 ? static_cast<uint64_t>(-(value + 1)) + 1 : static_cast<uint64_t>(value);
}

constexpr uint64_t kPowersOfTen[] = {1, 10, 100, 1000, 10000, 100000, 1000000,
                                     10000000, 100000000, 1000000000};

/** a * b + c, or false on uint64_t overflow. */
bool mulAdd(uint64_t a, uint64_t b, uint64_t c, uint64_t& result) {
    if (b != 0 && a > (UINT64_MAX - c) / b) {
        return false;
    }
    result = a * b + c;
    return true;
}

/**
 * An exact non-negative decimal with up to 9 fraction digits: the magnitude
 * of a field plus the fractional fields that follow it. ECMA-402 computes
 * these with mathematical values (ComputeFractionalDigits), which a double
 * cannot hold.
 */
struct ExactDecimal {
    uint64_t integer = 0;
    uint32_t nanos = 0;  // fraction, in units of 10^-9

    /** Adds magnitude * 10^-exponent, for an exponent of 3, 6 or 9. */
    void addScaled(uint64_t value, int32_t exponent) {
        U_ASSERT(exponent == 3 || exponent == 6 || exponent == 9);
        integer += value / kPowersOfTen[exponent];
        nanos += static_cast<uint32_t>((value % kPowersOfTen[exponent]) * kPowersOfTen[9 - exponent]);
        if (nanos >= kPowersOfTen[9]) {
            nanos -= static_cast<uint32_t>(kPowersOfTen[9]);
            integer++;
        }
    }

    bool isZero() const { return integer == 0 && nanos == 0; }

    /** Writes the decimal, with a minus sign if negative, as in "-12.5". */
    void toString(bool negative, char (&buffer)[32]) const {
        char digits[20];
        int32_t length = 0;
        uint64_t rest = integer;
        do {
            digits[length++] = static_cast<char>('0' + rest % 10);
            rest /= 10;
        } while (rest != 0);
        int32_t i = 0;
        if (negative) {
            buffer[i++] = '-';
        }
        while (length > 0) {
            buffer[i++] = digits[--length];
        }
        if (nanos != 0) {
            buffer[i++] = '.';
            uint32_t fraction = nanos;
            for (int32_t digit = 8; digit >= 0; digit--) {
                buffer[i + digit] = static_cast<char>('0' + fraction % 10);
                fraction /= 10;
            }
            i += 9;
        }
        buffer[i] = 0;
    }
};

/** The parts of one element of the list: its text and the span of each field in it. */
struct Element {
    struct Span {
        int32_t unit;
        int32_t start;
        int32_t length;
    };
    FormattedStringBuilder string;
    Span spans[3];  // at most hours, minutes and seconds
    int32_t spanCount = 0;
};

/** The time separator of the locale and its numbering system, as DateFormatSymbols reads it. */
UnicodeString getTimeSeparator(const Locale& locale) {
    UErrorCode nsStatus = U_ZERO_ERROR;
    LocalPointer<NumberingSystem> ns(NumberingSystem::createInstance(locale, nsStatus), nsStatus);
    UErrorCode bundleStatus = U_ZERO_ERROR;
    LocalUResourceBundlePointer bundle(ures_open(nullptr, locale.getName(), &bundleStatus));
    LocalUResourceBundlePointer elements(
        ures_getByKeyWithFallback(bundle.getAlias(), "NumberElements", nullptr, &bundleStatus));
    // Fall back to the Latin digits when the numbering system has no symbols.
    const char* names[] = {U_SUCCESS(nsStatus) ? ns->getName() : "latn", "latn"};
    for (const char* name : names) {
        UErrorCode localStatus = bundleStatus;
        LocalUResourceBundlePointer nsData(
            ures_getByKeyWithFallback(elements.getAlias(), name, nullptr, &localStatus));
        LocalUResourceBundlePointer symbols(
            ures_getByKeyWithFallback(nsData.getAlias(), "symbols", nullptr, &localStatus));
        UnicodeString separator = ures_getUnicodeStringByKey(symbols.getAlias(), "timeSeparator", &localStatus);
        if (U_SUCCESS(localStatus) && !separator.isEmpty()) {
            return separator;
        }
    }
    return UnicodeString(u':');
}

}  // namespace

// ---------------------------------------------------------------------------
// Duration

Duration::Duration() {
    uprv_memset(fFields, 0, sizeof(fFields));
}

Duration& Duration::set(UDurationFormatUnit unit, int64_t value) {
    if (isUnit(unit)) {
        fFields[unit] = value;
    }
    return *this;
}

int64_t Duration::get(UDurationFormatUnit unit) const {
    return isUnit(unit) ? fFields[unit] : 0;
}

bool Duration::operator==(const Duration& other) const {
    for (int32_t unit = 0; unit < kUnitCount; unit++) {
        if (fFields[unit] != other.fFields[unit]) {
            return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// DurationFormatOptions

DurationFormatOptions::DurationFormatOptions()
        : fStyle(UDURFMT_STYLE_SHORT), fFractionalDigits(-1) {
    for (int32_t unit = 0; unit < kUnitCount; unit++) {
        fUnitStyles[unit] = UDURFMT_UNIT_STYLE_UNDEFINED;
        fUnitDisplays[unit] = UDURFMT_DISPLAY_UNDEFINED;
    }
}

bool DurationFormatOptions::operator==(const DurationFormatOptions& other) const {
    if (fStyle != other.fStyle || fFractionalDigits != other.fFractionalDigits) {
        return false;
    }
    for (int32_t unit = 0; unit < kUnitCount; unit++) {
        if (fUnitStyles[unit] != other.fUnitStyles[unit] ||
                fUnitDisplays[unit] != other.fUnitDisplays[unit]) {
            return false;
        }
    }
    return true;
}

DurationFormatOptions& DurationFormatOptions::setStyle(UDurationFormatStyle style) {
    fStyle = style;
    return *this;
}

DurationFormatOptions& DurationFormatOptions::setUnitStyle(UDurationFormatUnit unit,
                                                           UDurationFormatUnitStyle style) {
    if (isUnit(unit)) {
        fUnitStyles[unit] = style;
    }
    return *this;
}

DurationFormatOptions& DurationFormatOptions::setUnitDisplay(UDurationFormatUnit unit,
                                                             UDurationFormatDisplay display) {
    if (isUnit(unit)) {
        fUnitDisplays[unit] = display;
    }
    return *this;
}

DurationFormatOptions& DurationFormatOptions::setFractionalDigits(int32_t digits) {
    fFractionalDigits = digits;
    return *this;
}

UDurationFormatUnitStyle DurationFormatOptions::getUnitStyle(UDurationFormatUnit unit) const {
    return isUnit(unit) ? fUnitStyles[unit] : UDURFMT_UNIT_STYLE_UNDEFINED;
}

UDurationFormatDisplay DurationFormatOptions::getUnitDisplay(UDurationFormatUnit unit) const {
    return isUnit(unit) ? fUnitDisplays[unit] : UDURFMT_DISPLAY_UNDEFINED;
}

// ---------------------------------------------------------------------------
// FormattedDuration

class FormattedDurationData : public FormattedValueStringBuilderImpl {
  public:
    FormattedDurationData() : FormattedValueStringBuilderImpl(kUndefinedField) {}
    virtual ~FormattedDurationData();
};

FormattedDurationData::~FormattedDurationData() = default;

UPRV_FORMATTED_VALUE_SUBCLASS_AUTO_IMPL(FormattedDuration)

// ---------------------------------------------------------------------------
// DurationFormatterImpl

class DurationFormatterImpl : public UMemory {
  public:
    DurationFormatterImpl(const Locale& locale, const DurationFormatOptions& options, UErrorCode& status);
    void format(const Duration& duration, FormattedDurationData& result, UErrorCode& status) const;

  private:
    ResolvedStyle fStyles[kUnitCount];
    UDurationFormatDisplay fDisplays[kUnitCount];
    int32_t fFractionalDigits;
    // For each field: [0] shows the sign, [1] never does (signDisplay "never").
    LocalizedNumberFormatter fFormatters[kUnitCount][2];
    UnicodeString fSeparator;
    LocalPointer<ListFormatter> fList;

    bool resolveOptions(const DurationFormatOptions& options);
    bool nextUnitFractional(int32_t unit) const;
    ExactDecimal valueWithFractions(const int64_t (&fields)[kUnitCount], int32_t unit) const;
    void appendNumber(Element& element, int32_t unit, bool signShown, bool negative,
                      const ExactDecimal& value, UErrorCode& status) const;
    void formatNumericUnits(const int64_t (&fields)[kUnitCount], int32_t firstNumericUnit,
                            bool signDisplayed, bool negative, Element& element,
                            UErrorCode& status) const;
};

// The constructor of Intl.DurationFormat, with GetDurationUnitOptions and
// ValidateDurationUnitStyle for each field. Returns false for a RangeError.
bool DurationFormatterImpl::resolveOptions(const DurationFormatOptions& options) {
    const UDurationFormatStyle baseStyle = options.getStyle();
    if (baseStyle < UDURFMT_STYLE_LONG || baseStyle > UDURFMT_STYLE_DIGITAL) {
        return false;
    }
    fFractionalDigits = options.getFractionalDigits();
    if (fFractionalDigits < -1 || fFractionalDigits > 9) {
        return false;
    }
    // CLDR has no data for [[TwoDigitHours]], and V8, SpiderMonkey and
    // JavaScriptCore use false: "1:05:03", not "01:05:03".
    const bool twoDigitHours = false;
    ResolvedStyle prevStyle = STYLE_NONE;
    for (int32_t unit = 0; unit < kUnitCount; unit++) {
        const auto unitEnum = static_cast<UDurationFormatUnit>(unit);
        const UDurationFormatUnitStyle requested = options.getUnitStyle(unitEnum);
        // The Styles column of the table: long, short and narrow for every
        // field, numeric from the hours on, 2-digit only for hours to seconds.
        if (requested < UDURFMT_UNIT_STYLE_UNDEFINED || requested > UDURFMT_UNIT_STYLE_TWO_DIGIT ||
                (requested == UDURFMT_UNIT_STYLE_NUMERIC && unit < UDURFMT_UNIT_HOURS) ||
                (requested == UDURFMT_UNIT_STYLE_TWO_DIGIT &&
                    (unit < UDURFMT_UNIT_HOURS || unit > UDURFMT_UNIT_SECONDS))) {
            return false;
        }
        ResolvedStyle style;
        UDurationFormatDisplay displayDefault = UDURFMT_DISPLAY_ALWAYS;
        if (requested == UDURFMT_UNIT_STYLE_UNDEFINED) {
            if (baseStyle == UDURFMT_STYLE_DIGITAL) {
                style = unit < UDURFMT_UNIT_HOURS ? STYLE_SHORT : STYLE_NUMERIC;
                if (unit < UDURFMT_UNIT_HOURS || unit > UDURFMT_UNIT_SECONDS) {
                    displayDefault = UDURFMT_DISPLAY_AUTO;
                }
            } else if (prevStyle == STYLE_FRACTIONAL || isNumericStyle(prevStyle)) {
                style = STYLE_NUMERIC;
                if (unit != UDURFMT_UNIT_MINUTES && unit != UDURFMT_UNIT_SECONDS) {
                    displayDefault = UDURFMT_DISPLAY_AUTO;
                }
            } else {
                style = static_cast<ResolvedStyle>(baseStyle);  // long, short or narrow
                displayDefault = UDURFMT_DISPLAY_AUTO;
            }
        } else {
            style = static_cast<ResolvedStyle>(requested);
        }
        if (style == STYLE_NUMERIC && isFractionalSecondUnit(unit)) {
            style = STYLE_FRACTIONAL;
            displayDefault = UDURFMT_DISPLAY_AUTO;
        }
        UDurationFormatDisplay display = options.getUnitDisplay(unitEnum);
        if (display == UDURFMT_DISPLAY_UNDEFINED) {
            display = displayDefault;
        } else if (display != UDURFMT_DISPLAY_AUTO && display != UDURFMT_DISPLAY_ALWAYS) {
            return false;
        }
        // ValidateDurationUnitStyle
        if (display == UDURFMT_DISPLAY_ALWAYS && style == STYLE_FRACTIONAL) {
            return false;
        }
        if (prevStyle == STYLE_FRACTIONAL && style != STYLE_FRACTIONAL) {
            return false;
        }
        if (isNumericStyle(prevStyle) && style != STYLE_FRACTIONAL && !isNumericStyle(style)) {
            return false;
        }
        if (unit == UDURFMT_UNIT_HOURS && twoDigitHours) {
            style = STYLE_TWO_DIGIT;
        }
        if ((unit == UDURFMT_UNIT_MINUTES || unit == UDURFMT_UNIT_SECONDS) && isNumericStyle(prevStyle)) {
            style = STYLE_TWO_DIGIT;
        }
        fStyles[unit] = style;
        fDisplays[unit] = display;
        if (unit >= UDURFMT_UNIT_HOURS && unit <= UDURFMT_UNIT_MICROSECONDS) {
            prevStyle = style;
        }
    }
    return true;
}

DurationFormatterImpl::DurationFormatterImpl(const Locale& locale,
                                             const DurationFormatOptions& options,
                                             UErrorCode& status)
        : fFractionalDigits(-1) {
    if (U_FAILURE(status)) {
        return;
    }
    if (!resolveOptions(options)) {
        status = U_ILLEGAL_ARGUMENT_ERROR;
        return;
    }

    // The precision of a field that carries the fractional fields after it:
    // FormatNumericSeconds and PartitionDurationFormatPattern.
    const Precision fraction = fFractionalDigits < 0
        ? Precision::minMaxFraction(0, 9)
        : Precision::minMaxFraction(fFractionalDigits, fFractionalDigits);

    const LocalizedNumberFormatter base = NumberFormatter::withLocale(locale);
    for (int32_t unit = 0; unit < kUnitCount; unit++) {
        LocalizedNumberFormatter fmt;
        switch (fStyles[unit]) {
            case STYLE_LONG:
            case STYLE_SHORT:
            case STYLE_NARROW: {
                const UNumberUnitWidth width = fStyles[unit] == STYLE_LONG ? UNUM_UNIT_WIDTH_FULL_NAME
                    : fStyles[unit] == STYLE_SHORT ? UNUM_UNIT_WIDTH_SHORT : UNUM_UNIT_WIDTH_NARROW;
                fmt = base.unit(measureUnitFor(unit)).unitWidth(width);
                if (nextUnitFractional(unit)) {
                    fmt = fmt.precision(fraction).roundingMode(UNUM_ROUND_DOWN);
                }
                break;
            }
            case STYLE_NUMERIC:
            case STYLE_TWO_DIGIT:
                // FormatNumericHours, FormatNumericMinutes and FormatNumericSeconds
                fmt = base.grouping(UNUM_GROUPING_OFF);
                if (fStyles[unit] == STYLE_TWO_DIGIT) {
                    fmt = fmt.integerWidth(IntegerWidth::zeroFillTo(2));
                }
                if (unit == UDURFMT_UNIT_SECONDS) {
                    fmt = fmt.precision(fraction).roundingMode(UNUM_ROUND_DOWN);
                }
                break;
            default:
                // Fractional fields are formatted as part of the field before them.
                break;
        }
        fFormatters[unit][0] = fmt;
        fFormatters[unit][1] = fmt.sign(UNUM_SIGN_NEVER);
    }

    fSeparator = getTimeSeparator(locale);

    // ListFormatParts: a unit list, with the short style for "digital".
    const UDurationFormatStyle style = options.getStyle();
    const UListFormatterWidth width = style == UDURFMT_STYLE_LONG ? ULISTFMT_WIDTH_WIDE
        : style == UDURFMT_STYLE_NARROW ? ULISTFMT_WIDTH_NARROW : ULISTFMT_WIDTH_SHORT;
    fList.adoptInsteadAndCheckErrorCode(
        ListFormatter::createInstance(locale, ULISTFMT_TYPE_UNITS, width, status), status);
}

// NextUnitFractional
bool DurationFormatterImpl::nextUnitFractional(int32_t unit) const {
    return unit >= UDURFMT_UNIT_SECONDS && unit < UDURFMT_UNIT_NANOSECONDS &&
        fStyles[unit + 1] == STYLE_FRACTIONAL;
}

// The value of a field plus ComputeFractionalDigits, when the fields after
// it are fractional.
ExactDecimal DurationFormatterImpl::valueWithFractions(const int64_t (&fields)[kUnitCount],
                                                       int32_t unit) const {
    ExactDecimal value;
    value.integer = magnitude(fields[unit]);
    int32_t exponent = 3;
    for (int32_t next = unit + 1; next < kUnitCount && fStyles[next] == STYLE_FRACTIONAL; next++) {
        value.addScaled(magnitude(fields[next]), exponent);
        exponent += 3;
    }
    return value;
}

void DurationFormatterImpl::appendNumber(Element& element, int32_t unit, bool signShown,
                                         bool negative, const ExactDecimal& value,
                                         UErrorCode& status) const {
    if (U_FAILURE(status)) {
        return;
    }
    // A negative duration passes its sign to every field, and only the first
    // shown field displays it, as "-0" if that field is zero.
    char decimal[32];
    value.toString(negative, decimal);
    UFormattedNumberData number;
    number.quantity.setToDecNumber(decimal, status);
    fFormatters[unit][signShown ? 0 : 1].formatImpl(&number, status);
    if (U_FAILURE(status)) {
        return;
    }
    const int32_t start = element.string.length();
    element.string.append(number.getStringRef(), status);
    U_ASSERT(element.spanCount < UPRV_LENGTHOF(element.spans));
    element.spans[element.spanCount++] = {unit, start, element.string.length() - start};
}

// FormatNumericUnits
void DurationFormatterImpl::formatNumericUnits(const int64_t (&fields)[kUnitCount],
                                               int32_t firstNumericUnit, bool signDisplayed,
                                               bool negative, Element& element,
                                               UErrorCode& status) const {
    const int64_t hours = fields[UDURFMT_UNIT_HOURS];
    const int64_t minutes = fields[UDURFMT_UNIT_MINUTES];
    const ExactDecimal seconds = valueWithFractions(fields, UDURFMT_UNIT_SECONDS);

    const bool hoursFormatted = firstNumericUnit == UDURFMT_UNIT_HOURS &&
        (hours != 0 || fDisplays[UDURFMT_UNIT_HOURS] == UDURFMT_DISPLAY_ALWAYS);
    const bool secondsFormatted =
        !seconds.isZero() || fDisplays[UDURFMT_UNIT_SECONDS] == UDURFMT_DISPLAY_ALWAYS;
    bool minutesFormatted = false;
    if (firstNumericUnit == UDURFMT_UNIT_HOURS || firstNumericUnit == UDURFMT_UNIT_MINUTES) {
        minutesFormatted = (hoursFormatted && secondsFormatted) ||
            minutes != 0 || fDisplays[UDURFMT_UNIT_MINUTES] == UDURFMT_DISPLAY_ALWAYS;
    }

    if (hoursFormatted) {
        ExactDecimal value;
        value.integer = magnitude(hours);
        appendNumber(element, UDURFMT_UNIT_HOURS, signDisplayed, negative, value, status);
        signDisplayed = false;
    }
    if (minutesFormatted) {
        if (hoursFormatted) {
            element.string.append(fSeparator, kUndefinedField, status);
        }
        ExactDecimal value;
        value.integer = magnitude(minutes);
        appendNumber(element, UDURFMT_UNIT_MINUTES, signDisplayed, negative, value, status);
        signDisplayed = false;
    }
    if (secondsFormatted) {
        if (minutesFormatted) {
            element.string.append(fSeparator, kUndefinedField, status);
        }
        // Unlike hours and minutes, ECMA-402 does not turn zero seconds into -0.
        appendNumber(element, UDURFMT_UNIT_SECONDS, signDisplayed, negative && !seconds.isZero(),
                     seconds, status);
    }
}

// IsValidDuration, DurationSign and PartitionDurationFormatPattern, then
// ListFormatParts.
void DurationFormatterImpl::format(const Duration& duration, FormattedDurationData& result,
                                   UErrorCode& status) const {
    if (U_FAILURE(status)) {
        return;
    }
    int64_t fields[kUnitCount];
    int32_t sign = 0;
    for (int32_t unit = 0; unit < kUnitCount; unit++) {
        fields[unit] = duration.get(static_cast<UDurationFormatUnit>(unit));
        const int32_t fieldSign = fields[unit] < 0 ? -1 : fields[unit] > 0 ? 1 : 0;
        if (fieldSign != 0) {
            if (sign != 0 && sign != fieldSign) {
                status = U_ILLEGAL_ARGUMENT_ERROR;
                return;
            }
            sign = fieldSign;
        }
    }
    constexpr uint64_t kTwoPow32 = static_cast<uint64_t>(1) << 32;
    constexpr uint64_t kTwoPow53 = static_cast<uint64_t>(1) << 53;
    if (magnitude(fields[UDURFMT_UNIT_YEARS]) >= kTwoPow32 ||
            magnitude(fields[UDURFMT_UNIT_MONTHS]) >= kTwoPow32 ||
            magnitude(fields[UDURFMT_UNIT_WEEKS]) >= kTwoPow32) {
        status = U_ILLEGAL_ARGUMENT_ERROR;
        return;
    }
    // normalizedSeconds, exactly: the fraction is below 1, so only the
    // integer part decides whether it reaches 2^53.
    ExactDecimal normalized;
    bool ok = mulAdd(magnitude(fields[UDURFMT_UNIT_DAYS]), 86400, 0, normalized.integer) &&
        mulAdd(magnitude(fields[UDURFMT_UNIT_HOURS]), 3600, normalized.integer, normalized.integer) &&
        mulAdd(magnitude(fields[UDURFMT_UNIT_MINUTES]), 60, normalized.integer, normalized.integer) &&
        mulAdd(magnitude(fields[UDURFMT_UNIT_SECONDS]), 1, normalized.integer, normalized.integer) &&
        normalized.integer < kTwoPow53;
    if (ok) {
        normalized.addScaled(magnitude(fields[UDURFMT_UNIT_MILLISECONDS]), 3);
        normalized.addScaled(magnitude(fields[UDURFMT_UNIT_MICROSECONDS]), 6);
        normalized.addScaled(magnitude(fields[UDURFMT_UNIT_NANOSECONDS]), 9);
        ok = normalized.integer < kTwoPow53;
    }
    if (!ok) {
        status = U_ILLEGAL_ARGUMENT_ERROR;
        return;
    }
    const bool negative = sign < 0;

    // PartitionDurationFormatPattern
    Element elements[kUnitCount];
    int32_t elementCount = 0;
    bool signDisplayed = true;
    for (int32_t unit = 0; unit < kUnitCount && U_SUCCESS(status); unit++) {
        const ResolvedStyle style = fStyles[unit];
        if (isNumericStyle(style)) {
            formatNumericUnits(fields, unit, signDisplayed, negative, elements[elementCount], status);
            if (elements[elementCount].spanCount > 0) {
                elementCount++;
            }
            break;
        }
        const bool fractionalAfter = nextUnitFractional(unit);
        ExactDecimal value;
        if (fractionalAfter) {
            value = valueWithFractions(fields, unit);
        } else {
            value.integer = magnitude(fields[unit]);
        }
        if (fDisplays[unit] == UDURFMT_DISPLAY_ALWAYS || !value.isZero()) {
            appendNumber(elements[elementCount++], unit, signDisplayed, negative, value, status);
            signDisplayed = false;
        }
        if (fractionalAfter) {
            break;
        }
    }
    if (U_FAILURE(status)) {
        return;
    }

    // ListFormatParts: format the texts as a list, then copy the list
    // literals and the elements with their own fields and spans.
    UnicodeString strings[kUnitCount];
    for (int32_t i = 0; i < elementCount; i++) {
        strings[i] = elements[i].string.toUnicodeString();
    }
    FormattedList list = fList->formatStringsToValue(strings, elementCount, status);
    UnicodeString listString = list.toString(status);
    int32_t starts[kUnitCount];
    int32_t limits[kUnitCount];
    int32_t order[kUnitCount];
    int32_t found = 0;
    ConstrainedFieldPosition cfpos;
    cfpos.constrainCategory(UFIELD_CATEGORY_LIST_SPAN);
    while (U_SUCCESS(status) && found < elementCount && list.nextPosition(cfpos, status)) {
        const int32_t index = cfpos.getField();
        if (index < 0 || index >= elementCount) {
            status = U_INTERNAL_PROGRAM_ERROR;
            return;
        }
        starts[index] = cfpos.getStart();
        limits[index] = cfpos.getLimit();
        order[found++] = index;
    }
    if (U_FAILURE(status)) {
        return;
    }
    if (found != elementCount) {
        status = U_INTERNAL_PROGRAM_ERROR;
        return;
    }
    // The spans must be added from left to right.
    for (int32_t i = 1; i < found; i++) {
        for (int32_t j = i; j > 0 && starts[order[j]] < starts[order[j - 1]]; j--) {
            const int32_t temp = order[j];
            order[j] = order[j - 1];
            order[j - 1] = temp;
        }
    }

    const FormattedStringBuilder::Field literal(UFIELD_CATEGORY_LIST, ULISTFMT_LITERAL_FIELD);
    FormattedStringBuilder& out = result.getStringRef();
    int32_t cursor = 0;
    for (int32_t i = 0; i < found; i++) {
        const Element& element = elements[order[i]];
        if (starts[order[i]] > cursor) {
            out.insert(out.length(), listString, cursor, starts[order[i]], literal, status);
        }
        const int32_t offset = out.length();
        out.append(element.string, status);
        for (int32_t s = 0; s < element.spanCount; s++) {
            result.appendSpanInfo(UFIELD_CATEGORY_DURATION_SPAN, element.spans[s].unit,
                                  offset + element.spans[s].start, element.spans[s].length, status);
        }
        cursor = limits[order[i]];
    }
    if (cursor < listString.length()) {
        out.insert(out.length(), listString, cursor, listString.length(), literal, status);
    }
    out.writeTerminator(status);
}

// ---------------------------------------------------------------------------
// DurationFormatter

DurationFormatter::DurationFormatter(DurationFormatterImpl* impl) : fImpl(impl) {}

DurationFormatter::~DurationFormatter() {
    delete fImpl;
}

DurationFormatter* DurationFormatter::createInstance(const Locale& locale,
                                                     const DurationFormatOptions& options,
                                                     UErrorCode& status) {
    if (U_FAILURE(status)) {
        return nullptr;
    }
    LocalPointer<DurationFormatterImpl> impl(new DurationFormatterImpl(locale, options, status), status);
    if (U_FAILURE(status)) {
        return nullptr;
    }
    DurationFormatter* result = new DurationFormatter(impl.getAlias());
    if (result == nullptr) {
        status = U_MEMORY_ALLOCATION_ERROR;
        return nullptr;
    }
    impl.orphan();
    return result;
}

FormattedDuration DurationFormatter::formatToValue(const Duration& duration, UErrorCode& status) const {
    if (U_FAILURE(status)) {
        return FormattedDuration(status);
    }
    LocalPointer<FormattedDurationData> data(new FormattedDurationData(), status);
    if (U_FAILURE(status)) {
        return FormattedDuration(status);
    }
    fImpl->format(duration, *data, status);
    if (U_FAILURE(status)) {
        return FormattedDuration(status);
    }
    return FormattedDuration(data.orphan());
}

UnicodeString& DurationFormatter::format(const Duration& duration,
                                         UnicodeString& appendTo U_LIFETIME_BOUND,
                                         UErrorCode& status) const {
    FormattedDuration result = formatToValue(duration, status);
    UnicodeStringAppendable appendable(appendTo);
    result.appendTo(appendable, status);
    return appendTo;
}

U_NAMESPACE_END

#endif /* #if !UCONFIG_NO_FORMATTING */
