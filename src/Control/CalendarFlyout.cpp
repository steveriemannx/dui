#include "dui/Control/CalendarFlyout.h"
#include "dui/Control/Calendar.h"
#include "dui/Control/Button.h"
#include "dui/Control/SpinBox.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Core/Keycode.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Box.h"
#include "dui/Render/IRender.h"
#include "dui/Utils/StringUtil.h"
#include <ctime>
#include <memory>

namespace ui
{

namespace
{
/** Control factory callback: creates the calendar-specific custom controls by class name.
 *  Note: WindowBuilder calls pControl->SetWindow(pWindow) after GlobalManager::CreateControlOwned returns,
 *        so constructing a Window with nullptr here is safe (the same approach as registered controls such as CefControl).
 */
std::unique_ptr<Control> CreateCalendarCustomControl(const std::string& strControlName)
{
    if (strControlName == "CalendarNavButton") {
        return std::make_unique<CalendarNavButton>(nullptr);
    }
    return nullptr;
}

/** Register the custom control factory only once (in the global callback list, to avoid adding it repeatedly)
 */
void EnsureCalendarControlClassesRegistered()
{
    static bool s_registered = false;
    if (!s_registered) {
        s_registered = true;
        GlobalManager::Instance().AddOwnedCreateControlCallback(CreateCalendarCustomControl);
    }
}

} // namespace

void CalendarNavButton::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "direction") {
        // left=previous month (‹), right=next month (›), left_year=previous year («), right_year=next year (»)
        // Defaults to left for compatibility with missing configuration
        if (strValue == "right") {
            m_direction = Direction::kRight;
        }
        else if (strValue == "left_year") {
            m_direction = Direction::kLeftYear;
        }
        else if (strValue == "right_year") {
            m_direction = Direction::kRightYear;
        }
        else {
            m_direction = Direction::kLeft;
        }
        return;
    }
    BaseClass::SetAttribute(strName, strValue);
}

void CalendarNavButton::Paint(IRender* pRender, const UiRect& rcPaint)
{
    // Paint the button itself first (background, border) to keep the original interactive appearance; this button has no text and acts as an icon button only.
    BaseClass::Paint(pRender, rcPaint);

    // The icon color matches the current state color of the button text (normal/hovered/pushed)
    UiColor arrowColor = GetArrowColor();
    if (arrowColor.IsEmpty()) {
        return;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory == nullptr) {
        return;
    }

    const UiRect rc = GetRect();
    const float cx = (rc.left + rc.right) / 2.0f;
    const float cy = (rc.top + rc.bottom) / 2.0f;
    // Arrow geometry parameters (DPI-aware): lightweight line chevrons replacing the previous heavy filled triangles
    const float arrowWidth = (float)Dpi().GetScaleInt(4);   // Horizontal span of the chevron
    const float halfHeight = (float)Dpi().GetScaleInt(5);   // Half height of the chevron
    const float strokeWidth = Dpi().GetScaleFloat(1.5f);    // Stroke width
    const float step = (float)Dpi().GetScaleInt(6);         // Spacing between double chevrons

    const bool bLeft = (m_direction == Direction::kLeft) || (m_direction == Direction::kLeftYear);
    const bool bDouble = (m_direction == Direction::kLeftYear) || (m_direction == Direction::kRightYear);
    const int32_t count = bDouble ? 2 : 1;
    const float totalWidth = arrowWidth + (bDouble ? step : 0.0f);
    const float leftmost = cx - totalWidth / 2.0f;

    std::unique_ptr<IPath> path(pRenderFactory->CreatePath());
    if (path == nullptr) {
        return;
    }
    for (int32_t i = 0; i < count; ++i) {
        // Left arrow: vertex on the left, endpoints facing right; right arrow: vertex on the right, endpoints facing left
        const float vertexX = bLeft ? (leftmost + i * step) : (leftmost + arrowWidth + i * step);
        const float endX = bLeft ? (vertexX + arrowWidth) : (vertexX - arrowWidth);
        path->AddLine(endX, cy - halfHeight, vertexX, cy);
        path->AddLine(vertexX, cy, endX, cy + halfHeight);
    }

    std::unique_ptr<IPen> pen(pRenderFactory->CreatePen(arrowColor, strokeWidth));
    if (pen != nullptr) {
        // Round caps/joins make chevron endpoints and corners softer
        pen->SetStartCap(IPen::kRound_Cap);
        pen->SetEndCap(IPen::kRound_Cap);
        pen->SetLineJoin(IPen::kRound_Join);
        pRender->DrawPath(path.get(), pen.get());
    }
}

UiColor CalendarNavButton::GetArrowColor() const
{
    ControlStateType state = GetState();
    std::string colorStr;
    if (state == kControlStatePushed) {
        colorStr = GetStateTextColor(kControlStatePushed);
        if (colorStr.empty()) {
            state = kControlStateHot;
        }
    }
    if (state == kControlStateHot) {
        std::string hovered = GetStateTextColor(kControlStateHot);
        if (!hovered.empty()) {
            colorStr = hovered;
        }
        else {
            state = kControlStateNormal;
        }
    }
    if (colorStr.empty()) {
        colorStr = GetStateTextColor(kControlStateNormal);
    }
    if (colorStr.empty()) {
        return UiColor();
    }
    return GetUiColor(colorStr);
}

CalendarFlyout::CalendarFlyout(Window* pParentWindow):
    Flyout(pParentWindow),
    m_mode(0),
    m_bHasInitDate(false),
    m_bHasInitRange(false),
    m_firstDayOfWeek(1),
    m_bTimeMode(false),
    m_bShowCalendar(true),
    m_bShowSeconds(true),
    m_pTitleBtn(nullptr),
    m_pPrevYearBtn(nullptr),
    m_pNextYearBtn(nullptr),
    m_pCalendar(nullptr),
    m_pHourSpin(nullptr),
    m_pMinSpin(nullptr),
    m_pSecSpin(nullptr)
{
    m_initDate = Calendar::GetToday();
    m_initRangeStart = m_initDate;
    m_initRangeEnd = m_initDate;
}

bool CalendarFlyout::ShowAt(Control* pAnchor, const struct tm& initDate, Placement placement)
{
    m_initDate = initDate;
    m_bHasInitDate = true;
    // Register the calendar-specific custom control (the title button, which draws its own down arrow) only once.
    EnsureCalendarControlClassesRegistered();
    // The calendar needs to receive keyboard events (arrow-key/Enter navigation), so the flyout must take the focus.
    // The DateTime side already has the m_bSuppressCalendarReopen flag, so the focus falling back after closing does not cause a reopen loop.
    SetNoFocus(false);
    return Flyout::ShowAt(pAnchor, BuildXml(), placement);
}

void CalendarFlyout::SetMode(int32_t mode)
{
    m_mode = mode;
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->SetMode(mode == 0 ? Calendar::Mode::kSingle : Calendar::Mode::kRange);
    }
}

void CalendarFlyout::SetInitRange(const struct tm& start, const struct tm& end)
{
    m_initRangeStart = start;
    m_initRangeEnd = end;
    m_bHasInitRange = true;
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->SetDateRange(start, end);
    }
}

void CalendarFlyout::SetFirstDayOfWeek(int32_t dayOfWeek)
{
    m_firstDayOfWeek = dayOfWeek;
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->SetFirstDayOfWeek(dayOfWeek);
    }
}

void CalendarFlyout::SetDateLimit(const std::string& minDate, const std::string& maxDate)
{
    m_minDate = minDate;
    m_maxDate = maxDate;
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->SetDateLimit(minDate, maxDate);
    }
}

void CalendarFlyout::SetTimeMode(bool bShowCalendar, bool bShowSeconds)
{
    m_bTimeMode = true;
    m_bShowCalendar = bShowCalendar;
    m_bShowSeconds = bShowSeconds;
}

void CalendarFlyout::SetDisabledDates(const std::string& disabledDates)
{
    m_disabledDates = disabledDates;
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        //Set semantics are replacement, avoiding accumulation of disabled dates across repeated calls
        pCalendar->ClearDisabledDates();
        pCalendar->AddDisabledDates(disabledDates);
    }
}

void CalendarFlyout::ClearDisabledDates()
{
    m_disabledDates.clear();
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->ClearDisabledDates();
    }
}

void CalendarFlyout::SetDisabledWeekdays(const std::string& disabledWeekdays)
{
    m_disabledWeekdays = disabledWeekdays;
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        //Set semantics are replacement, avoiding accumulation of disabled weekdays across repeated calls
        pCalendar->SetDisabledWeekdays(disabledWeekdays);
    }
}

void CalendarFlyout::ClearDisabledWeekdays()
{
    m_disabledWeekdays.clear();
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->ClearDisabledWeekdays();
    }
}

void CalendarFlyout::AttachDateTimeSelected(const DateTimeSelectedEvent& callback)
{
    if (callback) {
        m_dateTimeSelectedCallbacks.push_back(callback);
    }
}

std::string CalendarFlyout::BuildXml() const
{
    const int32_t width = 280;
    const int32_t headerHeight = 32;
    const int32_t bottomHeight = 32;
    const int32_t calendarHeight = 240;
    const int32_t timeHeight = 36;
    const int32_t padding = 8;

    int32_t height = padding * 2 + headerHeight + bottomHeight;
    if (m_bShowCalendar) {
        height += calendarHeight;
    }
    if (m_bTimeMode) {
        height += timeHeight;
    }

    std::string xml;
    xml += StringUtil::Printf("<Window class=\"popup_window\" size=\"%d,%d\">\n",
                             width, height);
    xml += StringUtil::Printf("  <VBox bkcolor=\"bg_window_card\" width=\"%d\" height=\"%d\" padding=\"%d,%d,%d,%d\">\n",
                             width, height, padding, padding, padding, padding);

    if (m_bShowCalendar) {
        // Header row: previous year/previous month/title/next month/next year (icon buttons have no border and show a light background on hover)
        xml += ("    <HBox height=\"32\" child_valign=\"center\">\n"
                  "      <CalendarNavButton name=\"cal_prev_year\" direction=\"left_year\" width=\"24\" height=\"24\" normal_text_color=\"text_disabled\" hot_text_color=\"text_default\" pushed_text_color=\"text_default\" border_round=\"4,4\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\" tooltip_text_id=\"STRID_PUBLIC_CALENDAR_PREV_YEAR\"/>\n"
                  "      <CalendarNavButton name=\"cal_prev\" direction=\"left\" width=\"24\" height=\"24\" normal_text_color=\"text_disabled\" hot_text_color=\"text_default\" pushed_text_color=\"text_default\" border_round=\"4,4\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\" tooltip_text_id=\"STRID_PUBLIC_CALENDAR_PREV_MONTH\"/>\n"
                  "      <Control/>\n"
                  "      <Button name=\"cal_title\" text=\"2025-01\" width=\"auto\" height=\"24\" font=\"system_bold_14\" normal_text_color=\"text_default\" hot_text_color=\"color_accent\" pushed_text_color=\"color_accent\" tooltip_text_id=\"STRID_PUBLIC_CALENDAR_SWITCH_VIEW\" text_padding=\"8,0,8,0\" border_round=\"4,4\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\" disabled_text_color=\"text_disabled\"/>\n"
                  "      <Control/>\n"
                  "      <CalendarNavButton name=\"cal_next\" direction=\"right\" width=\"24\" height=\"24\" normal_text_color=\"text_disabled\" hot_text_color=\"text_default\" pushed_text_color=\"text_default\" border_round=\"4,4\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\" tooltip_text_id=\"STRID_PUBLIC_CALENDAR_NEXT_MONTH\"/>\n"
                  "      <CalendarNavButton name=\"cal_next_year\" direction=\"right_year\" width=\"24\" height=\"24\" normal_text_color=\"text_disabled\" hot_text_color=\"text_default\" pushed_text_color=\"text_default\" border_round=\"4,4\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\" tooltip_text_id=\"STRID_PUBLIC_CALENDAR_NEXT_YEAR\"/>\n"
                  "    </HBox>\n"
                  "    <Calendar name=\"cal_grid\" height=\"240\" width=\"stretch\" calendar_mode=\"single\"/>\n");
    }
    else {
        // Time-only mode: show the "Time" text in the title row
        xml += ("    <HBox height=\"32\" child_valign=\"center\" child_margin=\"4\">\n"
                  "      <Control/>\n"
                  "      <Label text_id=\"STRID_PUBLIC_CALENDAR_TIME\" height=\"28\" font=\"system_bold_14\" normal_text_color=\"text_default\" text_align=\"hcenter,vcenter\"/>\n"
                  "      <Control/>\n"
                  "    </HBox>\n");
    }

    if (m_bTimeMode) {
        // Time row: hour : minute [: second]; SpinBox attribute order follows the D-3 lesson (min/max before value)
        xml += ("    <HBox height=\"36\" child_valign=\"center\" child_margin=\"4\">\n"
                  "      <Control/>\n");
        int32_t hour = m_initDate.tm_hour;
        int32_t minute = m_initDate.tm_min;
        int32_t second = m_initDate.tm_sec;
        if (hour < 0 || hour > 23) {
            hour = 0;
        }
        if (minute < 0 || minute > 59) {
            minute = 0;
        }
        if (second < 0 || second > 59) {
            second = 0;
        }
        xml += StringUtil::Printf("      <SpinBox class=\"rich_edit_simple rich_edit_simple_border rich_edit_spin\" name=\"cal_hour\" width=\"56\" height=\"28\" min_number=\"0\" max_number=\"23\" step=\"1\" value=\"%d\"/>\n", hour);
        xml += "      <Label text=\":\" width=\"8\" height=\"28\" text_align=\"hcenter,vcenter\" normal_text_color=\"text_default\"/>\n";
        xml += StringUtil::Printf("      <SpinBox class=\"rich_edit_simple rich_edit_simple_border rich_edit_spin\" name=\"cal_min\" width=\"56\" height=\"28\" min_number=\"0\" max_number=\"59\" step=\"1\" value=\"%d\"/>\n", minute);
        if (m_bShowSeconds) {
            xml += "      <Label text=\":\" width=\"8\" height=\"28\" text_align=\"hcenter,vcenter\" normal_text_color=\"text_default\"/>\n";
            xml += StringUtil::Printf("      <SpinBox class=\"rich_edit_simple rich_edit_simple_border rich_edit_spin\" name=\"cal_sec\" width=\"56\" height=\"28\" min_number=\"0\" max_number=\"59\" step=\"1\" value=\"%d\"/>\n", second);
        }
        xml += ("      <Control/>\n"
                  "    </HBox>\n");
    }

    // Bottom button row
    xml += "    <HBox height=\"32\" child_valign=\"center\" child_margin=\"4\">\n";
    if (m_bShowCalendar) {
        xml += "      <Button name=\"cal_today\" text_id=\"STRID_PUBLIC_CALENDAR_TODAY\" width=\"60\" height=\"28\" font=\"system_regular_12\" text_color=\"color_accent\" border_size=\"1\" border_round=\"4,4\" normal_border_color=\"border_control_normal\" hovered_border_color=\"border_btn_hovered\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\"/>\n";
    }
    xml += "      <Control/>\n";
    if (m_bTimeMode) {
        xml += ("      <Button name=\"cal_cancel\" text_id=\"STRID_PUBLIC_STRING_CANCEL\" width=\"60\" height=\"28\" font=\"system_regular_12\" text_color=\"text_muted\" border_size=\"1\" border_round=\"4,4\" normal_border_color=\"border_control_normal\" hovered_border_color=\"border_btn_hovered\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\"/>\n"
                  "      <Button class=\"btn_global_primary\" name=\"cal_ok\" text_id=\"STRID_PUBLIC_STRING_OK\" width=\"60\" height=\"28\" font=\"system_regular_12\"/>\n");
    }
    else {
        xml += "      <Button name=\"cal_clear\" text_id=\"STRID_PUBLIC_CALENDAR_CLEAR\" width=\"60\" height=\"28\" font=\"system_regular_12\" text_color=\"text_muted\" border_size=\"1\" border_round=\"4,4\" normal_border_color=\"border_control_normal\" hovered_border_color=\"border_btn_hovered\" hovered_color=\"bg_btn_hovered\" pressed_color=\"bg_btn_pressed\"/>\n";
    }
    xml += ("    </HBox>\n"
              "  </VBox>\n"
              "</Window>");
    return xml;
}

void CalendarFlyout::AttachDateSelected(const DateSelectedEvent& callback)
{
    if (callback) {
        m_dateSelectedCallbacks.push_back(callback);
    }
}

void CalendarFlyout::AttachDateSelectedEx(const DateSelectedExEvent& callback)
{
    if (callback) {
        m_dateSelectedExCallbacks.push_back(callback);
    }
}

void CalendarFlyout::AttachDateCleared(const DateClearedEvent& callback)
{
    if (callback) {
        m_dateClearedCallbacks.push_back(callback);
    }
}

void CalendarFlyout::OnInitWindow()
{
    BaseClass::OnInitWindow();
    InitControls();
}

void CalendarFlyout::InitControls()
{
    Window* pThisWindow = this;
    if (pThisWindow == nullptr) {
        return;
    }

    // Find the inner controls
    m_pTitleBtn = dynamic_cast<Button*>(pThisWindow->FindControl("cal_title"));
    m_pCalendar = pThisWindow->FindControl("cal_grid");
    Calendar* pCalendar = GetCalendar();

    if (pCalendar != nullptr) {
        // Apply the initial settings
        if (m_mode == 1) {
            pCalendar->SetMode(Calendar::Mode::kRange);
        }
        pCalendar->SetFirstDayOfWeek(m_firstDayOfWeek);
        if (!m_minDate.empty() || !m_maxDate.empty()) {
            pCalendar->SetDateLimit(m_minDate, m_maxDate);
        }
        if (!m_disabledDates.empty()) {
            pCalendar->AddDisabledDates(m_disabledDates);
        }
        if (!m_disabledWeekdays.empty()) {
            pCalendar->SetDisabledWeekdays(m_disabledWeekdays);
        }
        if (m_bHasInitRange && (m_mode == 1)) {
            // Range mode: use the initial range
            pCalendar->SetDateRange(m_initRangeStart, m_initRangeEnd);
            pCalendar->SetDisplayMonth(m_initRangeStart.tm_year + 1900, m_initRangeStart.tm_mon + 1);
        }
        else if (m_bHasInitDate && (m_mode == 0)) {
            // Single mode: use the initial date
            pCalendar->SetDate(m_initDate);
            pCalendar->SetDisplayMonth(m_initDate.tm_year + 1900, m_initDate.tm_mon + 1);
        }
        else {
            pCalendar->GoToToday();
        }

        // Bind the date-changed event
        pCalendar->AttachDateChanged([this](const EventArgs& msg) {
            if (m_bTimeMode) {
                // Time mode: clicking a date only updates the calendar's internal selection state, waiting for the "OK" button to submit everything
                return true;
            }
            // In range mode pEventData points to Calendar::DateRange (full 64-bit start/end values); in single-select mode it is nullptr.
            // This pointer is valid only during synchronous dispatch of this event and must be consumed within the current callback when passed to external callbacks.
            const Calendar::DateRange* pRange = nullptr;
            if ((msg.wParam == 1) && (msg.pEventData != nullptr)) {
                pRange = static_cast<const Calendar::DateRange*>(msg.pEventData);
            }

            // Fire the date-selected callback (two parameters, single mode only)
            std::vector<DateSelectedEvent> callbacks = m_dateSelectedCallbacks;
            for (const DateSelectedEvent& callback : callbacks) {
                callback(msg.wParam, msg.lParam);
            }

            // Fire the date-selected callback (three parameters, carrying the complete 64-bit range)
            std::vector<DateSelectedExEvent> exCallbacks = m_dateSelectedExCallbacks;
            for (const DateSelectedExEvent& callback : exCallbacks) {
                callback(msg.wParam, msg.lParam, pRange);
            }
            Dismiss();
            return true;
        });

        // Bind the view-mode-changed event: when drilling down by clicking the grid in the year/ten-year view (year -> month, ten-year -> year),
        // the title bar must be refreshed as well, otherwise the title keeps the text of the previous view level.
        pCalendar->AttachViewModeChanged([this](const EventArgs&) {
            UpdateTitle();
            return true;
        });

        // Bind the display-period-changed event: paging with the keyboard (PgUp/PgDn), moving the focus across months/years with the arrow keys, and switching with the navigation buttons
        // all change the display period (month/year/ten-year), so the title bar (which shows the current year/month/ten-year range) must be refreshed as well.
        // Handling it through a single event covers every path (including keyboard navigation) and keeps the title in sync with the calendar content.
        pCalendar->AttachDisplayDateChanged([this](const EventArgs&) {
            UpdateTitle();
            return true;
        });

        // Keyboard navigation: initialize the keyboard focus when opening, so that the focus ring appears immediately (prefer the selected date, otherwise today)
        pCalendar->SetInitialFocus();

        // Give the keyboard focus to the Calendar control: defer it until the window has been shown (SetWindowForeground),
        // to avoid the focus being reset, so that the arrow-key/Enter navigation works.
        GlobalManager::Instance().Thread().PostDelayedTask(
            kThreadUI,
            UiBind(this, [this]() {
                Calendar* pCal = GetCalendar();
                if (pCal != nullptr && IsWindow() && (pCal->GetWindow() != nullptr)) {
                    pCal->SetFocus();
                }
            }),
            0);
    }

    // Previous month/next month buttons
    Control* pPrevBtn = pThisWindow->FindControl("cal_prev");
    if (pPrevBtn != nullptr) {
        pPrevBtn->AttachClick([this](const EventArgs&) {
            OnPrevClicked();
            return true;
        });
    }
    Control* pNextBtn = pThisWindow->FindControl("cal_next");
    if (pNextBtn != nullptr) {
        pNextBtn->AttachClick([this](const EventArgs&) {
            OnNextClicked();
            return true;
        });
    }

    // Previous year/next year buttons (switch by year in month view)
    m_pPrevYearBtn = pThisWindow->FindControl("cal_prev_year");
    if (m_pPrevYearBtn != nullptr) {
        m_pPrevYearBtn->AttachClick([this](const EventArgs&) {
            OnPrevYearClicked();
            return true;
        });
    }
    m_pNextYearBtn = pThisWindow->FindControl("cal_next_year");
    if (m_pNextYearBtn != nullptr) {
        m_pNextYearBtn->AttachClick([this](const EventArgs&) {
            OnNextYearClicked();
            return true;
        });
    }

    // Title button click (switch view)
    if (m_pTitleBtn != nullptr) {
        m_pTitleBtn->AttachClick([this](const EventArgs&) {
            OnTitleClicked();
            return true;
        });
    }

    // Today button
    Control* pTodayBtn = pThisWindow->FindControl("cal_today");
    if (pTodayBtn != nullptr) {
        pTodayBtn->AttachClick([this](const EventArgs&) {
            OnTodayClicked();
            return true;
        });
    }

    // Clear button
    Control* pClearBtn = pThisWindow->FindControl("cal_clear");
    if (pClearBtn != nullptr) {
        pClearBtn->AttachClick([this](const EventArgs&) {
            OnClearClicked();
            return true;
        });
    }

    if (m_bTimeMode) {
        // Time selection controls
        m_pHourSpin = dynamic_cast<SpinBox*>(pThisWindow->FindControl("cal_hour"));
        m_pMinSpin = dynamic_cast<SpinBox*>(pThisWindow->FindControl("cal_min"));
        m_pSecSpin = dynamic_cast<SpinBox*>(pThisWindow->FindControl("cal_sec"));
        if (m_pHourSpin != nullptr) {
            m_pHourSpin->SetValue(static_cast<int64_t>(m_initDate.tm_hour));
        }
        if (m_pMinSpin != nullptr) {
            m_pMinSpin->SetValue(static_cast<int64_t>(m_initDate.tm_min));
        }
        if (m_pSecSpin != nullptr) {
            m_pSecSpin->SetValue(static_cast<int64_t>(m_initDate.tm_sec));
        }

        // OK/Cancel buttons
        Control* pOkBtn = pThisWindow->FindControl("cal_ok");
        if (pOkBtn != nullptr) {
            pOkBtn->AttachClick([this](const EventArgs&) {
                OnOkClicked();
                return true;
            });
        }
        Control* pCancelBtn = pThisWindow->FindControl("cal_cancel");
        if (pCancelBtn != nullptr) {
            pCancelBtn->AttachClick([this](const EventArgs&) {
                OnCancelClicked();
                return true;
            });
        }

        // Time-only mode has no Calendar; give keyboard focus to the hour input
        if (GetCalendar() == nullptr) {
            GlobalManager::Instance().Thread().PostDelayedTask(
                kThreadUI,
                UiBind(this, [this]() {
                    if (IsWindow() && (m_pHourSpin != nullptr) && (m_pHourSpin->GetWindow() != nullptr)) {
                        m_pHourSpin->SetFocus();
                    }
                }),
                0);
        }
    }

    UpdateTitle();
}

struct tm CalendarFlyout::ComposeValue() const
{
    struct tm value = m_initDate;
    if (m_bShowCalendar) {
        Calendar* pCalendar = GetCalendar();
        if ((pCalendar != nullptr) && pCalendar->HasSelection()) {
            value = pCalendar->GetDate();
        }
    }
    if (m_bTimeMode) {
        if (m_pHourSpin != nullptr) {
            value.tm_hour = static_cast<int32_t>(m_pHourSpin->GetValue());
        }
        if (m_pMinSpin != nullptr) {
            value.tm_min = static_cast<int32_t>(m_pMinSpin->GetValue());
        }
        if (m_pSecSpin != nullptr) {
            value.tm_sec = static_cast<int32_t>(m_pSecSpin->GetValue());
        }
        else {
            value.tm_sec = 0;
        }
    }
    value.tm_isdst = -1;
    time_t timeValue = std::mktime(&value);
    if (timeValue != (time_t)-1) {
        struct tm normalized = {0, };
#if defined (_WIN32) || defined (_WIN64)
        ::localtime_s(&normalized, &timeValue);
#else
        ::localtime_r(&timeValue, &normalized);
#endif
        value = normalized;
    }
    return value;
}

void CalendarFlyout::OnOkClicked()
{
    struct tm value = ComposeValue();
    std::vector<DateTimeSelectedEvent> callbacks = m_dateTimeSelectedCallbacks;
    for (const DateTimeSelectedEvent& callback : callbacks) {
        callback(value);
    }
    Dismiss();
}

void CalendarFlyout::OnCancelClicked()
{
    Dismiss();
}

void CalendarFlyout::UpdateTitle()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar == nullptr || m_pTitleBtn == nullptr) {
        return;
    }

    int32_t viewMode = pCalendar->GetViewMode();
    int32_t year = pCalendar->GetDisplayYear();
    int32_t month = pCalendar->GetDisplayMonth();

    std::string text;
    if (viewMode == 0) {
        // Month view: yyyy-MM (language-neutral numeric format)
        text = StringUtil::Printf("%04d-%02d", year, month);
    }
    else if (viewMode == 1) {
        // Year view: yyyy
        text = StringUtil::Printf("%04d", year);
    }
    else {
        // Decade view: the grid is 4x3 with 12 cells; the clickable range is startYear..startYear+11,
        // The title must stay consistent with the actual range of the grid
        int32_t startYear = (year / 10) * 10;
        text = StringUtil::Printf("%04d - %04d", startYear, startYear + 11);
    }

    // The title button's "interactive/disabled" state must match the current view level:
    // - Month view / year view: the title is clickable to drill up (month -> year -> decade).
    // - Decade view (viewMode==2): already the coarsest level, so there is no higher view for the title to drill up to,
    //   so the button is set to disabled, using disabled_text_color for a disabled appearance,
    //   to avoid users assuming they can drill up further.
    if (viewMode == 2) {
        m_pTitleBtn->SetEnabled(false);
    }
    else {
        m_pTitleBtn->SetEnabled(true);
    }

    // The "previous year/next year" buttons are shown only in month view: year/decade views can already page through with the left/right arrows,
    // hiding them avoids two sets of arrows with duplicated functions
    const bool bShowYearNav = (viewMode == 0);
    if (m_pPrevYearBtn != nullptr) {
        m_pPrevYearBtn->SetVisible(bShowYearNav);
    }
    if (m_pNextYearBtn != nullptr) {
        m_pNextYearBtn->SetVisible(bShowYearNav);
    }

    m_pTitleBtn->SetText(text);
}

void CalendarFlyout::OnPrevClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->NavigatePrev();
        UpdateTitle();
    }
}

void CalendarFlyout::OnNextClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->NavigateNext();
        UpdateTitle();
    }
}

void CalendarFlyout::OnPrevYearClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar == nullptr) {
        return;
    }
    // Month view: keep the month unchanged and switch only the year; year/decade view: page through
    if (pCalendar->GetViewMode() == 0) {
        pCalendar->SetDisplayMonth(pCalendar->GetDisplayYear() - 1, pCalendar->GetDisplayMonth());
    }
    else {
        pCalendar->NavigatePrev();
    }
    UpdateTitle();
}

void CalendarFlyout::OnNextYearClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar == nullptr) {
        return;
    }
    if (pCalendar->GetViewMode() == 0) {
        pCalendar->SetDisplayMonth(pCalendar->GetDisplayYear() + 1, pCalendar->GetDisplayMonth());
    }
    else {
        pCalendar->NavigateNext();
    }
    UpdateTitle();
}

void CalendarFlyout::OnTitleClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        int32_t mode = pCalendar->GetViewMode();
        if (mode == 0) {
            pCalendar->SetViewMode(1); // month -> year (drill up one level, coarser granularity)
        }
        else if (mode == 1) {
            pCalendar->SetViewMode(2); // year -> ten-year (drill up one level, coarser granularity)
        }
        else {
            // The ten-year view is already the coarsest level and the title has nothing left to drill up to, so it stays unchanged.
            // (Unlike the old implementation it no longer jumps back to the month view, which avoided the direction confusion of skipping the year view.)
        }
        // The title refresh is handled uniformly by the AttachViewModeChanged callback (triggered by SetViewMode), so there is no need to call it again here.
    }
}

void CalendarFlyout::OnTodayClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        // Only navigate to the current month; do not commit a date and do not close the flyout.
        // Committing a date is still done by clicking the grid (single mode) or by the "OK" button, which avoids committing "today" and closing on a single misclick.
        pCalendar->GoToToday();
        UpdateTitle();
    }
}

void CalendarFlyout::OnClearClicked()
{
    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        pCalendar->ClearSelection();
    }
    // Fire the clear callback
    std::vector<DateClearedEvent> callbacks = m_dateClearedCallbacks;
    for (const DateClearedEvent& callback : callbacks) {
        callback();
    }
    Dismiss();
}

Calendar* CalendarFlyout::GetCalendar() const
{
    if (m_pCalendar == nullptr) {
        return nullptr;
    }
    return dynamic_cast<Calendar*>(m_pCalendar);
}

LRESULT CalendarFlyout::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    // When a time input (SpinBox) has focus, keys are handled by the input itself:
    // Up/Down adjust hour/minute/second and Left/Right move the cursor; these must not be hijacked by the calendar navigation logic below
    // (especially noticeable in date+time mode when the flyout also contains a calendar).
    if (m_bTimeMode) {
        Control* pFocus = GetFocusControl();
        if ((pFocus != nullptr) && ((pFocus == m_pHourSpin) || (pFocus == m_pMinSpin) || (pFocus == m_pSecSpin))) {
            if ((vkCode == kVK_UP) || (vkCode == kVK_DOWN)) {
                dynamic_cast<SpinBox*>(pFocus)->AdjustTextNumber((vkCode == kVK_UP) ? 1 : -1);
                bHandled = true;
                return 0;
            }
            return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
        }
    }

    Calendar* pCalendar = GetCalendar();
    if (pCalendar != nullptr) {
        bool bHandledLocal = false;
        switch (vkCode) {
        case kVK_LEFT:
        case kVK_RIGHT:
        case kVK_UP:
        case kVK_DOWN:
        case kVK_PRIOR: //PageUp
        case kVK_NEXT:  //PageDown
        case kVK_HOME:  // Home: jump to the start of the period
        case kVK_END:   // End: jump to the end of the period
            // Arrow keys / paging / Home / End: always navigate the calendar (the buttons do not use these keys, so there is no conflict)
            bHandledLocal = HandleCalendarKey(pCalendar, vkCode, modifierKey);
            break;
        case kVK_RETURN:
        case kVK_SPACE:
            // Enter / Space: used to select / drill down only when the calendar itself has the focus;
            // if the focus is on a button, let the base class activate the button, to avoid a double response.
            if (GetFocusControl() == pCalendar) {
                bHandledLocal = HandleCalendarKey(pCalendar, vkCode, modifierKey);
            }
            break;
        default:
            break;
        }
        if (bHandledLocal) {
            bHandled = true;
            return 0;
        }
    }
    // All other keys (including Esc, which closes the flyout) are handled by the base class
    return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

bool CalendarFlyout::HandleCalendarKey(Calendar* pCalendar, VirtualKeyCode vkCode, uint32_t modifierKey)
{
    if (pCalendar == nullptr) {
        return false;
    }
    EventArgs keyMsg;
    keyMsg.eventType = kEventKeyDown;
    keyMsg.vkCode = vkCode;
    keyMsg.modifierKey = modifierKey;
    keyMsg.SetSender(pCalendar); // The flyout may be closed and the Calendar destroyed after SetDate, so IsSenderExpired relies on this
    return pCalendar->HandleKeyDown(keyMsg);
}

} // namespace ui
