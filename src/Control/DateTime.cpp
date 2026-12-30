#include "dui/Control/DateTime.h"
#include "dui/Core/Window.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Control/CalendarFlyout.h"
#include "dui/Control/Calendar.h"
#include <sstream>
#include <iomanip>
#include <memory>

#include "dui/Control/DateTimeWnd.h"

namespace ui
{
DateTime::DateTime(Window* pWindow):
    LabelTemplate<HBox>(pWindow),
    m_dateTime({0,}),
    m_pDateWindow(nullptr),
    m_pCalendarFlyout(nullptr),
    m_bSuppressCalendarReopen(false),
    m_firstDayOfWeek(1),
    m_bShowSeconds(true),
    m_editFormat(EditFormat::kDateCalendar),
    m_dateSeparator('-')
{
    //Set the default attributes
    SetAttribute("border_size", "1");
    SetAttribute("border_color", "border_richedit_normal");
    SetAttribute("text_align", "vcenter");
    SetAttribute("text_padding", "2,0,0,0");
    SetAttribute("padding", "1,1,1,1");
    SetAttribute("spin_class", "rich_edit_spin_box,rich_edit_spin_btn_up,rich_edit_spin_btn_down");

    //Keyboard focus feedback for interactive controls: the focus box is shown by default (drawn only after keyboard interaction, not mouse interaction)
    SetShowFocusedRect(true);
}

DateTime::~DateTime()
{
    //Close the calendar popup before the control is destroyed, so popup callbacks do not access the freed this
    if (m_pCalendarFlyout != nullptr) {
        m_pCalendarFlyout->Dismiss();
        m_pCalendarFlyout = nullptr;
    }
    //Release any lingering DateTimeWnd object (for example when the control is destroyed while editing has not finished),
    //to avoid object leaks and dangling references. m_pDateWindow is a non-owning weak observer, so move ownership into
    //an RAII guard before clearing it.
    std::unique_ptr<DateTimeWnd> pWnd(m_pDateWindow.get());
    m_pDateWindow = nullptr;
}

std::string DateTime::GetType() const { return DUI_CTR_DATETIME; }

void DateTime::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    //dui does not support variable expansion in attribute values
    const std::string& strValue = strValue2;
    if (strName == "format") {
        SetStringFormat(strValue);
    }
    else if (strName == "edit_format") {
        if (strValue == "date_calendar") {
            SetEditFormat(EditFormat::kDateCalendar);
        }
        else if (strValue == "date_up_down") {
            SetEditFormat(EditFormat::kDateUpDown);
        }
        else if (strValue == "date_time_up_down") {
            SetEditFormat(EditFormat::kDateTimeUpDown);
        }
        else if (strValue == "date_minute_up_down") {
            SetEditFormat(EditFormat::kDateMinuteUpDown);
        }
        else if (strValue == "time_up_down") {
            SetEditFormat(EditFormat::kTimeUpDown);
        }
        else if (strValue == "minute_up_down") {
            SetEditFormat(EditFormat::kMinuteUpDown);
        }
        else if (strValue == "date_time_calendar") {
            SetEditFormat(EditFormat::kDateTimeCalendar);
        }
        else if (strValue == "time_calendar") {
            SetEditFormat(EditFormat::kTimeCalendar);
        }
        else {
            ASSERT(0);
        }
    }
    else if (strName == "spin_class") {
        SetSpinClass(strValue);
    }
    else if (strName == "min_date") {
        m_minDate = strValue;
        if (m_pCalendarFlyout != nullptr) {
            m_pCalendarFlyout->SetDateLimit(m_minDate.c_str(), m_maxDate.c_str());
        }
    }
    else if (strName == "max_date") {
        m_maxDate = strValue;
        if (m_pCalendarFlyout != nullptr) {
            m_pCalendarFlyout->SetDateLimit(m_minDate.c_str(), m_maxDate.c_str());
        }
    }
    else if (strName == "disabled_dates") {
        SetDisabledDates(strValue);
    }
    else if (strName == "disabled_weekdays") {
        SetDisabledWeekdays(strValue);
    }
    else if (strName == "first_day_of_week") {
        if ((strValue == "sunday") || (strValue == "0")) {
            SetFirstDayOfWeek(0);
        }
        else if ((strValue == "monday") || (strValue == "1")) {
            SetFirstDayOfWeek(1);
        }
        else {
            int32_t dayOfWeek = StringUtil::StringToInt32(strValue);
            if ((dayOfWeek >= 0) && (dayOfWeek <= 6)) {
                SetFirstDayOfWeek(dayOfWeek);
            }
        }
    }
    else if (strName == "show_seconds") {
        SetShowSeconds(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "current_time") {
        //Initialize to the current local time for convenience: there is no need to call InitLocalTime() manually
        //Enabled when the value is "true" or "1" (dui has no StringUtil::IsValueTrue)
        if ((strValue == "true") || (strValue == "1")) {
            InitLocalTime();
        }
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void DateTime::InitLocalTime()
{
    time_t timeNow = std::time(nullptr);
    struct tm dateTime = {0, };
#if defined (_WIN32) || defined (_WIN64)
    ::localtime_s(&dateTime, &timeNow);
#else
    ::localtime_r(&timeNow, &dateTime);
#endif
    SetDateTime(dateTime);
}

void DateTime::ClearTime()
{
    struct tm dateTime = { 0, };
    SetDateTime(dateTime);
}

void DateTime::ResetCalendarFlyoutState()
{
    m_bSuppressCalendarReopen = false;
}

void DateTime::CloseCalendarFlyout()
{
    if (m_pCalendarFlyout != nullptr) {
        //Close the flyout (the internal close callback clears m_pCalendarFlyout)
        m_pCalendarFlyout->Dismiss();
    }
}

const struct tm& DateTime::GetDateTime() const
{
    return m_dateTime;
}

void DateTime::SetDateTime(const struct tm& dateTime)
{
    if (!IsEqual(m_dateTime, dateTime)) {
        m_dateTime = dateTime;

        //Update the display text
        SetText(GetDateTimeString());
        //Fire the value-changed event
        SendEvent(kEventValueChanged);
    }
}

std::string DateTime::GetDateTimeString() const
{
    std::string dateTime;
    if (IsValidDateTime()) {
        struct tm tmSystemDate = m_dateTime;
#ifdef DUI_UNICODE
        std::wstringstream ss;
#else
        std::stringstream ss;
#endif
        ss << std::put_time(&tmSystemDate, GetStringFormat().c_str());
        dateTime = ss.str();
    }
    return dateTime;
}

bool DateTime::SetDateTimeString(const std::string& dateTime)
{
    bool bRet = false;
    std::string sFormat = GetStringFormat();
    ASSERT(!sFormat.empty());
    struct tm t = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
#ifdef DUI_UNICODE
    std::wistringstream ss(dateTime);
#else
    std::istringstream ss(dateTime);
#endif
    ss >> std::get_time(&t, sFormat.c_str());
    if (ss.fail()) {
        //If that fails, detect the separator between year, month and day automatically
        if (dateTime.find('-') != std::string::npos) {
            StringUtil::ReplaceAll("/", "-", sFormat);
#ifdef DUI_UNICODE
            std::wistringstream ss2(dateTime);
#else
            std::istringstream ss2(dateTime);
#endif
            ss2 >> std::get_time(&t, sFormat.c_str());
            if (!ss2.fail()) {
                m_dateTime = t;
                bRet = true;
                m_dateSeparator = '-';
            }
        }
        else if (dateTime.find('/') != std::string::npos) {
            StringUtil::ReplaceAll("-", "/", sFormat);
#ifdef DUI_UNICODE
            std::wistringstream ss2(dateTime);
#else
            std::istringstream ss2(dateTime);
#endif
            ss2 >> std::get_time(&t, sFormat.c_str());
            if (!ss2.fail()) {
                m_dateTime = t;
                bRet = true;
                m_dateSeparator = '/';
            }
        }
    }
    else {
        m_dateTime = t;
        bRet = true;
    }
    if (bRet) {
        //If the text contains no date part, update it to today's value; otherwise editing treats it as an invalid date
        time_t timeNow = std::time(nullptr);
        struct tm tmTime = { 0, };
#if defined (_WIN32) || defined (_WIN64)
        ::localtime_s(&tmTime, &timeNow);
#else
        ::localtime_r(&timeNow, &tmTime);
#endif
        if (m_dateTime.tm_year < 0) {
            m_dateTime.tm_year = tmTime.tm_year;
        }        
        if (m_dateTime.tm_mon < 0) {
            m_dateTime.tm_mon = tmTime.tm_mon;
        }
        if (m_dateTime.tm_mday < 0) {
            m_dateTime.tm_mday = tmTime.tm_mday;
        }
        if (m_dateTime.tm_hour < 0) {
            m_dateTime.tm_hour = tmTime.tm_hour;
        }
        if (m_dateTime.tm_min < 0) {
            m_dateTime.tm_min = tmTime.tm_min;
        }
        if (m_dateTime.tm_sec < 0) {
            m_dateTime.tm_sec = tmTime.tm_sec;
        }
        time_t timeValue = std::mktime(&m_dateTime);
        ASSERT(timeValue != 0);
        if (timeValue != 0) {
#if defined (_WIN32) || defined (_WIN64)
            ::localtime_s(&m_dateTime, &timeValue);
#else
            ::localtime_r(&timeValue, &m_dateTime);
#endif
        }
    }
    ASSERT(bRet);
    return bRet;
}

bool DateTime::IsEqual(const struct tm& a, const struct tm& b) const
{
    if (a.tm_sec == b.tm_sec   &&
        a.tm_min == b.tm_min   &&
        a.tm_hour == b.tm_hour &&
        a.tm_mday == b.tm_mday &&
        a.tm_mon == b.tm_mon   &&
        a.tm_year == b.tm_year &&
        a.tm_wday == b.tm_wday &&
        a.tm_yday == b.tm_yday &&
        a.tm_isdst == b.tm_isdst) {
        return true;
    }
    return false;
}

bool DateTime::IsValidDateTime() const
{
    const struct tm& a = m_dateTime;
    if (a.tm_sec == 0  &&
        a.tm_min == 0  &&
        a.tm_hour == 0 &&
        a.tm_mday == 0 &&
        a.tm_mon == 0  &&
        a.tm_year == 0 &&
        a.tm_wday == 0 &&
        a.tm_yday == 0 &&
        a.tm_isdst == 0) {
        return false;
    }
    return true;
}

void DateTime::SetStringFormat(const std::string& sFormat)
{
    if (!IsInited()) {
        m_sFormat = sFormat;
    }
    else if (m_sFormat != sFormat) {
        m_sFormat = sFormat;

        //Update the display text
        SetText(GetDateTimeString());
        //Fire the value-changed event
        SendEvent(kEventValueChanged);
    }
}

std::string DateTime::GetStringFormat() const
{
    std::string sFormat = m_sFormat.c_str();
    if (sFormat.empty()) {
        EditFormat editFormat = GetEditFormat();
        switch (editFormat) {
        case EditFormat::kDateCalendar:
        case EditFormat::kDateUpDown:
            sFormat = "%Y-%m-%d";
            break;
        case EditFormat::kDateTimeUpDown:
            sFormat = "%Y-%m-%d %H:%M:%S";
            break;
        case EditFormat::kDateMinuteUpDown:
            sFormat = "%Y-%m-%d %H:%M";
            break;
        case EditFormat::kTimeUpDown:
            sFormat = "%H:%M:%S";
            break;
        case EditFormat::kMinuteUpDown:
            sFormat = "%H:%M";
            break;
        case EditFormat::kDateTimeCalendar:
            sFormat = m_bShowSeconds ? "%Y-%m-%d %H:%M:%S" : "%Y-%m-%d %H:%M";
            break;
        case EditFormat::kTimeCalendar:
            sFormat = m_bShowSeconds ? "%H:%M:%S" : "%H:%M";
            break;
        default:
            sFormat = "%Y-%m-%d";
            break;
        }
        if (m_dateSeparator != '-') {
            std::string separator;
            separator = m_dateSeparator;
            StringUtil::ReplaceAll("-", separator, sFormat);
        }        
    }
    return sFormat;
}

void DateTime::SetEditFormat(EditFormat editFormat)
{
    if (!IsInited()) {
        m_editFormat = editFormat;
    }
    else if (m_editFormat != editFormat) {
        std::string oldFormat = GetStringFormat();
        m_editFormat = editFormat;
        if (oldFormat != GetStringFormat()) {
            //Update the display text
            SetText(GetDateTimeString());
            //Fire the value-changed event
            SendEvent(kEventValueChanged);
        }
    }
}

DateTime::EditFormat DateTime::GetEditFormat() const
{
    return m_editFormat;
}

std::string::value_type DateTime::GetDateSeparator() const
{
    return m_dateSeparator;
}

void DateTime::UpdateEditWndPos()
{
    if (m_pDateWindow != nullptr) {
        m_pDateWindow->UpdateWndPos();
    }
}

void DateTime::HandleEvent(const EventArgs& msg)
{
    if (IsDisabledEvents(msg)) {
        //Mouse and keyboard messages are forwarded to the parent while the control is disabled
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }
    if ((msg.eventType == kEventSetCursor)) {
        SetCursor(CursorType::kCursorIBeam);
        return;
    }
    else if (msg.eventType == kEventWindowSize) {
        if (m_pDateWindow != nullptr || m_pCalendarFlyout != nullptr) {
            return;
        }
    }
    else if (msg.eventType == kEventScrollPosChanged) {
        if (m_pDateWindow != nullptr || m_pCalendarFlyout != nullptr) {
            return;
        }
    }
    else if (msg.eventType == kEventSetFocus) {
        if (m_pDateWindow != nullptr || m_pCalendarFlyout != nullptr) {
            return;
        }
        if (m_bSuppressCalendarReopen) {
            //The calendar flyout just closed, so the SetFocus triggered by focus restoration must not reopen it
            //(several SetFocus messages may arrive in a row; the flag is cleared only on KillFocus/MouseButtonDown)
            return;
        }
        if (GetWindow() != nullptr) {
            //The control may have just been created and shown while layout is still pending (UpdateWindow does not trigger WM_PAINT for layered windows):
            //Perform layout synchronously here to ensure the control position is finalized, otherwise the edit window/calendar popup first appears
            //at the wrong position (such as the top-left corner of the window) and then jumps to the correct position, causing visible flicker
            GetWindow()->UpdateLayoutNow();
        }
        if (IsFocused() && IsEnabled()) {
            if (IsCalendarEditFormat()) {
                OpenCalendarFlyout();
            }
            else {
                //Other formats use the unified DateTimeWnd implementation
                auto pWnd = std::make_unique<DateTimeWnd>(this);
                if (pWnd->Init(this)) {
                    pWnd->ShowWindow();
                    //m_pDateWindow is a non-owning weak observer; this control takes ownership until EndEditDateTime/destruction.
                    m_pDateWindow = pWnd.release();
                }
                else {
                    m_pDateWindow = nullptr;
                }
            }
        }
    }
    else if (msg.eventType == kEventKillFocus) {
        m_bSuppressCalendarReopen = false;
        Invalidate();
    }
    else if ((msg.eventType == kEventMouseButtonDown) ||
             (msg.eventType == kEventMouseDoubleClick) ||
             (msg.eventType == kEventMouseRButtonDown)) {
        if (GetWindow() != nullptr) {
            GetWindow()->ReleaseCapture();
        }
        //The user clicked explicitly, so the suppress flag is cleared
        m_bSuppressCalendarReopen = false;
        if (IsFocused() && IsEnabled() && (m_pDateWindow == nullptr) && (m_pCalendarFlyout == nullptr)) {
            if (IsCalendarEditFormat()) {
                OpenCalendarFlyout();
            }
            else {
                //Other formats use the unified DateTimeWnd implementation
                auto pWnd = std::make_unique<DateTimeWnd>(this);
                if (pWnd->Init(this)) {
                    pWnd->ShowWindow();
                    //m_pDateWindow is a non-owning weak observer; this control takes ownership until EndEditDateTime/destruction.
                    m_pDateWindow = pWnd.release();
                }
                else {
                    m_pDateWindow = nullptr;
                }
            }
        }
    }
    else if (msg.eventType == kEventMouseMove) {
        return;
    }
    else if (msg.eventType == kEventMouseButtonUp) {
        return;
    }
    else if (msg.eventType == kEventContextMenu) {
        return;
    }
    else if (msg.eventType == kEventMouseEnter) {
        return;
    }
    else if (msg.eventType == kEventMouseLeave) {
        return;
    }
    else {
        BaseClass::HandleEvent(msg);
    }
}

void DateTime::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    if (!IsValidDateTime()) {
        std::string text = GetText();
        //Convert the displayed text content into the date time format
        if (!text.empty()) {
            SetDateTimeString(text);
        }
    }
}

void DateTime::SetSpinClass(const std::string& spinClass)
{
    m_spinClass = spinClass;
}

std::string DateTime::GetSpinClass() const
{
    return m_spinClass.c_str();
}

void DateTime::SetDateLimit(const std::string& minDate, const std::string& maxDate)
{
    m_minDate = minDate;
    m_maxDate = maxDate;
    if (m_pCalendarFlyout != nullptr) {
        m_pCalendarFlyout->SetDateLimit(minDate, maxDate);
    }
}

std::string DateTime::GetMinDate() const
{
    return m_minDate.c_str();
}

std::string DateTime::GetMaxDate() const
{
    return m_maxDate.c_str();
}

void DateTime::SetDisabledDates(const std::string& disabledDates)
{
    m_disabledDates = disabledDates;
    if (m_pCalendarFlyout != nullptr) {
        m_pCalendarFlyout->SetDisabledDates(disabledDates);
    }
}

std::string DateTime::GetDisabledDates() const
{
    return m_disabledDates.c_str();
}

void DateTime::SetDisabledWeekdays(const std::string& disabledWeekdays)
{
    m_disabledWeekdays = disabledWeekdays;
    if (m_pCalendarFlyout != nullptr) {
        m_pCalendarFlyout->SetDisabledWeekdays(disabledWeekdays);
    }
}

std::string DateTime::GetDisabledWeekdays() const
{
    return m_disabledWeekdays.c_str();
}

void DateTime::SetFirstDayOfWeek(int32_t dayOfWeek)
{
    if ((dayOfWeek < 0) || (dayOfWeek > 6)) {
        return;
    }
    m_firstDayOfWeek = dayOfWeek;
    if (m_pCalendarFlyout != nullptr) {
        m_pCalendarFlyout->SetFirstDayOfWeek(dayOfWeek);
    }
}

int32_t DateTime::GetFirstDayOfWeek() const
{
    return m_firstDayOfWeek;
}

void DateTime::SetShowSeconds(bool bShow)
{
    if (m_bShowSeconds == bShow) {
        return;
    }
    m_bShowSeconds = bShow;
    if (!IsInited()) {
        return;
    }
    //An explicitly set format takes precedence and is not affected by show_seconds
    if (!m_sFormat.empty()) {
        return;
    }
    if (IsCalendarTimeFormat()) {
        //Update the displayed text
        SetText(GetDateTimeString());
        //Fire the change event
        SendEvent(kEventValueChanged);
    }
}

bool DateTime::IsShowSeconds() const
{
    return m_bShowSeconds;
}

bool DateTime::IsCalendarEditFormat() const
{
    const EditFormat editFormat = GetEditFormat();
    return (editFormat == EditFormat::kDateCalendar) ||
           (editFormat == EditFormat::kDateTimeCalendar) ||
           (editFormat == EditFormat::kTimeCalendar);
}

bool DateTime::IsCalendarTimeFormat() const
{
    const EditFormat editFormat = GetEditFormat();
    return (editFormat == EditFormat::kDateTimeCalendar) ||
           (editFormat == EditFormat::kTimeCalendar);
}

void DateTime::OpenCalendarFlyout()
{
    CalendarFlyout* pFlyout = new CalendarFlyout(GetWindow());
    m_pCalendarFlyout = pFlyout;
    //Popup callbacks may fire after the control is destroyed; use a weak flag to protect this
    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();

    if (IsCalendarTimeFormat()) {
        //Time mode: calendar (optional) + hour:minute[:second]; "OK" commits everything at once
        pFlyout->SetTimeMode(GetEditFormat() == EditFormat::kDateTimeCalendar, m_bShowSeconds);
        pFlyout->AttachDateTimeSelected([this, weakFlag](const struct tm& dateTime) {
            if (weakFlag.expired()) {
                return;
            }
            SetDateTime(dateTime);
        });
    }
    else {
        //Legacy date_calendar: clicking a date commits and closes immediately
        pFlyout->AttachDateSelected([this, weakFlag](WPARAM wParam, LPARAM lParam) {
            if (weakFlag.expired()) {
                return;
            }
            if (wParam == 0) {
                time_t t = (time_t)lParam;
                struct tm date = Calendar::TimeTToDate(t);
                SetDateTime(date);
            }
        });
        pFlyout->AttachDateCleared([this, weakFlag]() {
            if (weakFlag.expired()) {
                return;
            }
            ClearTime();
        });
    }

    pFlyout->SetDateLimit(m_minDate.c_str(), m_maxDate.c_str());
    pFlyout->SetDisabledDates(m_disabledDates.c_str());
    pFlyout->SetDisabledWeekdays(m_disabledWeekdays.c_str());
    pFlyout->SetFirstDayOfWeek(m_firstDayOfWeek);
    pFlyout->AttachClosed([this, weakFlag](ui::Flyout::CloseReason reason) {
        if (weakFlag.expired()) {
            return true;
        }
        m_pCalendarFlyout = nullptr;
        //After the popup closes, focus returning to this control triggers SetFocus; suppress reopening
        m_bSuppressCalendarReopen = true;
        if (reason == ui::Flyout::CloseReason::kEscape) {
            //Closed by pressing ESC: cancel editing
            SendEvent(kEventEsc);
        }
        else if (reason == ui::Flyout::CloseReason::kManual) {
            //Closed by confirmation (selecting date/time or clicking OK): apply the edit result
            SendEvent(kEventReturn);
        }
        return true;
    });

    struct tm initDate = IsValidDateTime() ? m_dateTime : Calendar::GetToday();
    if (!pFlyout->ShowAt(this, initDate, ui::Flyout::Placement::Bottom)) {
        //On creation failure ShowAt destroys the object internally; set it to null to avoid a dangling pointer
        m_pCalendarFlyout = nullptr;
    }
}

void DateTime::SendEventMsg(const EventArgs& msg)
{
    if ((msg.GetSender() == this) && (msg.eventType == kEventKillFocus)) {
        Control* pNewFocus = (Control*)msg.wParam;
        if ((pNewFocus != nullptr) && (GetItemIndex(pNewFocus) != Box::InvalidIndex)) {
            //Focus moved to a child control; no KillFocus event is sent
            return;
        }
    }
    BaseClass::SendEventMsg(msg);
}

void DateTime::EndEditDateTime()
{
    //When editing ends, the DateTimeWnd object must be reset and released:
    //DateTimeWnd is only held via a weak reference in m_pDateWindow; without resetting it, m_pDateWindow stays non-null,
    //causing subsequent click handling to hit the "m_pDateWindow != nullptr, return directly" branch in HandleEvent,
    //so editing can never be re-entered (after editing once, clicking can no longer edit the date).
    //Move ownership into a local guard and clear the non-owning observer before dispatching kEventKillFocus: listeners may destroy this control during the event,
    //so no members of this may be accessed after dispatch; the guard releases the window after the event returns.
    std::unique_ptr<DateTimeWnd> pWnd(m_pDateWindow.get());
    m_pDateWindow = nullptr;
    SendEvent(kEventKillFocus);
}

void DateTime::CancelEditDateTime()
{
    if (m_pDateWindow != nullptr) {
        //Mark as cancelled: DateTimeWnd discards the edit result when editing ends
        m_pDateWindow->CancelEdit();
    }
    m_bSuppressCalendarReopen = true;
}

UiSize DateTime::EstimateText(UiSize szAvailable)
{
    //When no date is set (the display text is empty), estimate with a sample string as wide as the date format,
    //so that a width/height of auto is not estimated as 0 and the control does not collapse;
    //When a date is set, estimate with the real date text directly.
    std::string text = GetText();
    UiSize size;
    if (text.empty()) {
        std::string sample = GetSampleDateTimeString();
        if (!sample.empty()) {
            size = BaseClass::EstimateTextWith(sample, szAvailable);
        }
        else {
            size = BaseClass::EstimateText(szAvailable);
        }
    }
    else {
        size = BaseClass::EstimateText(szAvailable);
    }

    //When Spin is supported (spin_class is not empty), reserve the width occupied by the Spin button container,
    //so a DateTime with width set to auto also leaves room for the Spin in edit mode,
    //avoiding the Spin being squeezed or clipped when entering edit mode.
    if (!IsCalendarEditFormat()) {
        std::string spinClass = GetSpinClass();
        if (!spinClass.empty()) {
            int32_t nSpinWidth = GetSpinBoxWidth(spinClass);
            if (nSpinWidth > 0) {
                size.cx += nSpinWidth;
            }
        }
    }
    return size;
}

int32_t DateTime::GetSpinBoxWidth(const std::string& spinClass) const
{
    //spin_class format: "spin container class, up button class, down button class"; take the width of the first segment (the container)
    std::vector<std::string> classNames = StringUtil::Split(spinClass, ",");
    if (classNames.empty()) {
        return 0;
    }
    std::string spinBoxClass = classNames.front();
    StringUtil::Trim(spinBoxClass);
    if (spinBoxClass.empty()) {
        return 0;
    }

    //Parse the width attribute of the spin container class (same as Control::SetClass: look up the global class first, then the window class)
    std::string classAttributes = GlobalManager::Instance().GetClassAttributes(spinBoxClass);
    if (classAttributes.empty() && (GetWindow() != nullptr)) {
        classAttributes = GetWindow()->GetClassAttributes(spinBoxClass);
    }
    if (classAttributes.empty()) {
        return 0;
    }

    //dui's ParseAttributeList takes the quote character and returns void
    std::vector<std::pair<std::string, std::string>> attributeList;
    AttributeUtil::ParseAttributeList(classAttributes, '"', attributeList);
    if (attributeList.empty()) {
        AttributeUtil::ParseAttributeList(classAttributes, '\'', attributeList);
    }
    if (attributeList.empty()) {
        return 0;
    }

    int32_t nWidth = 0;
    for (const auto& attr : attributeList) {
        if (attr.first == "width") {
            std::string value = attr.second;
            StringUtil::Trim(value);
            //only a fixed pixel width is supported; auto / percentage / stretch cannot be determined statically while estimating, so they are ignored
            if (!value.empty() && (value != "auto") &&
                (value.find("%") == std::string::npos) &&
                (value.find("stretch") == std::string::npos)) {
                int32_t nRawWidth = StringUtil::StringToInt32(value);
                if (nRawWidth > 0) {
                    nWidth = Dpi().GetScaleInt(nRawWidth);
                }
            }
            break;  //Stop once the width attribute is found (whether or not it is usable)
        }
    }
    return nWidth;
}

std::string DateTime::GetSampleDateTimeString() const
{
    //use a fixed date (2000-01-01 00:00:00) to generate a sample string as wide as a real date,
    //It is used only for the size estimate and never becomes the actual display text.
    struct tm t = { 0, };
    t.tm_year = 100;   //Year 2000
    t.tm_mon  = 0;     //January
    t.tm_mday = 1;
    t.tm_hour = 0;
    t.tm_min  = 0;
    t.tm_sec  = 0;
    t.tm_wday = 6;     //2000-01-01 is a Saturday (used only by %a/%A/%w and similar formats)
    t.tm_yday = 0;
    t.tm_isdst = -1;   //Let mktime determine daylight saving time automatically
    std::string sFormat = GetStringFormat();
    if (sFormat.empty()) {
        return std::string();
    }
#ifdef DUI_UNICODE
    std::wstringstream ss;
#else
    std::stringstream ss;
#endif
    ss << std::put_time(&t, sFormat.c_str());
    return ss.str();
}

}//namespace ui
