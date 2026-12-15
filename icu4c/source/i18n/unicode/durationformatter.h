// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

#ifndef DURATIONFORMATTER_H
#define DURATIONFORMATTER_H

#include "unicode/utypes.h"

#if U_SHOW_CPLUSPLUS_API

#if !UCONFIG_NO_FORMATTING

#include "unicode/formattedvalue.h"
#include "unicode/locid.h"
#include "unicode/udurationformatter.h"
#include "unicode/unistr.h"
#include "unicode/uobject.h"

/**
 * \file
 * \brief C++ API: Format a duration, such as "2 hours, 5 minutes" or "2:05:00".
 */

#ifndef U_HIDE_DRAFT_API

U_NAMESPACE_BEGIN

class FormattedDurationData;
class DurationFormatterImpl;

/**
 * A duration split into fields, from years to nanoseconds, as the Duration
 * Record of ECMA-402. Nothing is converted between fields.
 *
 * All the fields must have the same sign. DurationFormatter checks that, and
 * the limits of ECMA-402 IsValidDuration(), when it formats.
 *
 * Example:
 *
 * <pre>
 * \code
 *     Duration d;
 *     d.set(UDURFMT_UNIT_HOURS, 2).set(UDURFMT_UNIT_MINUTES, 5);
 * \endcode
 * </pre>
 *
 * @draft ICU 80
 */
class U_I18N_API Duration : public UMemory {
  public:
    /**
     * Creates a duration with every field set to 0.
     * @draft ICU 80
     */
    Duration();

    /**
     * Copy constructor.
     * @param other The duration to copy.
     * @draft ICU 80
     */
    Duration(const Duration& other) = default;

    /**
     * Copy assignment operator.
     * @param other The duration to copy.
     * @return This object.
     * @draft ICU 80
     */
    Duration& operator=(const Duration& other) = default;

    /**
     * Equality operator.
     * @param other The duration to compare with.
     * @return true if both have the same values.
     * @draft ICU 80
     */
    bool operator==(const Duration& other) const;

    /**
     * Inequality operator.
     * @param other The duration to compare with.
     * @return true if the values differ.
     * @draft ICU 80
     */
    bool operator!=(const Duration& other) const { return !operator==(other); }

    /**
     * Sets one field.
     *
     * @param unit  The field. Values outside UDurationFormatUnit are ignored.
     * @param value The value of the field.
     * @return This object, for chaining.
     * @draft ICU 80
     */
    Duration& set(UDurationFormatUnit unit, int64_t value);

    /**
     * Gets one field.
     *
     * @param unit The field.
     * @return The value of the field, or 0 for a value outside UDurationFormatUnit.
     * @draft ICU 80
     */
    int64_t get(UDurationFormatUnit unit) const;

  private:
    int64_t fFields[UDURFMT_UNIT_NANOSECONDS + 1];
};

/**
 * The options of a DurationFormatter, as the options of ECMA-402
 * Intl.DurationFormat. An option that is not set takes the default of
 * ECMA-402.
 *
 * @draft ICU 80
 */
class U_I18N_API DurationFormatOptions : public UMemory {
  public:
    /**
     * Creates options with the short style and every other option undefined.
     * @draft ICU 80
     */
    DurationFormatOptions();

    /**
     * Copy constructor.
     * @param other The options to copy.
     * @draft ICU 80
     */
    DurationFormatOptions(const DurationFormatOptions& other) = default;

    /**
     * Copy assignment operator.
     * @param other The options to copy.
     * @return This object.
     * @draft ICU 80
     */
    DurationFormatOptions& operator=(const DurationFormatOptions& other) = default;

    /**
     * Equality operator.
     * @param other The options to compare with.
     * @return true if both have the same values.
     * @draft ICU 80
     */
    bool operator==(const DurationFormatOptions& other) const;

    /**
     * Inequality operator.
     * @param other The options to compare with.
     * @return true if the values differ.
     * @draft ICU 80
     */
    bool operator!=(const DurationFormatOptions& other) const { return !operator==(other); }

    /**
     * Sets the base style.
     * @param style The base style.
     * @return This object, for chaining.
     * @draft ICU 80
     */
    DurationFormatOptions& setStyle(UDurationFormatStyle style);

    /**
     * Sets the style of one field.
     * @param unit  The field.
     * @param style The style, or UDURFMT_UNIT_STYLE_UNDEFINED.
     * @return This object, for chaining.
     * @draft ICU 80
     */
    DurationFormatOptions& setUnitStyle(UDurationFormatUnit unit, UDurationFormatUnitStyle style);

    /**
     * Sets whether one field is shown when it is zero.
     * @param unit    The field.
     * @param display The display, or UDURFMT_DISPLAY_UNDEFINED.
     * @return This object, for chaining.
     * @draft ICU 80
     */
    DurationFormatOptions& setUnitDisplay(UDurationFormatUnit unit, UDurationFormatDisplay display);

    /**
     * Sets the number of digits after the decimal separator of a fractional
     * field.
     * @param digits From 0 to 9, or -1 to show as many as needed, up to 9.
     * @return This object, for chaining.
     * @draft ICU 80
     */
    DurationFormatOptions& setFractionalDigits(int32_t digits);

    /**
     * Gets the base style.
     * @return The base style.
     * @draft ICU 80
     */
    UDurationFormatStyle getStyle() const { return fStyle; }

    /**
     * Gets the style of one field.
     * @param unit The field.
     * @return The style of the field, or UDURFMT_UNIT_STYLE_UNDEFINED if it
     *         is not set or unit is outside UDurationFormatUnit.
     * @draft ICU 80
     */
    UDurationFormatUnitStyle getUnitStyle(UDurationFormatUnit unit) const;

    /**
     * Gets whether one field is shown when it is zero.
     * @param unit The field.
     * @return The display of the field, or UDURFMT_DISPLAY_UNDEFINED if it is
     *         not set or unit is outside UDurationFormatUnit.
     * @draft ICU 80
     */
    UDurationFormatDisplay getUnitDisplay(UDurationFormatUnit unit) const;

    /**
     * Gets the number of digits after the decimal separator of a fractional
     * field.
     * @return From 0 to 9, or -1 if it is not set.
     * @draft ICU 80
     */
    int32_t getFractionalDigits() const { return fFractionalDigits; }

  private:
    UDurationFormatStyle fStyle;
    UDurationFormatUnitStyle fUnitStyles[UDURFMT_UNIT_NANOSECONDS + 1];
    UDurationFormatDisplay fUnitDisplays[UDURFMT_UNIT_NANOSECONDS + 1];
    int32_t fFractionalDigits;
};

/**
 * An immutable class containing the result of a duration formatting
 * operation.
 *
 * Besides the number fields of each field (UFIELD_CATEGORY_NUMBER) and the
 * literals of the list (UFIELD_CATEGORY_LIST), it has one span per field
 * (UFIELD_CATEGORY_DURATION_SPAN), whose value is the UDurationFormatUnit of
 * that field. The separators of the digital style have no field.
 *
 * Instances of this class are immutable and thread-safe.
 *
 * @draft ICU 80
 */
class U_I18N_API FormattedDuration : public UMemory, public FormattedValue {
  public:
    /**
     * Default constructor; makes an empty FormattedDuration.
     * @draft ICU 80
     */
    FormattedDuration() : fData(nullptr), fErrorCode(U_INVALID_STATE_ERROR) {}

    /**
     * Move constructor: Leaves the source FormattedDuration in an undefined state.
     * @draft ICU 80
     */
    FormattedDuration(FormattedDuration&& src) noexcept;

    /**
     * Destruct an instance of FormattedDuration.
     * @draft ICU 80
     */
    virtual ~FormattedDuration() override;

    /** Copying not supported; use move constructor instead. */
    FormattedDuration(const FormattedDuration&) = delete;

    /** Copying not supported; use move assignment instead. */
    FormattedDuration& operator=(const FormattedDuration&) = delete;

    /**
     * Move assignment: Leaves the source FormattedDuration in an undefined state.
     * @draft ICU 80
     */
    FormattedDuration& operator=(FormattedDuration&& src) noexcept U_LIFETIME_BOUND;

    /** @copydoc FormattedValue::toString() */
    UnicodeString toString(UErrorCode& status) const override;

    /** @copydoc FormattedValue::toTempString() */
    UnicodeString toTempString(UErrorCode& status) const U_LIFETIME_BOUND override;

    /** @copydoc FormattedValue::appendTo() */
    Appendable& appendTo(Appendable& appendable U_LIFETIME_BOUND,
                         UErrorCode& status) const override;

    /** @copydoc FormattedValue::nextPosition() */
    UBool nextPosition(ConstrainedFieldPosition& cfpos, UErrorCode& status) const override;

  private:
    FormattedDurationData *fData;
    UErrorCode fErrorCode;
    explicit FormattedDuration(FormattedDurationData *results)
        : fData(results), fErrorCode(U_ZERO_ERROR) {}
    explicit FormattedDuration(UErrorCode errorCode)
        : fData(nullptr), fErrorCode(errorCode) {}
    friend class DurationFormatter;
};

/**
 * Formats a duration that is already split into fields, following ECMA-402
 * Intl.DurationFormat: "2 hours, 5 minutes" (long), "2 hr, 5 min" (short),
 * "2h 5m" (narrow) or "2:05:00" (digital).
 *
 * It uses the locale's unit names, list patterns and time separator. The
 * numbering system can be chosen with the "nu" keyword of the locale.
 *
 * Example:
 *
 * <pre>
 * \code
 *     UErrorCode status = U_ZERO_ERROR;
 *     LocalPointer<DurationFormatter> fmt(DurationFormatter::createInstance(
 *         Locale::getEnglish(), DurationFormatOptions().setStyle(UDURFMT_STYLE_LONG), status));
 *     Duration d;
 *     d.set(UDURFMT_UNIT_HOURS, 2).set(UDURFMT_UNIT_MINUTES, 5);
 *     UnicodeString result = fmt->formatToValue(d, status).toString(status);
 *     // result is "2 hours, 5 minutes"
 * \endcode
 * </pre>
 *
 * The DurationFormatter class is not intended for public subclassing.
 *
 * @draft ICU 80
 */
class U_I18N_API DurationFormatter : public UObject {
  public:
    /** Copying not supported. */
    DurationFormatter(const DurationFormatter&) = delete;

    /** Copying not supported. */
    DurationFormatter& operator=(const DurationFormatter&) = delete;

    /**
     * Destructor.
     * @draft ICU 80
     */
    virtual ~DurationFormatter();

    /**
     * Creates a duration formatter.
     *
     * Invalid combinations of options, such as a long style after a numeric
     * one, set U_ILLEGAL_ARGUMENT_ERROR, as ECMA-402 throws a RangeError.
     *
     * @param locale  The locale.
     * @param options The options.
     * @param status  ICU error code.
     * @return A formatter that the caller owns, or nullptr on failure.
     * @draft ICU 80
     */
    static DurationFormatter* createInstance(const Locale& locale,
                                             const DurationFormatOptions& options,
                                             UErrorCode& status);

    /**
     * Formats a duration.
     *
     * U_ILLEGAL_ARGUMENT_ERROR is set if the fields have different signs or
     * go past the limits of ECMA-402 IsValidDuration().
     *
     * @param duration The duration.
     * @param status   ICU error code.
     * @return The formatted duration, with its parts.
     * @draft ICU 80
     */
    FormattedDuration formatToValue(const Duration& duration, UErrorCode& status) const;

    /**
     * Formats a duration and appends the result.
     *
     * @param duration The duration.
     * @param appendTo The string to append to.
     * @param status   ICU error code.
     * @return appendTo.
     * @draft ICU 80
     */
    UnicodeString& format(const Duration& duration,
                          UnicodeString& appendTo U_LIFETIME_BOUND,
                          UErrorCode& status) const;

  private:
    explicit DurationFormatter(DurationFormatterImpl* impl);
    DurationFormatterImpl* fImpl;
};

U_NAMESPACE_END

#endif  /* U_HIDE_DRAFT_API */

#endif /* #if !UCONFIG_NO_FORMATTING */

#endif /* U_SHOW_CPLUSPLUS_API */

#endif // DURATIONFORMATTER_H
