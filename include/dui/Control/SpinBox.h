#ifndef UI_CONTROL_SPINBOX_H_
#define UI_CONTROL_SPINBOX_H_

#include "dui/Control/RichEdit.h"

namespace ui
{

/** SpinBox control: a wrapper around RichEdit that adds numeric input and step buttons
*
*   Compared with using RichEdit's spin_class directly, this control provides:
*   - The number_only mode is enabled by default, with no extra setup required
*   - Step size (step) support; the step buttons and Up/Down arrow keys adjust the value by the step
*   - Support for decimals, value range (min/max), thousands separator, and prefix/suffix
*   - Semantic APIs such as SetValue/GetValue/SetRange
*
*   XML attributes (in addition to the common RichEdit attributes):
*     step              Step value, double, must be greater than 0, default 1
*     value             Initial value, double, default 0
*     decimals          Number of decimal places (0~10), default 0; when 0, behaves like a regular integer SpinBox
*     min_number/max_number  Value range, parsed as double; aliases min_value/max_value
*     prefix            Display prefix (e.g. "$ "), empty by default
*     suffix            Display suffix (e.g. " kg"), empty by default
*     group_separator   Thousands separator (e.g. ","), empty by default (no grouping); alias thousand_separator
*     spin_class        Step button style (same as RichEdit, format: "spin container class,up button class,down button class";
*                       see the rich_edit_spin setting in global.xml)
*
*   Display format: prefix + grouped integer[.decimals] + suffix, for example "$ 1,234.50 kg".
*   XML attributes take effect in declaration order; the value is rounded to decimals places and clamped to [min, max].
*
*   Fires the kEventTextChanged event when the value changes (same as RichEdit).
*   On focus loss the text is reformatted; input that cannot be parsed reverts to the last valid value.
*/
class DUI_API SpinBox : public RichEdit
{
    typedef RichEdit BaseClass;
public:
    explicit SpinBox(Window* pWindow);
    SpinBox(const SpinBox& r) = delete;
    SpinBox& operator=(const SpinBox& r) = delete;
    virtual ~SpinBox() override = default;

    /// Override the base class methods to provide custom behavior; see the base class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Adjusts the value (called by the step buttons and the auto-repeat timer; uses the current step in the direction of nDelta)
    */
    virtual void AdjustTextNumber(int32_t nDelta) override;

    /** Sets the step size (amount adjusted by the step buttons and Up/Down arrow keys)
    * @param [in] nStep Step value, must be greater than 0, default 1
    */
    void SetStep(int32_t nStep);

    /** Sets the step size (supports decimals)
    * @param [in] dStep Step value, must be greater than 0, default 1
    */
    void SetStep(double dStep);

    /** Gets the step size (rounded value)
    */
    int32_t GetStep() const;

    /** Gets the step size (exact value, may include decimals)
    */
    double GetStepDouble() const;

    /** Sets the current value (clamped to the min/max range if out of bounds, and rounded to decimals places)
    */
    void SetValue(int64_t nValue);

    /** Sets the current value (supports decimals; clamped to the bounds if out of range)
    */
    void SetValue(double dValue);

    /** Gets the current value (rounded value; use GetValueDouble for the exact value)
    */
    int64_t GetValue() const;

    /** Gets the current value (exact value; returns the last valid value if the text cannot be parsed)
    */
    double GetValueDouble() const;

    /** Sets the value range
    * @param [in] nMin Minimum value
    * @param [in] nMax Maximum value
    */
    void SetRange(int64_t nMin, int64_t nMax);

    /** Sets the value range (supports decimals)
    * @param [in] dMin Minimum value
    * @param [in] dMax Maximum value
    */
    void SetRange(double dMin, double dMax);

    /** Sets the minimum value
    */
    void SetMinValue(double dMin);

    /** Gets the minimum value
    */
    double GetMinValue() const;

    /** Sets the maximum value
    */
    void SetMaxValue(double dMax);

    /** Gets the maximum value
    */
    double GetMaxValue() const;

    /** Sets the number of decimal places (0~10; out-of-range values are clamped)
    */
    void SetDecimals(int32_t nDecimals);

    /** Gets the number of decimal places
    */
    int32_t GetDecimals() const;

    /** Sets the display prefix (e.g. "$ ")
    */
    void SetPrefix(const std::string& prefix);

    /** Gets the display prefix
    */
    std::string GetPrefix() const;

    /** Sets the display suffix (e.g. " kg")
    */
    void SetSuffix(const std::string& suffix);

    /** Gets the display suffix
    */
    std::string GetSuffix() const;

    /** Sets the thousands separator (e.g. ","; an empty string means no grouping)
    */
    void SetGroupSeparator(const std::string& separator);

    /** Gets the thousands separator
    */
    std::string GetGroupSeparator() const;

protected:
    // Message handler
    /// Override the base class methods to provide custom behavior; see the base class declarations
    virtual bool OnKeyDown(const EventArgs& msg) override;
    virtual bool OnKillFocus(const EventArgs& msg) override;

private:
    /** Updates the input filter method according to the decimals/prefix/suffix/grouping configuration
    */
    void UpdateInputFilter();

    /** Adjusts the value by the current step (the sign of delta determines the direction)
    */
    void AdjustValue(double delta);

    /** Regenerates the text in the current format; reverts to the last valid value if it cannot be parsed
    */
    void NormalizeText();

    /** Parses text into a numeric value (supports prefix/suffix and thousands separators)
    */
    bool TryParseValue(const std::string& text, double& dValue) const;

    /** Generates the display text in the current format
    */
    std::string FormatValue(double dValue) const;

    /** Rounds according to decimals
    */
    double RoundValue(double dValue) const;

    /** Clamps to [min, max]
    */
    double ClampValue(double dValue) const;

private:
    int32_t m_decimals;          // Number of decimal places
    double m_step;               // Step size
    double m_value;              // Last valid value
    double m_minValue;           // Minimum value
    double m_maxValue;           // Maximum value
    std::string m_prefix;            // Display prefix
    std::string m_suffix;            // Display suffix
    std::string m_groupSeparator;    // Thousands separator
    bool m_bCustomLimitChars;    // Whether the caller has set limit_chars explicitly
};

} // namespace ui

#endif // UI_CONTROL_SPINBOX_H_
