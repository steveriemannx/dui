#include "dui/Control/SpinBox.h"
#include "dui/Utils/StringUtil.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ui
{

SpinBox::SpinBox(Window* pWindow) :
    BaseClass(pWindow),
    m_decimals(0),
    m_step(1.0),
    m_value(0.0),
    m_minValue(std::numeric_limits<double>::lowest()),
    m_maxValue(std::numeric_limits<double>::max()),
    m_bCustomLimitChars(false)
{
    // The increment passed by the spin button callback is only used to determine direction; fixing it to 1 is sufficient
    SetSpinStep(1);
    UpdateInputFilter();
}

std::string SpinBox::GetType() const
{
    return DUI_CTR_SPIN_BOX;
}

void SpinBox::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "step") {
        SetStep(StringUtil::StringToDouble(strValue));
    }
    else if (strName == "value") {
        SetValue(StringUtil::StringToDouble(strValue));
    }
    else if (strName == "decimals") {
        SetDecimals(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "prefix") {
        SetPrefix(strValue);
    }
    else if (strName == "suffix") {
        SetSuffix(strValue);
    }
    else if ((strName == "group_separator") || (strName == "thousand_separator")) {
        SetGroupSeparator(strValue);
    }
    else if ((strName == "min_number") || (strName == "min_value")) {
        SetMinValue(StringUtil::StringToDouble(strValue));
    }
    else if ((strName == "max_number") || (strName == "max_value")) {
        SetMaxValue(StringUtil::StringToDouble(strValue));
    }
    else if (strName == "limit_chars") {
        // When the caller specifies the character set explicitly, do not override it automatically
        m_bCustomLimitChars = true;
        BaseClass::SetAttribute(strName, strValue);
        UpdateInputFilter();
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void SpinBox::AdjustTextNumber(int32_t nDelta)
{
    if ((nDelta == 0) || !IsEnabled() || IsReadOnly()) {
        return;
    }
    AdjustValue((nDelta > 0) ? m_step : -m_step);
}

void SpinBox::SetStep(int32_t nStep)
{
    SetStep(static_cast<double>(nStep));
}

void SpinBox::SetStep(double dStep)
{
    ASSERT(dStep > 0);
    if (dStep <= 0) {
        return;
    }
    m_step = dStep;
    // The increment passed by the spin button callback is only used to determine direction; for integer steps preserve the visible behavior of GetSpinStep
    const double dRoundedStep = std::round(dStep);
    const int32_t nSpinStep = ((dRoundedStep >= 1.0) && (dRoundedStep <= 2147483647.0)) ?
        static_cast<int32_t>(dRoundedStep) : 1;
    SetSpinStep(nSpinStep);
}

int32_t SpinBox::GetStep() const
{
    return static_cast<int32_t>(std::llround(m_step));
}

double SpinBox::GetStepDouble() const
{
    return m_step;
}

void SpinBox::SetValue(int64_t nValue)
{
    SetValue(static_cast<double>(nValue));
}

void SpinBox::SetValue(double dValue)
{
    if (!std::isfinite(dValue)) {
        ASSERT(false);
        return;
    }
    dValue = ClampValue(dValue);
    dValue = RoundValue(dValue);
    if (dValue == 0.0) {
        // Eliminate -0.0
        dValue = 0.0;
    }
    m_value = dValue;

    const std::string text = FormatValue(dValue);
    if (GetText() != text) {
        SetText(text);
    }
}

int64_t SpinBox::GetValue() const
{
    return static_cast<int64_t>(std::llround(GetValueDouble()));
}

double SpinBox::GetValueDouble() const
{
    double dValue = m_value;
    if (TryParseValue(GetText(), dValue)) {
        return ClampValue(dValue);
    }
    return m_value;
}

void SpinBox::SetRange(int64_t nMin, int64_t nMax)
{
    SetRange(static_cast<double>(nMin), static_cast<double>(nMax));
}

void SpinBox::SetRange(double dMin, double dMax)
{
    ASSERT(dMin <= dMax);
    if (dMin > dMax) {
        std::swap(dMin, dMax);
    }
    m_minValue = dMin;
    m_maxValue = dMax;
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

void SpinBox::SetMinValue(double dMin)
{
    m_minValue = dMin;
    if (m_maxValue < m_minValue) {
        m_maxValue = m_minValue;
    }
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

double SpinBox::GetMinValue() const
{
    return m_minValue;
}

void SpinBox::SetMaxValue(double dMax)
{
    m_maxValue = dMax;
    if (m_minValue > m_maxValue) {
        m_minValue = m_maxValue;
    }
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

double SpinBox::GetMaxValue() const
{
    return m_maxValue;
}

void SpinBox::SetDecimals(int32_t nDecimals)
{
    if (nDecimals < 0) {
        nDecimals = 0;
    }
    else if (nDecimals > 10) {
        nDecimals = 10;
    }
    if (m_decimals == nDecimals) {
        return;
    }
    m_decimals = nDecimals;
    UpdateInputFilter();
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

int32_t SpinBox::GetDecimals() const
{
    return m_decimals;
}

void SpinBox::SetPrefix(const std::string& prefix)
{
    if (m_prefix == prefix) {
        return;
    }
    m_prefix = prefix;
    UpdateInputFilter();
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

std::string SpinBox::GetPrefix() const
{
    return m_prefix;
}

void SpinBox::SetSuffix(const std::string& suffix)
{
    if (m_suffix == suffix) {
        return;
    }
    m_suffix = suffix;
    UpdateInputFilter();
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

std::string SpinBox::GetSuffix() const
{
    return m_suffix;
}

void SpinBox::SetGroupSeparator(const std::string& separator)
{
    if (m_groupSeparator == separator) {
        return;
    }
    m_groupSeparator = separator;
    UpdateInputFilter();
    if (!GetText().empty()) {
        SetValue(m_value);
    }
}

std::string SpinBox::GetGroupSeparator() const
{
    return m_groupSeparator;
}

bool SpinBox::OnKeyDown(const EventArgs& msg)
{
    if (!IsReadOnly() && IsEnabled() && ((msg.vkCode == kVK_UP) || (msg.vkCode == kVK_DOWN))) {
        AdjustValue((msg.vkCode == kVK_UP) ? m_step : -m_step);
        return true;
    }
    return BaseClass::OnKeyDown(msg);
}

bool SpinBox::OnKillFocus(const EventArgs& msg)
{
    const bool bRet = BaseClass::OnKillFocus(msg);
    NormalizeText();
    return bRet;
}

void SpinBox::UpdateInputFilter()
{
    // Pure integer mode (no prefix/suffix, no thousands separators) uses RichEdit's number_only input filtering
    const bool bIntegerMode = (m_decimals == 0) && m_groupSeparator.empty() &&
        m_prefix.empty() && m_suffix.empty();
    SetNumberOnly(bIntegerMode);

    if (m_bCustomLimitChars) {
        // The caller has set limit_chars explicitly; keep its setting
        return;
    }
    if (bIntegerMode) {
        SetLimitChars(std::string());
        return;
    }

    // Decimal/formatted mode: allow characters from digits, signs, decimal point, thousands separators, and prefix/suffix
    std::string limitChars = "0123456789+-";
    if (m_decimals > 0) {
        limitChars += '.';
    }
    limitChars += m_groupSeparator;
    limitChars += m_prefix;
    limitChars += m_suffix;
    SetLimitChars(limitChars);
}

void SpinBox::AdjustValue(double delta)
{
    SetValue(GetValueDouble() + delta);
}

void SpinBox::NormalizeText()
{
    const std::string text = GetText();
    if (text.empty()) {
        // Keep empty text; do not force filling in 0
        return;
    }
    double dValue = m_value;
    if (TryParseValue(text, dValue)) {
        SetValue(dValue);
    }
    else {
        // Restore the last valid value if parsing fails
        SetValue(m_value);
    }
}

bool SpinBox::TryParseValue(const std::string& text, double& dValue) const
{
    std::string strValue = text;
    StringUtil::Trim(strValue);

    if (!m_prefix.empty() && (strValue.compare(0, m_prefix.size(), m_prefix) == 0)) {
        strValue = strValue.substr(m_prefix.size());
    }
    if (!m_suffix.empty() && (strValue.size() >= m_suffix.size()) &&
        (strValue.compare(strValue.size() - m_suffix.size(), m_suffix.size(), m_suffix) == 0)) {
        strValue = strValue.substr(0, strValue.size() - m_suffix.size());
    }
    if (!m_groupSeparator.empty()) {
        StringUtil::ReplaceAll(m_groupSeparator, std::string(), strValue);
    }
    StringUtil::Trim(strValue);
    if (strValue.empty()) {
        return false;
    }

    size_t index = 0;
    if ((strValue[0] == '+') || (strValue[0] == '-')) {
        index = 1;
    }
    bool bHasDigit = false;
    bool bHasDot = false;
    for (; index < strValue.size(); ++index) {
        const std::string::value_type ch = strValue[index];
        if ((ch >= '0') && (ch <= '9')) {
            bHasDigit = true;
        }
        else if ((ch == '.') && !bHasDot) {
            bHasDot = true;
        }
        else {
            return false;
        }
    }
    if (!bHasDigit) {
        return false;
    }

    const double dParsedValue = StringUtil::StringToDouble(strValue);
    if (!std::isfinite(dParsedValue)) {
        return false;
    }
    dValue = dParsedValue;
    return true;
}

std::string SpinBox::FormatValue(double dValue) const
{
    std::string number = StringUtil::Printf("%.*f", m_decimals, dValue);
    if (!m_groupSeparator.empty()) {
        const size_t dotPos = number.find('.');
        const size_t intEnd = (dotPos == std::string::npos) ? number.size() : dotPos;
        size_t start = 0;
        if ((intEnd > 0) && ((number[0] == '-') || (number[0] == '+'))) {
            start = 1;
        }
        if (intEnd > start) {
            const size_t digitCount = intEnd - start;
            std::string grouped;
            grouped.reserve(digitCount + (digitCount / 3) * m_groupSeparator.size());
            for (size_t i = 0; i < digitCount; ++i) {
                if ((i > 0) && (((digitCount - i) % 3) == 0)) {
                    grouped += m_groupSeparator;
                }
                grouped += number[start + i];
            }
            std::string result = number.substr(0, start);
            result += grouped;
            if (dotPos != std::string::npos) {
                result += number.substr(dotPos);
            }
            number = result;
        }
    }
    return m_prefix + number + m_suffix;
}

double SpinBox::RoundValue(double dValue) const
{
    const double scale = std::pow(10.0, m_decimals);
    const double scaledValue = dValue * scale;
    if (!std::isfinite(scaledValue)) {
        return dValue;
    }
    return std::round(scaledValue) / scale;
}

double SpinBox::ClampValue(double dValue) const
{
    if (dValue < m_minValue) {
        return m_minValue;
    }
    if (dValue > m_maxValue) {
        return m_maxValue;
    }
    return dValue;
}

} // namespace ui
