// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

#ifndef UDURATIONFORMATTER_H
#define UDURATIONFORMATTER_H

#include "unicode/utypes.h"

#if !UCONFIG_NO_FORMATTING

#include "unicode/uformattedvalue.h"

#if U_SHOW_CPLUSPLUS_API
#include "unicode/localpointer.h"
#endif   // U_SHOW_CPLUSPLUS_API

/**
 * \file
 * \brief C API: Format a duration, such as "2 hours, 5 minutes" or "2:05:00".
 *
 * A UDurationFormatter formats a duration that is already split into fields
 * (years, months, weeks, days, hours, minutes, seconds, milliseconds,
 * microseconds and nanoseconds). It follows ECMA-402 Intl.DurationFormat.
 * It does not convert between fields: 90 minutes are formatted as 90 minutes.
 *
 * Example, in English:
 *
 * <pre>
 * \code
 *     UErrorCode status = U_ZERO_ERROR;
 *     LocalUDurationFormatterPointer fmt(
 *         udurfmt_open("en", UDURFMT_STYLE_LONG, &status));
 *     int64_t fields[] = {0, 0, 0, 0, 2, 5};  // 2 hours, 5 minutes
 *     UChar buffer[64];
 *     udurfmt_format(fmt.getAlias(), fields, 6, buffer, 64, &status);
 *     // buffer is "2 hours, 5 minutes"
 * \endcode
 * </pre>
 */

#ifndef U_HIDE_DRAFT_API

/**
 * Opaque UDurationFormatter object for use in C.
 * @draft ICU 80
 */
struct UDurationFormatter;
typedef struct UDurationFormatter UDurationFormatter;  /**< C typedef for struct UDurationFormatter. @draft ICU 80 */

struct UFormattedDuration;
/**
 * Opaque struct to contain the results of a UDurationFormatter operation.
 * @draft ICU 80
 */
typedef struct UFormattedDuration UFormattedDuration;

/**
 * The fields of a duration, from the largest to the smallest.
 *
 * They are the indexes of the fields array of udurfmt_format() and
 * udurfmt_formatToResult(), and the values of the spans of the
 * UFIELD_CATEGORY_DURATION_SPAN category in a UFormattedDuration.
 *
 * @draft ICU 80
 */
typedef enum UDurationFormatUnit {
    /** @draft ICU 80 */
    UDURFMT_UNIT_YEARS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_MONTHS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_WEEKS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_DAYS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_HOURS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_MINUTES,
    /** @draft ICU 80 */
    UDURFMT_UNIT_SECONDS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_MILLISECONDS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_MICROSECONDS,
    /** @draft ICU 80 */
    UDURFMT_UNIT_NANOSECONDS,
#ifndef U_HIDE_INTERNAL_API
    /**
     * The number of fields.
     * @internal
     */
    UDURFMT_UNIT_COUNT
#endif  /* U_HIDE_INTERNAL_API */
} UDurationFormatUnit;

/**
 * The base style of a duration formatter, as the "style" option of
 * ECMA-402 Intl.DurationFormat.
 *
 * @draft ICU 80
 */
typedef enum UDurationFormatStyle {
    /**
     * Full unit names: "2 hours, 5 minutes".
     * @draft ICU 80
     */
    UDURFMT_STYLE_LONG,
    /**
     * Short unit names: "2 hr, 5 min". The default.
     * @draft ICU 80
     */
    UDURFMT_STYLE_SHORT,
    /**
     * Narrow unit names: "2h 5m".
     * @draft ICU 80
     */
    UDURFMT_STYLE_NARROW,
    /**
     * Hours, minutes and seconds as a clock: "2:05:00".
     * @draft ICU 80
     */
    UDURFMT_STYLE_DIGITAL
} UDurationFormatStyle;

/**
 * The style of one field, as the "years", "months"... options of
 * ECMA-402 Intl.DurationFormat.
 *
 * @draft ICU 80
 */
typedef enum UDurationFormatUnitStyle {
    /**
     * Not set: the style comes from the base style and from the style
     * of the previous field, as in ECMA-402.
     * @draft ICU 80
     */
    UDURFMT_UNIT_STYLE_UNDEFINED = -1,
    /** @draft ICU 80 */
    UDURFMT_UNIT_STYLE_LONG,
    /** @draft ICU 80 */
    UDURFMT_UNIT_STYLE_SHORT,
    /** @draft ICU 80 */
    UDURFMT_UNIT_STYLE_NARROW,
    /**
     * Digits only. Allowed for hours to nanoseconds. Milliseconds,
     * microseconds and nanoseconds with this style become a fraction
     * of the previous field.
     * @draft ICU 80
     */
    UDURFMT_UNIT_STYLE_NUMERIC,
    /**
     * Digits only, with at least two of them. Allowed for hours,
     * minutes and seconds.
     * @draft ICU 80
     */
    UDURFMT_UNIT_STYLE_TWO_DIGIT
} UDurationFormatUnitStyle;

/**
 * Whether a field is shown when it is zero, as the "yearsDisplay",
 * "monthsDisplay"... options of ECMA-402 Intl.DurationFormat.
 *
 * @draft ICU 80
 */
typedef enum UDurationFormatDisplay {
    /**
     * Not set: the default of ECMA-402 for that field.
     * @draft ICU 80
     */
    UDURFMT_DISPLAY_UNDEFINED = -1,
    /**
     * The field is left out when it is zero.
     * @draft ICU 80
     */
    UDURFMT_DISPLAY_AUTO,
    /**
     * The field is always shown.
     * @draft ICU 80
     */
    UDURFMT_DISPLAY_ALWAYS
} UDurationFormatDisplay;

/**
 * Opens a duration formatter with a base style and the default options of
 * ECMA-402 for every field.
 *
 * The numbering system can be chosen with the "nu" keyword of the locale.
 *
 * @param locale The locale, or nullptr for the default locale.
 * @param style  The base style.
 * @param status ICU error code.
 * @return The new formatter, which must be closed with udurfmt_close().
 * @draft ICU 80
 */
U_CAPI UDurationFormatter* U_EXPORT2
udurfmt_open(const char* locale, UDurationFormatStyle style, UErrorCode* status);

/**
 * Opens a duration formatter with options for each field.
 *
 * Invalid combinations, such as a long style after a numeric one, set
 * U_ILLEGAL_ARGUMENT_ERROR, as ECMA-402 throws a RangeError.
 *
 * @param locale           The locale, or nullptr for the default locale.
 * @param style            The base style.
 * @param unitStyles       The style of each field, indexed by
 *                         UDurationFormatUnit, or nullptr for all undefined.
 * @param unitDisplays     The display of each field, indexed by
 *                         UDurationFormatUnit, or nullptr for all undefined.
 * @param unitCount        The length of unitStyles and unitDisplays. Fields
 *                         past it are undefined.
 * @param fractionalDigits The number of digits after the decimal separator
 *                         for a fractional field, from 0 to 9, or -1 to show
 *                         as many as needed, up to 9.
 * @param status           ICU error code.
 * @return The new formatter, which must be closed with udurfmt_close().
 * @draft ICU 80
 */
U_CAPI UDurationFormatter* U_EXPORT2
udurfmt_openWithOptions(const char* locale,
                        UDurationFormatStyle style,
                        const UDurationFormatUnitStyle* unitStyles,
                        const UDurationFormatDisplay* unitDisplays,
                        int32_t unitCount,
                        int32_t fractionalDigits,
                        UErrorCode* status);

/**
 * Closes a UDurationFormatter.
 *
 * @param fmt The formatter to close.
 * @draft ICU 80
 */
U_CAPI void U_EXPORT2
udurfmt_close(UDurationFormatter* fmt);

/**
 * Creates an object to hold the result of a UDurationFormatter operation.
 * The object can be used repeatedly; it is cleared whenever passed to a
 * format function.
 *
 * @param ec Set if an error occurs.
 * @return A pointer needing ownership.
 * @draft ICU 80
 */
U_CAPI UFormattedDuration* U_EXPORT2
udurfmt_openResult(UErrorCode* ec);

/**
 * Returns a representation of a UFormattedDuration as a UFormattedValue,
 * which can be subsequently passed to any API requiring that type.
 *
 * The returned object is owned by the UFormattedDuration and is valid
 * only as long as the UFormattedDuration is present and unchanged in memory.
 *
 * The parts are the number fields of each field (UFIELD_CATEGORY_NUMBER),
 * the literals of the list (UFIELD_CATEGORY_LIST) and one span per field
 * (UFIELD_CATEGORY_DURATION_SPAN, whose value is a UDurationFormatUnit).
 *
 * @param uresult The object containing the formatted duration.
 * @param ec Set if an error occurs.
 * @return A UFormattedValue owned by the input object.
 * @draft ICU 80
 */
U_CAPI const UFormattedValue* U_EXPORT2
udurfmt_resultAsValue(const UFormattedDuration* uresult U_LIFETIME_BOUND, UErrorCode* ec);

/**
 * Releases the UFormattedDuration created by udurfmt_openResult().
 *
 * @param uresult The object to release.
 * @draft ICU 80
 */
U_CAPI void U_EXPORT2
udurfmt_closeResult(UFormattedDuration* uresult);

/**
 * Formats a duration into a buffer.
 *
 * All the fields must have the same sign. Years, months and weeks must be
 * smaller than 2^32 in absolute value, and the other fields together must be
 * smaller than 2^53 seconds, as ECMA-402 IsValidDuration() requires.
 * Otherwise U_ILLEGAL_ARGUMENT_ERROR is set.
 *
 * @param fmt            The formatter.
 * @param fields         The fields, indexed by UDurationFormatUnit.
 * @param fieldCount     The number of fields given, at most
 *                       UDURFMT_UNIT_NANOSECONDS + 1. Fields past it are 0.
 * @param result         The buffer, which may be nullptr if resultCapacity
 *                       is 0, for preflighting.
 * @param resultCapacity The size of the buffer, in UChars.
 * @param status         ICU error code.
 * @return The length of the result, in UChars.
 * @draft ICU 80
 */
U_CAPI int32_t U_EXPORT2
udurfmt_format(const UDurationFormatter* fmt,
               const int64_t* fields,
               int32_t fieldCount,
               UChar* result,
               int32_t resultCapacity,
               UErrorCode* status);

/**
 * Formats a duration into a UFormattedDuration, which gives access to its
 * parts. The input is the same as for udurfmt_format().
 *
 * @param fmt        The formatter.
 * @param fields     The fields, indexed by UDurationFormatUnit.
 * @param fieldCount The number of fields given.
 * @param uresult    The object that receives the result.
 * @param status     ICU error code.
 * @draft ICU 80
 */
U_CAPI void U_EXPORT2
udurfmt_formatToResult(const UDurationFormatter* fmt,
                       const int64_t* fields,
                       int32_t fieldCount,
                       UFormattedDuration* uresult,
                       UErrorCode* status);

#if U_SHOW_CPLUSPLUS_API

U_NAMESPACE_BEGIN

/**
 * \class LocalUDurationFormatterPointer
 * "Smart pointer" class, closes a UDurationFormatter via udurfmt_close().
 * For most methods see the LocalPointerBase base class.
 *
 * @see LocalPointerBase
 * @see LocalPointer
 * @draft ICU 80
 */
U_DEFINE_LOCAL_OPEN_POINTER(LocalUDurationFormatterPointer, UDurationFormatter, udurfmt_close);

/**
 * \class LocalUFormattedDurationPointer
 * "Smart pointer" class, closes a UFormattedDuration via udurfmt_closeResult().
 * For most methods see the LocalPointerBase base class.
 *
 * @see LocalPointerBase
 * @see LocalPointer
 * @draft ICU 80
 */
U_DEFINE_LOCAL_OPEN_POINTER(LocalUFormattedDurationPointer, UFormattedDuration, udurfmt_closeResult);

U_NAMESPACE_END

#endif  // U_SHOW_CPLUSPLUS_API

#endif  /* U_HIDE_DRAFT_API */

#endif /* #if !UCONFIG_NO_FORMATTING */

#endif
