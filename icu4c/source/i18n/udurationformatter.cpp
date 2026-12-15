// © 2026 and later: Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html

#include "unicode/utypes.h"

#if !UCONFIG_NO_FORMATTING

#include "unicode/durationformatter.h"
#include "unicode/localpointer.h"
#include "unicode/udurationformatter.h"
#include "formattedval_impl.h"

U_NAMESPACE_USE

namespace {

constexpr int32_t kUnitCount = UDURFMT_UNIT_NANOSECONDS + 1;

/** Copies the C array of fields into a Duration, or sets U_ILLEGAL_ARGUMENT_ERROR. */
Duration toDuration(const int64_t* fields, int32_t fieldCount, UErrorCode& status) {
    Duration duration;
    if (fieldCount < 0 || fieldCount > kUnitCount || (fields == nullptr && fieldCount != 0)) {
        status = U_ILLEGAL_ARGUMENT_ERROR;
        return duration;
    }
    for (int32_t unit = 0; unit < fieldCount; unit++) {
        duration.set(static_cast<UDurationFormatUnit>(unit), fields[unit]);
    }
    return duration;
}

}  // namespace

U_CAPI UDurationFormatter* U_EXPORT2
udurfmt_open(const char* locale, UDurationFormatStyle style, UErrorCode* status) {
    return udurfmt_openWithOptions(locale, style, nullptr, nullptr, 0, -1, status);
}

U_CAPI UDurationFormatter* U_EXPORT2
udurfmt_openWithOptions(const char* locale,
                        UDurationFormatStyle style,
                        const UDurationFormatUnitStyle* unitStyles,
                        const UDurationFormatDisplay* unitDisplays,
                        int32_t unitCount,
                        int32_t fractionalDigits,
                        UErrorCode* status) {
    if (U_FAILURE(*status)) {
        return nullptr;
    }
    if (unitCount < 0 || unitCount > kUnitCount) {
        *status = U_ILLEGAL_ARGUMENT_ERROR;
        return nullptr;
    }
    DurationFormatOptions options;
    options.setStyle(style).setFractionalDigits(fractionalDigits);
    for (int32_t unit = 0; unit < unitCount; unit++) {
        const auto unitEnum = static_cast<UDurationFormatUnit>(unit);
        if (unitStyles != nullptr) {
            options.setUnitStyle(unitEnum, unitStyles[unit]);
        }
        if (unitDisplays != nullptr) {
            options.setUnitDisplay(unitEnum, unitDisplays[unit]);
        }
    }
    LocalPointer<DurationFormatter> fmt(
        DurationFormatter::createInstance(Locale(locale), options, *status));
    if (U_FAILURE(*status)) {
        return nullptr;
    }
    return reinterpret_cast<UDurationFormatter*>(fmt.orphan());
}

U_CAPI void U_EXPORT2
udurfmt_close(UDurationFormatter* fmt) {
    delete reinterpret_cast<DurationFormatter*>(fmt);
}

UPRV_FORMATTED_VALUE_CAPI_AUTO_IMPL(
    FormattedDuration,
    UFormattedDuration,
    UFormattedDurationImpl,
    UFormattedDurationApiHelper,
    udurfmt,
    0x46445552)

U_CAPI int32_t U_EXPORT2
udurfmt_format(const UDurationFormatter* fmt,
               const int64_t* fields,
               int32_t fieldCount,
               UChar* result,
               int32_t resultCapacity,
               UErrorCode* status) {
    if (U_FAILURE(*status)) {
        return -1;
    }
    if ((result == nullptr) ? resultCapacity != 0 : resultCapacity < 0) {
        *status = U_ILLEGAL_ARGUMENT_ERROR;
        return -1;
    }
    const Duration duration = toDuration(fields, fieldCount, *status);
    if (U_FAILURE(*status)) {
        return -1;
    }
    UnicodeString res;
    if (result != nullptr) {
        // Alias the destination buffer, as ulistfmt_format() does.
        res.setTo(result, 0, resultCapacity);
    }
    reinterpret_cast<const DurationFormatter*>(fmt)->format(duration, res, *status);
    return res.extract(result, resultCapacity, *status);
}

U_CAPI void U_EXPORT2
udurfmt_formatToResult(const UDurationFormatter* fmt,
                       const int64_t* fields,
                       int32_t fieldCount,
                       UFormattedDuration* uresult,
                       UErrorCode* status) {
    auto* result = UFormattedDurationApiHelper::validate(uresult, *status);
    if (U_FAILURE(*status)) {
        return;
    }
    const Duration duration = toDuration(fields, fieldCount, *status);
    if (U_FAILURE(*status)) {
        return;
    }
    result->fImpl = reinterpret_cast<const DurationFormatter*>(fmt)->formatToValue(duration, *status);
}

#endif /* #if !UCONFIG_NO_FORMATTING */
