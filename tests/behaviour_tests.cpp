// Catch2 regression coverage for the framework paths the suite never reached:
// event dispatch, the weak-reference machinery, the Box control tree, the layout
// engine, and point hit-testing.
//
// Control construction and destruction reach GlobalManager -- its ASSERT in
// ImageManager::RemoveDelayPaintData checks the UI thread id, which only Startup
// records -- so each group runs inside one Startup/Shutdown pair through the RAII
// guard below. No window is created and nothing is rendered.
//
// Each group is selected by its Catch2 tag in tests/CMakeLists.txt so one failed
// group cannot hide the results of the others.

#include "dui/Core/Box.h"
#include "dui/Control/ListCtrlReportView.h"
#include "dui/Control/ListCtrlIconView.h"
#include "dui/Control/ListCtrlListView.h"
#include "dui/Box/ListBox.h"
#include "dui/Box/ListBoxItem.h"
#include "dui/Box/VirtualListBox.h"
#include "dui/Control/CheckBox.h"
#include "dui/Control/CircleProgress.h"
#include "dui/Control/Combo.h"
#include "dui/Control/ComboButton.h"
#include "dui/Control/DateTime.h"
#include "dui/Control/DirectoryTree.h"
#include "dui/Control/Label.h"
#include "dui/Control/ListCtrl.h"
#include "dui/Control/ListCtrlHeaderItem.h"
#include "dui/Control/Progress.h"
#include "dui/Control/PropertyGrid.h"
#include "dui/Control/RichEdit2.h"
#include "dui/Control/TreeGrid.h"
#include "dui/Control/TreeView.h"
#include "dui/Core/Accessibility.h"
#include "dui/Core/CursorManager.h"
#include "dui/Core/ThreadMessage.h"
#include "dui/Core/ToolTip.h"
#include "dui/Image/StateImage.h"
#include "dui/RenderSkia/RenderFactory_Skia.h"
#include "dui/Core/Control.h"
#include "dui/Core/ControlFinder.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Core/EventArgs.h"
#include "dui/Core/FullscreenBox.h"
#include "dui/Core/Shadow.h"
#include "dui/Core/WindowRoot.h"
#include "dui/Box/XmlBox.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/ResourceParam.h"
#include "dui/Core/Window.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Core/UiPoint.h"
#include "dui/Core/UiRect.h"
#include "dui/Core/UiSize.h"
#include "dui/Layout/GridLayout.h"
#include "dui/Layout/HLayout.h"
#include "dui/Layout/VLayout.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/SystemNotification.h"

#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#define DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value) (value)
#define DUI_TEST_SOURCE_ROOT_TEXT(value) DUI_TEST_SOURCE_ROOT_TEXT_IMPL(value)

namespace {

/// Stands in for anything that owns callbacks or controls: it can hand out a weak
/// flag, and freeing it is what expires every handle taken from it.
class LifetimeOwner final : public ui::SupportWeakCallback
{
};

/// A Control that reports its own destruction, so a test can tell "detached" apart
/// from "deleted".
class TrackedControl final : public ui::Control
{
public:
    explicit TrackedControl(int* destructions, const char* name = nullptr)
        : Control(nullptr), m_destructions(destructions)
    {
        if (name != nullptr) {
            SetName(name);
        }
    }

    ~TrackedControl() override { ++*m_destructions; }

    std::string GetType() const override { return "TrackedControl"; }

private:
    int* m_destructions;
};

/// A tree node that reports its destruction so reorder tests can prove ownership
/// stays with the TreeView.
class TrackedTreeNode final : public ui::TreeNode
{
public:
    explicit TrackedTreeNode(int* destructions)
        : TreeNode(nullptr), m_destructions(destructions) {}
    ~TrackedTreeNode() override { ++*m_destructions; }

private:
    int* m_destructions;
};

/// A layout that reports its destruction so owner transfer tests can count it.
class TrackedLayout final : public ui::VLayout
{
public:
    explicit TrackedLayout(int* destructions) : m_destructions(destructions) {}
    ~TrackedLayout() override { ++*m_destructions; }

private:
    int* m_destructions;
};

/// An object that owns an EventSource, so a test can free the source from inside
/// one of its own callbacks.
struct SourceOwner
{
    ui::EventSource source;
};

/// The owner of a bound weak callback, for the UiBind case.
class BoundTarget final : public ui::SupportWeakCallback
{
public:
    int Add(int32_t value)
    {
        ++m_nCalls;
        return value + m_nOffset;
    }

    int m_nCalls = 0;
    int m_nOffset = 1;
};

/// A child control with an explicit size. Both values are set, because a fresh
/// PlaceHolder is stretch in both directions.
ui::Control* MakeFixedControl(int32_t cx, int32_t cy)
{
    ui::Control* pControl = new ui::Control(nullptr);
    pControl->SetFixedWidth(ui::UiFixedInt::MakeInt(cx), false, false);
    pControl->SetFixedHeight(ui::UiFixedInt::MakeInt(cy), false, false);
    return pControl;
}

/// An EventArgs whose sender is alive but is not a control. EventSource::operator()
/// refuses to dispatch at all once the sender flag is expired, so every dispatch
/// test needs one of these.
ui::EventArgs MakeArgs(LifetimeOwner& owner)
{
    ui::EventArgs args;
    args.eventType = ui::kEventClick;
    args.SetSenderWeakFlag(owner.GetWeakFlag());
    return args;
}

// ---------------------------------------------------------------------------
// Event dispatch
// ---------------------------------------------------------------------------

void TestEventSourceBasics()
{
    LifetimeOwner owner;
    ui::EventArgs args = MakeArgs(owner);

    ui::EventSource source;
    CHECK(source.IsEmpty());
    CHECK(!source.HasEventCallbackByID(1));

    std::vector<int> order;
    const ui::EventCallbackID first = 1;
    const ui::EventCallbackID second = 2;

    source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(1); return true; }, first);
    source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(2); return true; }, second);
    CHECK(!source.IsEmpty());
    CHECK(source.HasEventCallbackByID(first));
    CHECK(source.HasEventCallbackByID(second));
    CHECK(!source.HasEventCallbackByID(3));

    CHECK(source(args));
    CHECK(order.size() == 2);
    CHECK((order[0] == 1 && order[1] == 2));   // callbacks run in registration order

    // One ID may be registered several times, and RemoveEventCallbackByID removes
    // every entry carrying it.
    source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(1); return true; }, first);
    CHECK(source.RemoveEventCallbackByID(first));
    CHECK(!source.HasEventCallbackByID(first));
    CHECK(!source.RemoveEventCallbackByID(first));    // already gone
    // ID 0 is not testable: RemoveEventCallbackByID asserts callbackID > 0 before
    // it returns false, and that assert is live in a Debug build.

    order.clear();
    CHECK(source(args));
    CHECK((order.size() == 1 && order[0] == 2));
}

void TestEventSourceReturnValue()
{
    LifetimeOwner owner;
    ui::EventArgs args = MakeArgs(owner);

    // true means "handled"; false stops the dispatch and is reported back.
    {
        ui::EventSource source;
        int calls = 0;
        source.AddEventCallback([&calls](const ui::EventArgs&) { ++calls; return true; }, 1);
        CHECK(source(args));
        CHECK(calls == 1);

        source.RemoveEventCallbackByID(1);
        source.AddEventCallback([&calls](const ui::EventArgs&) { ++calls; return false; }, 1);
        CHECK(!source(args));
        CHECK(calls == 2);
    }
    {
        ui::EventSource source;
        std::vector<int> order;
        source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(1); return false; }, 1);
        source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(2); return true; }, 2);
        CHECK(!source(args));
        CHECK((order.size() == 1 && order[0] == 1));   // the later one never ran
    }
}

void TestEventArgsSender()
{
    LifetimeOwner owner;
    ui::EventArgs args = MakeArgs(owner);
    CHECK(!args.IsSenderExpired());
    CHECK(args.GetSender() == nullptr);   // only the lifetime flag was set

    // A default-constructed EventArgs has an empty weak_ptr, which is an expired
    // weak_ptr: no sender means no dispatch.
    ui::EventArgs unset;
    CHECK(unset.IsSenderExpired());
    CHECK(unset.GetSender() == nullptr);

    ui::EventSource source;
    int calls = 0;
    source.AddEventCallback([&calls](const ui::EventArgs&) { ++calls; return true; }, 1);
    CHECK(!source(unset));
    CHECK(calls == 0);

    // SetSender takes the control's own lifetime flag, and GetSender() checks it
    // before handing the raw pointer back.
    ui::Control* pSender = new ui::Control(nullptr);
    ui::EventArgs controlArgs;
    controlArgs.eventType = ui::kEventClick;
    controlArgs.SetSender(pSender);
    CHECK(controlArgs.GetSender() == pSender);
    CHECK(!controlArgs.IsSenderExpired());
    CHECK(source(controlArgs));
    CHECK(calls == 1);

    delete pSender;
    CHECK(controlArgs.IsSenderExpired());
    CHECK(controlArgs.GetSender() == nullptr);   // no dangling pointer escapes
    CHECK(!source(controlArgs));
    CHECK(calls == 1);

    // Clearing the sender expires it by the same rule.
    ui::Control* pOther = new ui::Control(nullptr);
    ui::EventArgs cleared;
    cleared.SetSender(pOther);
    CHECK(!cleared.IsSenderExpired());
    cleared.SetSender(nullptr);
    CHECK(cleared.IsSenderExpired());
    CHECK(cleared.GetSender() == nullptr);
    delete pOther;
}

/// The contract the use-after-free fix in src/Core/EventArgs.cpp created: the size
/// of the callback list is snapshotted before dispatch, and nothing touches the
/// container after a callback has run unless the sender is still alive.
void TestEventSourceMutationDuringDispatch()
{
    LifetimeOwner owner;
    ui::EventArgs args = MakeArgs(owner);

    // 1. The only callback removes itself.
    {
        ui::EventSource source;
        int calls = 0;
        constexpr ui::EventCallbackID only = 1;
        source.AddEventCallback([&source, &calls](const ui::EventArgs&) {
            ++calls;
            CHECK(source.RemoveEventCallbackByID(only));
            return true;
        }, only);

        CHECK(source(args));
        CHECK(calls == 1);
        CHECK(source.IsEmpty());
        CHECK(source(args));      // nothing left to call, and that is not an error
        CHECK(calls == 1);
    }

    // 4. A callback adds a callback: the running dispatch uses the snapshotted
    //    count, so the new one waits for the next dispatch.
    {
        ui::EventSource source;
        std::vector<int> order;
        source.AddEventCallback([&source, &order](const ui::EventArgs&) {
            order.push_back(1);
            source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(2); return true; }, 2);
            return true;
        }, 1);

        CHECK(source(args));
        CHECK((order.size() == 1 && order[0] == 1));

        order.clear();
        CHECK(source(args));
        CHECK((order.size() == 2 && order[0] == 1 && order[1] == 2));
    }

    // 5. A callback destroys the sender, and the EventSource goes with it -- the
    //    shape the use-after-free was reported in, where the source is a member of
    //    the control whose handler destroyed it. Nothing may touch the container
    //    after the callback returns; the pre-fix code read m_callbackList.size()
    //    here, which is a read of freed memory (see the ASan note in the file
    //    header: the read is only observable to a sanitizer, the assertions below
    //    pin the behavior that goes with it).
    {
        SourceOwner* pOwner = new SourceOwner();
        ui::Control* pSender = new ui::Control(nullptr);
        ui::EventArgs liveArgs;
        liveArgs.eventType = ui::kEventClick;
        liveArgs.SetSender(pSender);

        int firstCalls = 0;
        int secondCalls = 0;
        pOwner->source.AddEventCallback([&firstCalls, pOwner, pSender](const ui::EventArgs&) {
            ++firstCalls;
            delete pSender;
            delete pOwner;      // the source outlives this call no longer
            return true;
        }, 1);
        pOwner->source.AddEventCallback([&secondCalls](const ui::EventArgs&) { ++secondCalls; return true; }, 2);

        CHECK(!pOwner->source(liveArgs));
        CHECK(firstCalls == 1);
        CHECK(secondCalls == 0);   // it was registered, and it must not be reached
        CHECK(liveArgs.IsSenderExpired());
        CHECK(liveArgs.GetSender() == nullptr);
    }

    // 6. Removing an unrelated callback from inside a callback is a no-op for the
    //    running dispatch: the later callback still runs.
    {
        ui::EventSource source;
        std::vector<int> order;
        source.AddEventCallback([&source, &order](const ui::EventArgs&) {
            order.push_back(1);
            CHECK(!source.RemoveEventCallbackByID(99));
            return true;
        }, 1);
        source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(2); return true; }, 2);

        CHECK(source(args));
        CHECK((order.size() == 2 && order[0] == 1 && order[1] == 2));
    }
}

/// Removing a callback that has not run yet -- itself, while a later callback is
/// still registered, or that later callback -- is the case the comment on the
/// removal guard in EventSource::operator() promises to support. It does not: the
/// loop keeps the pre-dispatch index into a container that just got shorter, so
/// the next iteration indexes past the end. This is a separate group so that the
/// rest of the dispatch contract is still reported independently.
void TestEventSourceRemovesPendingCallback()
{
    LifetimeOwner owner;
    ui::EventArgs args = MakeArgs(owner);

    // A callback removes itself while a later callback is still registered.
    {
        ui::EventSource source;
        int firstCalls = 0;
        int secondCalls = 0;
        constexpr ui::EventCallbackID first = 1;
        constexpr ui::EventCallbackID second = 2;
        source.AddEventCallback([&source, &firstCalls](const ui::EventArgs&) {
            ++firstCalls;
            CHECK(source.RemoveEventCallbackByID(first));
            return true;
        }, first);
        source.AddEventCallback([&secondCalls](const ui::EventArgs&) { ++secondCalls; return true; }, second);

        bool bThrew = false;
        bool bHandled = false;
        try {
            bHandled = source(args);
        }
        catch (...) {
            bThrew = true;      // indexing the callback list past its end
        }
        CHECK(!bThrew);            // removal during dispatch must not run off the list
        CHECK(bHandled);
        CHECK(firstCalls == 1);
        CHECK(secondCalls == 1);   // it was registered when the dispatch began
        CHECK(!source.HasEventCallbackByID(first));
        CHECK(source.HasEventCallbackByID(second));
    }

    // A callback removes a callback that has not run yet.
    {
        ui::EventSource source;
        std::vector<int> order;
        constexpr ui::EventCallbackID second = 2;
        source.AddEventCallback([&source, &order](const ui::EventArgs&) {
            order.push_back(1);
            CHECK(source.RemoveEventCallbackByID(second));
            return true;
        }, 1);
        source.AddEventCallback([&order](const ui::EventArgs&) { order.push_back(2); return true; }, second);

        bool bThrew = false;
        try {
            source(args);
        }
        catch (...) {
            bThrew = true;
        }
        CHECK(!bThrew);
        CHECK((order.size() == 1 && order[0] == 1));   // the removed callback never ran
    }
}

void TestEventMapHelpers()
{
    ui::EventMap eventMap;
    eventMap[ui::kEventClick].AddEventCallback([](const ui::EventArgs&) { return true; }, 7);

    CHECK(ui::EventUtils::HasEventCallbackByID(eventMap, 7));
    CHECK(ui::EventUtils::HasEventCallbackByID(eventMap, ui::kEventClick, 7));
    CHECK(!ui::EventUtils::HasEventCallbackByID(eventMap, ui::kEventKeyDown, 7));
    CHECK(!ui::EventUtils::HasEventCallbackByID(eventMap, 8));

    CHECK(!ui::EventUtils::RemoveEventCallbackByID(eventMap, ui::kEventKeyDown, 7));
    CHECK(eventMap.size() == 1);
    CHECK(!ui::EventUtils::RemoveEventCallbackByID(eventMap, 8));

    CHECK(ui::EventUtils::RemoveEventCallbackByID(eventMap, ui::kEventClick, 7));
    // Once the last callback goes, the now-empty event-type entry goes with it.
    CHECK(eventMap.empty());
    CHECK(!ui::EventUtils::HasEventCallbackByID(eventMap, 7));

    // The XML names and the display name all resolve to the same event type.
    CHECK(ui::EventUtils::StringToEventType("click") == ui::kEventClick);
    CHECK(ui::EventUtils::StringToEventType("Click") == ui::kEventClick);
    CHECK(ui::EventUtils::EventTypeToString(ui::kEventClick) == "kEventClick");
}

// ---------------------------------------------------------------------------
// Weak references
// ---------------------------------------------------------------------------

/// A handle that goes null when its target dies is the library's whole answer to
/// dangling pointers (modern.md 2.2); this is that guarantee.
void TestControlPtrExpiry()
{
    ui::Control* pControl = new ui::Control(nullptr);
    ui::ControlPtr handle(pControl);
    CHECK(!handle.expired());
    CHECK(handle.get() == pControl);
    CHECK(handle == pControl);
    CHECK(handle != nullptr);

    ui::ControlPtr copy(handle);      // copies share the expiry check
    CHECK(copy == pControl);
    CHECK(!copy.expired());

    // A default-constructed handle is expired, not "invalid": an empty weak_ptr is
    // an expired weak_ptr, the same convention WeakCallback uses.
    ui::ControlPtr empty;
    CHECK(empty.expired());
    CHECK(empty.get() == nullptr);
    CHECK(empty == nullptr);

    delete pControl;
    CHECK(handle.expired());
    CHECK(handle.get() == nullptr);
    CHECK(handle == nullptr);
    CHECK(copy.expired());
    CHECK(copy.get() == nullptr);

    // Assigning and clearing stay safe once expired.
    handle = nullptr;
    CHECK((handle.expired() && handle.get() == nullptr));
    handle = copy;
    CHECK((handle.expired() && handle.get() == nullptr));
}

void TestBoxPtrExpiry()
{
    ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
    ui::BoxPtr boxHandle(pBox);
    CHECK(!boxHandle.expired());
    CHECK(boxHandle.get() == pBox);

    // The handle is not tied to the box's children: adding one changes nothing.
    boxHandle->AddItem(MakeFixedControl(10, 10));
    CHECK(!boxHandle.expired());
    CHECK(boxHandle->GetItemCount() == 1);

    delete pBox;
    CHECK(boxHandle.expired());
    CHECK(boxHandle.get() == nullptr);
    CHECK(boxHandle == nullptr);
}

/// The canonical usage pattern from modern.md 2.2 (AnimationManager.cpp:45,81,114):
/// capture the weak handle by value and ask it before every use.
void TestHandleCapturedByCallback()
{
    ui::Control* pControl = new ui::Control(nullptr);
    ui::ControlPtr handle(pControl);

    int32_t observed = -1;
    auto callback = [handle, &observed](int32_t value) {
        observed = (handle != nullptr) ? value : -1;
    };

    callback(7);
    CHECK(observed == 7);

    delete pControl;
    callback(9);
    CHECK(observed == -1);   // the handle went null instead of dangling
}

void TestWeakCallbackFlag()
{
    ui::WeakCallbackFlag flag;
    CHECK(!flag.HasUsed());

    auto weak = flag.ToWeakCallback(std::function<int32_t(int32_t)>(
        [](int32_t value) { return value + 1; }));
    CHECK(!weak.Expired());
    CHECK(flag.HasUsed());
    CHECK(weak(4) == 5);

    flag.Cancel();               // the owner says "stop calling me"
    CHECK(!flag.HasUsed());
    CHECK(weak.Expired());
    CHECK(weak(4) == 0);        // an expired weak callback yields a default value
}

void TestUiBindCarriesTheOwnerLifetime()
{
    std::function<int(int32_t)> bound;
    {
        BoundTarget target;
        // The placeholder is not decoration: this is how every UiBind call site in
        // the library is written, and with libc++ a std::bind of a member function
        // pointer with no placeholder neither converts nor invokes.
        bound = ui::UiBind(&BoundTarget::Add, &target, std::placeholders::_1);
        CHECK(bound(4) == 5);
        CHECK(target.m_nCalls == 1);
    }
    // The owner is gone; calling the bound callback must not call into it.
    CHECK(bound(4) == 0);

    // Same contract for deferred tasks wrapped through ToWeakCallback: a queued
    // task executed after the owner is destroyed must be skipped without
    // touching the former owner.
    int deferredCalls = 0;
    std::function<void()> deferred;
    {
        BoundTarget target;
        deferred = target.ToWeakCallback([&target, &deferredCalls]() {
            ++target.m_nCalls;
            ++deferredCalls;
        });
        deferred();
        CHECK(deferredCalls == 1);
        CHECK(target.m_nCalls == 1);
    }
    deferred();
    CHECK(deferredCalls == 1);
}

/// A weak flag copied out before the owner dies guards a task that captures the
/// owner's raw pointer, matching cross-thread completion callbacks that cannot
/// ask the owner for its flag when they run.
void TestDetachedWeakFlagSkipsDestroyedOwner()
{
    int calls = 0;
    ui::StdClosure task;
    std::weak_ptr<ui::WeakFlag> weakFlag;
    {
        BoundTarget target;
        weakFlag = target.GetWeakFlag();
        task = ui::WeakCallback<ui::StdClosure>(weakFlag, [&target, &calls]() {
            ++target.m_nCalls;
            ++calls;
        });
        CHECK(!weakFlag.expired());
        task();
        CHECK(calls == 1);
        CHECK(target.m_nCalls == 1);
    }
    CHECK(weakFlag.expired());
    task();
    CHECK(calls == 1);
}

/// A box that owns a control destroys it on removal, and the weak handle notices.
void TestHandleFollowsBoxRemoval()
{
    int destructions = 0;
    ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
    TrackedControl* pChild = new TrackedControl(&destructions);
    ui::ControlPtr handle(pChild);
    CHECK(pBox->AddItem(pChild));
    CHECK(!handle.expired());

    CHECK(pBox->IsAutoDestroyChild());
    CHECK(pBox->RemoveItem(pChild));
    CHECK(destructions == 1);
    CHECK(handle.expired());      // the box deleted it, and the handle knows
    CHECK(handle.get() == nullptr);

    delete pBox;
}

// ---------------------------------------------------------------------------
// Box / control tree
// ---------------------------------------------------------------------------

template<typename View>
void TestRepeatedViewLayoutChanges()
{
    View view(nullptr);
    view.GetLayout()->SetChildMarginX(7);
    for (int i = 0; i < 32; ++i) {
        const bool horizontal = (i % 2 == 0);
        view.SetHorizontalLayout(horizontal);
        CHECK(view.IsHorizontalLayout() == horizontal);
        auto* layout = view.GetLayout();
        REQUIRE(layout != nullptr);
        CHECK(layout->GetOwner() == &view);
        CHECK(layout->GetChildMarginX() == 7);
        view.SetHorizontalLayout(horizontal);
        CHECK(view.GetLayout() == layout);
    }
}

void TestBoxLayoutTransfer()
{
    // Smart-pointer construction takes a layout owner and always leaves the
    // container with an owned layout, including the documented null fallback.
    {
        int destroyed = 0;
        auto layout = std::make_unique<TrackedLayout>(&destroyed);
        auto* rawLayout = layout.get();
        ui::Box box(nullptr, std::move(layout));
        CHECK(!layout);
        CHECK(box.GetLayout() == rawLayout);
        CHECK(rawLayout->GetOwner() == &box);
        CHECK(box.ResetLayoutOwned(nullptr) == nullptr);
        CHECK(box.GetLayout() == rawLayout);
        CHECK(box.ResetLayout(nullptr) == nullptr);
        CHECK(box.GetLayout() == rawLayout);
        CHECK(box.ResetLayout(rawLayout) == nullptr);
        CHECK(box.GetLayout() == rawLayout);
        box.ResetLayoutOwned(std::make_unique<ui::VLayout>());
        CHECK(destroyed == 1);
    }
    {
        ui::Box box(nullptr, std::unique_ptr<ui::Layout>());
        REQUIRE(box.GetLayout() != nullptr);
        CHECK(box.GetLayout()->GetOwner() == &box);
    }

    // Raw legacy callers and smart-pointer callers reach the same storage and
    // cleanup logic; rejected transfers never adopt or destroy the layout.
    {
        int originalDestroyed = 0;
        int rawReplacementDestroyed = 0;
        int smartReplacementDestroyed = 0;
        std::unique_ptr<ui::Layout> detached;
        {
            auto original = std::make_unique<TrackedLayout>(&originalDestroyed);
            auto* originalRaw = original.get();
            ui::Box box(nullptr, std::move(original));

            auto* rawReplacement = new TrackedLayout(&rawReplacementDestroyed);
            ui::Layout* rawOld = box.ResetLayout(rawReplacement);
            REQUIRE(rawOld == originalRaw);
            CHECK(rawOld->GetOwner() == nullptr);
            CHECK(rawReplacement->GetOwner() == &box);
            detached.reset(rawOld); // caller owns the detached old layout
            CHECK(originalDestroyed == 0);

            auto smartReplacement = std::make_unique<TrackedLayout>(&smartReplacementDestroyed);
            auto* smartRaw = smartReplacement.get();
            auto previous = box.ResetLayoutOwned(std::move(smartReplacement));
            REQUIRE(previous.get() == rawReplacement);
            CHECK(previous->GetOwner() == nullptr);
            CHECK(box.GetLayout() == smartRaw);
            CHECK(smartRaw->GetOwner() == &box);
            previous.reset();
            CHECK(rawReplacementDestroyed == 1);
            CHECK(smartReplacementDestroyed == 0);
        }
        CHECK(smartReplacementDestroyed == 1);
        CHECK(originalDestroyed == 0);
        detached.reset();
        CHECK(originalDestroyed == 1);
        CHECK(detached == nullptr);
    }
}

void TestBoxItemOrdering()
{
    // Auto-destroy off, so the controls survive being removed and the ordering
    // assertions can keep looking at them.
    ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
    pBox->SetAutoDestroyChild(false);
    CHECK(pBox->GetItemCount() == 0);
    CHECK(pBox->GetItemAt(0) == nullptr);          // out of range reads are null
    CHECK(pBox->GetItemIndex(nullptr) == ui::Box::InvalidIndex);
    CHECK(!ui::Box::IsValidItemIndex(ui::Box::InvalidIndex));
    CHECK(ui::Box::IsValidItemIndex(0));

    ui::Control* first = MakeFixedControl(10, 10);
    ui::Control* second = MakeFixedControl(10, 10);
    ui::Control* third = MakeFixedControl(10, 10);
    ui::Control* outsider = MakeFixedControl(10, 10);

    CHECK(pBox->AddItem(first));
    CHECK(pBox->AddItem(second));
    CHECK(pBox->GetItemCount() == 2);
    CHECK(pBox->GetItemAt(0) == first);
    CHECK(pBox->GetItemAt(1) == second);
    CHECK(pBox->GetItemAt(2) == nullptr);
    CHECK(pBox->GetItemIndex(first) == 0);
    CHECK(pBox->GetItemIndex(second) == 1);
    CHECK(pBox->GetItemIndex(third) == ui::Box::InvalidIndex);
    CHECK(!pBox->AddItem(nullptr));

    // AddItem appends; AddItemAt inserts, and the indices after it shift up.
    CHECK(pBox->AddItemAt(third, 0));
    CHECK(pBox->GetItemCount() == 3);
    CHECK(pBox->GetItemAt(0) == third);
    CHECK(pBox->GetItemAt(1) == first);
    CHECK(pBox->GetItemAt(2) == second);

    // Reordering.
    CHECK(pBox->SetItemIndex(third, 2));
    CHECK(pBox->GetItemAt(0) == first);
    CHECK(pBox->GetItemAt(1) == second);
    CHECK(pBox->GetItemAt(2) == third);
    CHECK(!pBox->SetItemIndex(third, 3));       // index == size is out of range
    CHECK(!pBox->SetItemIndex(outsider, 0));    // not a member of this box
    CHECK(!pBox->SetItemIndex(nullptr, 0));
    CHECK(pBox->GetItemCount() == 3);           // no rejected call changed anything

    // Removal.
    CHECK(pBox->RemoveItemAt(0));
    CHECK(pBox->GetItemCount() == 2);
    CHECK(pBox->GetItemAt(0) == second);
    CHECK(!pBox->RemoveItemAt(5));
    CHECK(!pBox->RemoveItem(outsider));
    CHECK(!pBox->RemoveItem(nullptr));
    CHECK(pBox->RemoveItem(third));
    CHECK(pBox->GetItemCount() == 1);

    pBox->RemoveAllItems();
    CHECK(pBox->GetItemCount() == 0);
    CHECK(pBox->GetItemAt(0) == nullptr);
    pBox->RemoveAllItems();                      // idempotent

    delete first;
    delete second;
    delete third;
    delete outsider;
    delete pBox;
}

/// What SetAutoDestroyChild does and does not do.
void TestAutoDestroyChild()
{
    // The default: the box owns its children and deletes the one that leaves it.
    {
        int destructions = 0;
        ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
        CHECK(pBox->IsAutoDestroyChild());

        TrackedControl* pChild = new TrackedControl(&destructions);
        CHECK(pBox->AddItem(pChild));
        CHECK(destructions == 0);
        CHECK(pBox->RemoveItem(pChild));
        CHECK(destructions == 1);               // RemoveItem destroyed it
        CHECK(pBox->GetItemCount() == 0);
        delete pBox;
        CHECK(destructions == 1);
    }

    // Destroying the box destroys whatever is still inside it.
    {
        int destructions = 0;
        ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
        pBox->AddItem(new TrackedControl(&destructions));
        pBox->AddItem(new TrackedControl(&destructions));
        delete pBox;
        CHECK(destructions == 2);
    }

    // Auto-destroy off: the box releases the children but does not own them, and
    // destroying the box destroys nothing.
    {
        int destructions = 0;
        ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
        pBox->SetAutoDestroyChild(false);
        CHECK(!pBox->IsAutoDestroyChild());

        TrackedControl* pChild = new TrackedControl(&destructions);
        CHECK(pBox->AddItem(pChild));
        delete pBox;
        CHECK(destructions == 0);               // the box left the child alone
        delete pChild;
        CHECK(destructions == 1);
    }

    // RemoveAllItems follows the same rule.
    {
        int destructions = 0;
        ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
        pBox->SetAutoDestroyChild(false);
        TrackedControl* pFirst = new TrackedControl(&destructions);
        TrackedControl* pSecond = new TrackedControl(&destructions);
        pBox->AddItem(pFirst);
        pBox->AddItem(pSecond);
        pBox->RemoveAllItems();
        CHECK(pBox->GetItemCount() == 0);
        CHECK(destructions == 0);
        delete pFirst;
        delete pSecond;
        CHECK(destructions == 2);
        delete pBox;
    }

    // AddItem parents the control to the box it lands in.
    {
        int destructions = 0;
        ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
        pBox->SetAutoDestroyChild(false);
        TrackedControl* pChild = new TrackedControl(&destructions);
        CHECK(pBox->AddItem(pChild));
        CHECK(pChild->GetParent() == pBox);

        delete pChild;
        delete pBox;
    }
}

/// Detaching releases the control without destroying it, so the box must stop
/// presenting itself as its parent: the back-pointer outlives the box, and
/// PlaceHolder::SetRect() (float controls), GetScrollOffsetInScrollBox() and
/// PlaceHolder::IsControlRelated() all walk GetParent() and dereference it. This
/// is the one part of the detach contract the current implementation does not
/// provide, so it has its own group.
void TestDetachedChildHasNoParent()
{
    int destructions = 0;
    ui::Box* pBox = new ui::Box(nullptr, new ui::VLayout());
    pBox->SetAutoDestroyChild(false);
    TrackedControl* pChild = new TrackedControl(&destructions);
    CHECK(pBox->AddItem(pChild));
    CHECK(pChild->GetParent() == pBox);

    CHECK(pBox->RemoveItem(pChild));
    CHECK(destructions == 0);                 // released, not destroyed
    CHECK(pBox->GetItemCount() == 0);
    CHECK(pChild->GetParent() == nullptr);    // and no longer parented to the box

    // The same for the bulk removal.
    CHECK(pBox->AddItem(pChild));
    pBox->RemoveAllItems();
    CHECK(pChild->GetParent() == nullptr);

    delete pChild;
    delete pBox;
}

// ---------------------------------------------------------------------------
// Layout engine
// ---------------------------------------------------------------------------

void TestHLayout()
{
    ui::HLayout* pLayout = new ui::HLayout();
    ui::Box* pBox = new ui::Box(nullptr, pLayout);   // the box owns the layout
    pBox->SetPadding(ui::UiPadding(5, 6, 7, 8), false);
    CHECK(pBox->GetLayout() == pLayout);

    ui::Control* first = MakeFixedControl(100, 20);
    ui::Control* second = MakeFixedControl(50, 30);
    CHECK(pBox->AddItem(first));
    CHECK(pBox->AddItem(second));

    const std::vector<ui::Control*> items = { first, second };

    // The content rect is the box minus its padding: (5,6)-(293,192). Children go
    // left to right, top-aligned, with no spacing by default.
    const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
    CHECK(first->GetRect() == ui::UiRect(5, 6, 105, 26));
    CHECK(second->GetRect() == ui::UiRect(105, 6, 155, 36));

    // The returned size is what the content needs plus the container's padding: the
    // last child's right edge (155) plus the 7px right padding, and the tallest
    // child (30) plus the vertical padding.
    CHECK(arranged == ui::UiSize64(162, 44));

    // Estimate and arrange agree while every child is fixed-size. The available
    // size passed in is the box rect; the layout removes the padding itself.
    const ui::UiSize64 estimated = pLayout->EstimateLayoutSize(items, ui::UiSize(300, 200));
    CHECK(estimated == arranged);

    // Driving it through the box produces the same rects.
    first->SetPos(ui::UiRect(0, 0, 0, 0));
    second->SetPos(ui::UiRect(0, 0, 0, 0));
    pBox->SetPos(ui::UiRect(0, 0, 300, 200));
    CHECK(first->GetRect() == ui::UiRect(5, 6, 105, 26));
    CHECK(second->GetRect() == ui::UiRect(105, 6, 155, 36));

    delete pBox;
}

void TestHLayoutStretchAndSpacing()
{
    // Inter-child spacing is added between controls, never around them.
    {
        ui::HLayout* pLayout = new ui::HLayout();
        ui::Box* pBox = new ui::Box(nullptr, pLayout);
        pLayout->SetChildMargin(10);
        CHECK((pLayout->GetChildMarginX() == 10 && pLayout->GetChildMarginY() == 10));

        ui::Control* first = MakeFixedControl(100, 20);
        ui::Control* second = MakeFixedControl(50, 20);
        pBox->AddItem(first);
        pBox->AddItem(second);

        const std::vector<ui::Control*> items = { first, second };
        const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
        CHECK(first->GetRect() == ui::UiRect(0, 0, 100, 20));
        CHECK(second->GetRect() == ui::UiRect(110, 0, 160, 20));   // 100 + the 10px spacing
        CHECK(arranged == ui::UiSize64(160, 20));

        delete pBox;
    }

    // A stretch child takes the width the fixed ones leave.
    {
        ui::HLayout* pLayout = new ui::HLayout();
        ui::Box* pBox = new ui::Box(nullptr, pLayout);

        ui::Control* fixed = MakeFixedControl(100, 20);
        ui::Control* stretch = new ui::Control(nullptr);   // the width stays stretch
        stretch->SetFixedHeight(ui::UiFixedInt::MakeInt(20), false, false);
        pBox->AddItem(fixed);
        pBox->AddItem(stretch);

        const std::vector<ui::Control*> items = { fixed, stretch };
        const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
        CHECK(fixed->GetRect() == ui::UiRect(0, 0, 100, 20));
        CHECK(stretch->GetRect() == ui::UiRect(100, 0, 300, 20));   // 100% of the 200 left over
        CHECK(arranged == ui::UiSize64(300, 20));

        delete pBox;
    }

    // An invisible child takes no space; a margin offsets the child inside its slot.
    {
        ui::HLayout* pLayout = new ui::HLayout();
        ui::Box* pBox = new ui::Box(nullptr, pLayout);

        ui::Control* hidden = MakeFixedControl(100, 20);
        hidden->SetVisible(false);
        ui::Control* margined = MakeFixedControl(50, 20);
        margined->SetMargin(ui::UiMargin(3, 4, 5, 6), false);
        pBox->AddItem(hidden);
        pBox->AddItem(margined);

        const std::vector<ui::Control*> items = { hidden, margined };
        const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
        CHECK(hidden->GetRect() == ui::UiRect(0, 0, 0, 0));         // never laid out
        CHECK(margined->GetRect() == ui::UiRect(3, 4, 53, 24));     // offset by its margins
        // The reported extent covers the child's margins: 53 + 5 and 24 + 6.
        CHECK(arranged == ui::UiSize64(58, 30));

        delete pBox;
    }
}

void TestVLayout()
{
    ui::VLayout* pLayout = new ui::VLayout();
    ui::Box* pBox = new ui::Box(nullptr, pLayout);
    pBox->SetPadding(ui::UiPadding(5, 6, 7, 8), false);

    ui::Control* first = MakeFixedControl(80, 20);
    ui::Control* second = MakeFixedControl(80, 30);
    CHECK(pBox->AddItem(first));
    CHECK(pBox->AddItem(second));

    const std::vector<ui::Control*> items = { first, second };

    // Children stack top to bottom inside the padded content rect, each at its own
    // size and at the left edge.
    const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
    CHECK(first->GetRect() == ui::UiRect(5, 6, 85, 26));
    CHECK(second->GetRect() == ui::UiRect(5, 26, 85, 56));

    // Width is the widest child, not the sum; height is the sum of the heights.
    CHECK(arranged == ui::UiSize64(92, 64));

    const ui::UiSize64 estimated = pLayout->EstimateLayoutSize(items, ui::UiSize(300, 200));
    CHECK(estimated == arranged);

    delete pBox;
}

void TestVLayoutStretchAndAlignment()
{
    // A stretch child takes the height the fixed ones leave.
    {
        ui::VLayout* pLayout = new ui::VLayout();
        ui::Box* pBox = new ui::Box(nullptr, pLayout);

        ui::Control* fixed = MakeFixedControl(80, 50);
        ui::Control* stretch = new ui::Control(nullptr);   // the height stays stretch
        stretch->SetFixedWidth(ui::UiFixedInt::MakeInt(80), false, false);
        pBox->AddItem(fixed);
        pBox->AddItem(stretch);

        const std::vector<ui::Control*> items = { fixed, stretch };
        const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
        CHECK(fixed->GetRect() == ui::UiRect(0, 0, 80, 50));
        CHECK(stretch->GetRect() == ui::UiRect(0, 50, 80, 200));   // 100% of the 150 left over
        CHECK(arranged == ui::UiSize64(80, 200));

        delete pBox;
    }

    // A child whose width was never set stretches to the content width, and its own
    // horizontal alignment positions it inside that slot.
    {
        ui::VLayout* pLayout = new ui::VLayout();
        ui::Box* pBox = new ui::Box(nullptr, pLayout);
        ui::Control* child = new ui::Control(nullptr);   // width and height both stretch
        child->SetFixedHeight(ui::UiFixedInt::MakeInt(30), false, false);
        child->SetHorAlignType(ui::HorAlignType::kAlignRight);
        pBox->AddItem(child);

        const std::vector<ui::Control*> items = { child };
        const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 200));
        CHECK(child->GetRect() == ui::UiRect(0, 0, 300, 30));
        CHECK(arranged == ui::UiSize64(300, 30));

        delete pBox;
    }

    // Horizontally centered children sit in the middle of the content rect.
    {
        ui::VLayout* pLayout = new ui::VLayout();
        ui::Box* pBox = new ui::Box(nullptr, pLayout);
        ui::Control* child = MakeFixedControl(50, 20);
        child->SetHorAlignType(ui::HorAlignType::kAlignCenter);
        pBox->AddItem(child);

        const std::vector<ui::Control*> items = { child };
        pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 300, 100));
        CHECK(child->GetRect() == ui::UiRect(125, 0, 175, 20));

        delete pBox;
    }
}

void TestGridLayout()
{
    ui::GridLayout* pLayout = new ui::GridLayout();
    ui::Box* pBox = new ui::Box(nullptr, pLayout);
    pLayout->SetRows(2);
    pLayout->SetColumns(2);
    CHECK(pLayout->GetRows() == 2);
    CHECK(pLayout->GetColumns() == 2);
    CHECK(!pLayout->IsScaleDown());   // default: a child is resized to its cell

    ui::Control* cells[4] = { MakeFixedControl(10, 10), MakeFixedControl(10, 10),
                              MakeFixedControl(10, 10), MakeFixedControl(10, 10) };
    std::vector<ui::Control*> items;
    for (ui::Control* pCell : cells) {
        CHECK(pBox->AddItem(pCell));
        items.push_back(pCell);
    }

    // A 2x2 grid over a 200x100 box is four 100x50 cells, filled row by row.
    const ui::UiSize64 arranged = pLayout->ArrangeChildren(items, ui::UiRect(0, 0, 200, 100));
    CHECK(cells[0]->GetRect() == ui::UiRect(0, 0, 100, 50));
    CHECK(cells[1]->GetRect() == ui::UiRect(100, 0, 200, 50));
    CHECK(cells[2]->GetRect() == ui::UiRect(0, 50, 100, 100));
    CHECK(cells[3]->GetRect() == ui::UiRect(100, 50, 200, 100));
    CHECK(arranged == ui::UiSize64(200, 100));

    const ui::UiSize64 estimated = pLayout->EstimateLayoutSize(items, ui::UiSize(200, 100));
    CHECK(estimated == arranged);

    // The cells tile the content area: no overlap, no gap.
    CHECK(cells[0]->GetRect().Right() == cells[1]->GetRect().Left());
    CHECK(cells[0]->GetRect().Bottom() == cells[2]->GetRect().Top());

    // One stated column instead of two: the extra children wrap onto the next row.
    pLayout->SetColumns(1);
    CHECK(pLayout->GetColumns() == 1);
    const std::vector<ui::Control*> twoItems = { cells[0], cells[1] };
    pLayout->ArrangeChildren(twoItems, ui::UiRect(0, 0, 200, 100));
    CHECK(cells[0]->GetRect() == ui::UiRect(0, 0, 200, 50));
    CHECK(cells[1]->GetRect() == ui::UiRect(0, 50, 200, 100));

    delete pBox;
}

// ---------------------------------------------------------------------------
// Hit-testing
// ---------------------------------------------------------------------------

void TestHitTesting()
{
    // Box's default layout is the base float layout, which stacks every child at
    // the top-left of the box. The two children therefore overlap on purpose: that
    // is the case UIFIND_TOP_FIRST exists to decide.
    ui::Box* pRoot = new ui::Box(nullptr);
    pRoot->SetName("root");

    ui::Control* under = MakeFixedControl(100, 100);
    under->SetName("under");
    ui::Control* over = MakeFixedControl(100, 100);
    over->SetName("over");
    CHECK(pRoot->AddItem(under));
    CHECK(pRoot->AddItem(over));

    pRoot->SetPos(ui::UiRect(0, 0, 200, 100));
    CHECK(under->GetRect() == ui::UiRect(0, 0, 100, 100));
    CHECK(over->GetRect() == ui::UiRect(0, 0, 100, 100));

    ui::ControlFinder finder;
    CHECK(finder.GetRoot() == nullptr);
    finder.SetRoot(pRoot);
    CHECK(finder.GetRoot() == pRoot);

    // FindControl walks the children last-to-first, so the topmost one wins.
    CHECK(finder.FindControl(ui::UiPoint(50, 50)) == over);
    // Right of both children but still inside the root: the walk ends by offering
    // the point to the container itself, so the container is the answer.
    CHECK(finder.FindControl(ui::UiPoint(150, 50)) == pRoot);
    // Outside the root's own rect there is nothing to hit at all.
    CHECK(finder.FindControl(ui::UiPoint(500, 500)) == nullptr);

    // The same walk in registration order returns the one underneath, which is what
    // makes the result above about z-order rather than luck.
    ui::UiPoint pt(50, 50);
    CHECK(pRoot->FindControl(ui::ControlFinder::FindControlFromPoint, &pt,
                              UIFIND_VISIBLE | UIFIND_HITTEST, pt) == under);

    // A hidden child is skipped.
    under->SetVisible(false);
    CHECK(pRoot->FindControl(ui::ControlFinder::FindControlFromPoint, &pt,
                              UIFIND_VISIBLE | UIFIND_HITTEST, pt) == over);
    under->SetVisible(true);

    // By name, in tree order.
    CHECK(finder.FindSubControlByName(nullptr, "under") == under);
    CHECK(finder.FindSubControlByName(nullptr, "over") == over);
    CHECK(finder.FindSubControlByName(nullptr, "missing") == nullptr);
    CHECK(finder.FindSubControlByName(pRoot, "over") == over);

    // The by-name cache is a weak index: a registered control that dies drops out of
    // it instead of leaving a dangling pointer to hand back.
    ui::Control* pTemporary = MakeFixedControl(10, 10);
    pTemporary->SetName("cached");
    finder.AddControl(pTemporary);
    CHECK(finder.FindControlInCache(nullptr, "cached") == pTemporary);
    finder.AddControl(nullptr);                  // ignored, no crash
    delete pTemporary;
    CHECK(finder.FindControlInCache(nullptr, "cached") == nullptr);

    // Two controls can share a name; the first registered is the one found.
    ui::Control* pFirstNamed = MakeFixedControl(10, 10);
    pFirstNamed->SetName("duplicate");
    ui::Control* pSecondNamed = MakeFixedControl(10, 10);
    pSecondNamed->SetName("duplicate");
    finder.AddControl(pFirstNamed);
    finder.AddControl(pSecondNamed);
    CHECK(finder.FindControlInCache(nullptr, "duplicate") == pFirstNamed);
    finder.RemoveControl(pFirstNamed);
    CHECK(finder.FindControlInCache(nullptr, "duplicate") == pSecondNamed);
    finder.RemoveControl(pSecondNamed);
    CHECK(finder.FindControlInCache(nullptr, "duplicate") == nullptr);
    finder.RemoveControl(nullptr);               // ignored, no crash

    // Clearing drops the root along with the index.
    finder.Clear();
    CHECK(finder.GetRoot() == nullptr);

    delete pFirstNamed;
    delete pSecondNamed;
    delete pRoot;
}

// ---------------------------------------------------------------------------
// Stress / robustness
// ---------------------------------------------------------------------------

class StressListProvider final : public ui::VirtualListBoxElement
{
public:
    explicit StressListProvider(size_t count) : m_count(count), m_selected(count, false) {}

    ui::Control* CreateElement(ui::VirtualListBox* /*pVirtualListBox*/) override
    {
        auto* element = new ui::ListBoxItemV(nullptr);
        element->SetFixedHeight(ui::UiFixedInt::MakeInt(20), false, false);
        return element;
    }

    bool FillElement(ui::Control* pControl, size_t nElementIndex) override
    {
        if ((pControl == nullptr) || (nElementIndex >= m_count)) {
            return false;
        }
        pControl->SetName("item_" + std::to_string(nElementIndex));
        return true;
    }

    size_t GetElementCount() const override { return m_count; }

    void SetElementSelected(size_t nElementIndex, bool bSelected) override
    {
        if (nElementIndex < m_selected.size()) {
            m_selected[nElementIndex] = bSelected;
        }
    }

    bool IsElementSelected(size_t nElementIndex) const override
    {
        return (nElementIndex < m_selected.size()) && m_selected[nElementIndex];
    }

    void GetSelectedElements(std::vector<size_t>& selectedIndexs) const override
    {
        selectedIndexs.clear();
        for (size_t index = 0; index < m_selected.size(); ++index) {
            if (m_selected[index]) {
                selectedIndexs.push_back(index);
            }
        }
    }

    bool IsMultiSelect() const override { return m_multiSelect; }
    void SetMultiSelect(bool bMultiSelect) override { m_multiSelect = bMultiSelect; }

private:
    size_t m_count;
    std::vector<bool> m_selected;
    bool m_multiSelect = false;
};

void TestLargeVirtualList()
{
    constexpr size_t kElementCount = 100000;
    StressListProvider provider(kElementCount);
    ui::VirtualVListBox list(nullptr);
    list.SetAttribute("item_size", "40,20");
    list.SetDataProvider(&provider);
    list.SetPos(ui::UiRect(0, 0, 300, 400));
    CHECK(list.GetElementCount() == kElementCount);
    // A virtual list keeps a bounded number of display controls regardless of how
    // many data elements the provider reports.
    CHECK(list.GetItemCount() > 0);
    CHECK(list.GetItemCount() < 200);
    const size_t initialItems = list.GetItemCount();

    list.EnsureVisible(kElementCount - 1, false);
    list.SetPos(ui::UiRect(0, 0, 300, 400));
    CHECK(list.GetItemCount() < 200);
    std::vector<size_t> displayed;
    list.GetDisplayElements(displayed);
    CHECK(!displayed.empty());
    for (size_t index : displayed) {
        CHECK(index < kElementCount);
    }
    INFO("initial items = " << initialItems);
}

void TestManyControlsAndLongText()
{
    ui::VBox box(nullptr);
    constexpr size_t kChildCount = 2000;
    for (size_t index = 0; index < kChildCount; ++index) {
        box.AddItem(MakeFixedControl(10, 10));
    }
    box.SetPos(ui::UiRect(0, 0, 400, 300));
    CHECK(box.GetItemCount() == kChildCount);

    ui::Label label(nullptr);
    const std::string longText(100000, 'A');
    label.SetText(longText);
    const ui::UiEstSize estimated = label.EstimateSize(ui::UiSize(200, 1000));
    CHECK(estimated.cx.IsValid());
    CHECK(estimated.cy.IsValid());
    CHECK(estimated.cx.GetInt32() >= 0);
    CHECK(estimated.cy.GetInt32() >= 0);
    CHECK(label.GetText().size() == longText.size());
}

class FactoryTrackedControl final : public ui::Control
{
public:
    explicit FactoryTrackedControl(int* destructions)
        : Control(nullptr), m_destructions(destructions) {}

    ~FactoryTrackedControl() override { ++*m_destructions; }

    std::string GetType() const override { return "FactoryTrackedControl"; }

private:
    int* m_destructions;
};

class TrackedListBoxItem final : public ui::ListBoxItemV
{
public:
    explicit TrackedListBoxItem(int* destructions, int* clearedOwners = nullptr)
        : ui::ListBoxItemV(nullptr),
          m_destructions(destructions),
          m_clearedOwners(clearedOwners) {}

    ~TrackedListBoxItem() override
    {
        ++*m_destructions;
        if ((m_clearedOwners != nullptr) && (GetOwner() == nullptr)) {
            ++*m_clearedOwners;
        }
    }

private:
    int* m_destructions;
    int* m_clearedOwners;
};

void TestControlFactoryOwnership()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();

    // Owning callbacks transfer exclusive ownership directly to the caller.
    int ownedDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&ownedDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "TrackedOwned") {
                return std::make_unique<FactoryTrackedControl>(&ownedDestroyed);
            }
            return nullptr;
        });
    {
        std::unique_ptr<ui::Control> owned = global.CreateControlOwned("TrackedOwned");
        REQUIRE(owned != nullptr);
        CHECK(ownedDestroyed == 0);
        owned.reset();
        CHECK(ownedDestroyed == 1);
    }
    CHECK(global.CreateControlOwned("Unknown") == nullptr);

    // Legacy raw-pointer factories remain source compatible and are adopted by
    // the framework immediately.
    int legacyDestroyed = 0;
    global.AddCreateControlCallback(
        [&legacyDestroyed](const std::string& name) -> ui::Control* {
            if (name == "TrackedLegacy") {
                return new FactoryTrackedControl(&legacyDestroyed);
            }
            return nullptr;
        });
    {
        std::unique_ptr<ui::Control> owned = global.CreateControlOwned("TrackedLegacy");
        REQUIRE(owned != nullptr);
        CHECK(legacyDestroyed == 0);
        owned.reset();
        CHECK(legacyDestroyed == 1);

        ui::Control* raw = global.CreateControl("TrackedLegacy");
        REQUIRE(raw != nullptr);
        CHECK(legacyDestroyed == 1);
        delete raw;
        CHECK(legacyDestroyed == 2);
    }

    // WindowBuilder adopts created controls; destroying the returned root must
    // destroy its factory-created child exactly once.
    int xmlOwnedDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&xmlOwnedDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "TrackedFactoryNode") {
                return std::make_unique<FactoryTrackedControl>(&xmlOwnedDestroyed);
            }
            return nullptr;
        });
    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window><VBox><TrackedFactoryNode/><Label text='xml'/></VBox></Window>"));
        std::unique_ptr<ui::Control> root(builder.CreateControls(&window));
        REQUIRE(root != nullptr);
        ui::Box* box = builder.ToBox(root.get());
        REQUIRE(box != nullptr);
        CHECK(box->GetItemCount() == 2);
        CHECK(xmlOwnedDestroyed == 0);
    }
    CHECK(xmlOwnedDestroyed == 1);

    // Per-window legacy CreateControlCallback raw pointers are also adopted and
    // released on failure rather than leaked.
    int localLegacyDestroyed = 0;
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window><VBox><TrackedLocalNode/></VBox></Window>"));
        std::unique_ptr<ui::Control> root(builder.CreateControls(
            &window,
            [&localLegacyDestroyed](const std::string& name) -> ui::Control* {
                if (name == "TrackedLocalNode") {
                    return new FactoryTrackedControl(&localLegacyDestroyed);
                }
                return nullptr;
            }));
        REQUIRE(root != nullptr);
        CHECK(localLegacyDestroyed == 0);
    }
    CHECK(localLegacyDestroyed == 1);

    // Rejected adoption: a non-Box root makes CreateBoxForXmlPreview fail and
    // the guarded control is destroyed exactly once, not leaked.
    int rejectedDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&rejectedDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "TrackedRejectedRoot") {
                return std::make_unique<FactoryTrackedControl>(&rejectedDestroyed);
            }
            return nullptr;
        });
    const std::string rejectedXml = "<Window><TrackedRejectedRoot/></Window>";
    const std::vector<unsigned char> rejectedData(rejectedXml.begin(), rejectedXml.end());
    ui::XmlPreviewAttributes previewAttributes;
    ui::Box* rejectedBox = global.CreateBoxForXmlPreview(
        &window, rejectedData, previewAttributes);
    CHECK(rejectedBox == nullptr);
    CHECK(rejectedDestroyed == 1);

    // Multiple unattached top-level nodes: only the returned first node is owned
    // by the caller; the unreachable sibling is released exactly once.
    int siblingDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&siblingDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "TrackedSibling") {
                return std::make_unique<FactoryTrackedControl>(&siblingDestroyed);
            }
            return nullptr;
        });
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window><TrackedSibling name='first'/><TrackedSibling name='second'/></Window>"));
        std::unique_ptr<ui::Control> first(builder.CreateControls(&window));
        REQUIRE(first != nullptr);
        CHECK(first->GetName() == "first");
        CHECK(siblingDestroyed == 1);
    }
    CHECK(siblingDestroyed == 2);
}

void TestAccessibleObjectModel()
{
    ui::VBox root(nullptr);
    root.SetName("root");
    auto* label = new ui::Label(nullptr);
    label->SetName("title");
    label->SetText("Accessible title");
    auto* button = new ui::Button(nullptr);
    button->SetName("ok");
    button->SetText("OK");
    button->SetFixedWidth(ui::UiFixedInt::MakeInt(100), false, false);
    button->SetFixedHeight(ui::UiFixedInt::MakeInt(24), false, false);
    auto* check = new ui::CheckBox(nullptr);
    check->SetName("remember");
    check->SetText("Remember me");
    check->SetChecked(true, false);
    root.AddItem(label);
    root.AddItem(button);
    root.AddItem(check);
    root.SetPos(ui::UiRect(0, 0, 200, 120));

    const ui::AccessibleNode tree = ui::BuildAccessibleTree(root);
    CHECK(tree.id == "0");
    CHECK(tree.role == ui::AccessibleRole::kGroup);
    CHECK(tree.name == "root");
    CHECK(tree.children.size() == 3);
    CHECK(tree.childIds.size() == 3);
    REQUIRE(ui::FindAccessibleNode(tree, "0.0") != nullptr);
    CHECK(ui::FindAccessibleNode(tree, "0.0")->role == ui::AccessibleRole::kLabel);
    CHECK(ui::FindAccessibleNode(tree, "0.0")->name == "title");
    CHECK(ui::FindAccessibleNode(tree, "0.0")->value == "Accessible title");
    CHECK(ui::FindAccessibleNode(tree, "0.0")->parentId == "0");

    const ui::AccessibleNode* ok = ui::FindAccessibleNode(tree, "0.1");
    REQUIRE(ok != nullptr);
    CHECK(ok->role == ui::AccessibleRole::kButton);
    CHECK(ok->name == "ok");
    CHECK(ok->value == "OK");
    CHECK((ok->stateFlags & ui::kAccessibleStateVisible) != 0);
    CHECK((ok->stateFlags & ui::kAccessibleStateEnabled) != 0);
    CHECK((ok->actionFlags & ui::kAccessibleActionPress) != 0);
    CHECK(ok->bounds.Width() > 0);

    const ui::AccessibleNode* remember = ui::FindAccessibleNode(tree, "0.2");
    REQUIRE(remember != nullptr);
    CHECK(remember->role == ui::AccessibleRole::kCheckBox);
    CHECK((remember->stateFlags & ui::kAccessibleStateChecked) != 0);
    CHECK((remember->actionFlags & ui::kAccessibleActionToggle) != 0);

    button->SetEnabled(false);
    const ui::AccessibleNode updated = ui::BuildAccessibleTree(root);
    const ui::AccessibleNode* disabledOk = ui::FindAccessibleNode(updated, "0.1");
    REQUIRE(disabledOk != nullptr);
    CHECK((disabledOk->stateFlags & ui::kAccessibleStateEnabled) == 0);
    CHECK(ui::FindAccessibleNode(updated, "missing") == nullptr);
    CHECK(std::string(ui::AccessibleRoleName(ui::AccessibleRole::kRadioButton)) == "radiobutton");
}

void TestBorrowedChildOwnership()
{
    // Explicit owned insertion transfers ownership on success and destroys
    // exactly once when removed.
    {
        int destroyed = 0;
        ui::Box box(nullptr, new ui::VLayout());
        auto child = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = child.get();
        CHECK(box.AddOwnedItem(std::move(child)));
        CHECK(box.IsItemOwned(raw));
        CHECK(raw->GetParent() == &box);
        CHECK(box.GetItemIndex(raw) == 0);
        CHECK(destroyed == 0);
        CHECK(box.RemoveItem(raw));
        CHECK(destroyed == 1);
    }

    // Rejected owned insertion destroys the supplied owner once.
    {
        int destroyed = 0;
        ui::Box box(nullptr, new ui::VLayout());
        CHECK(!box.AddOwnedItem(nullptr));
        auto child = std::make_unique<FactoryTrackedControl>(&destroyed);
        CHECK(!box.AddOwnedItemAt(std::move(child), 3));
        CHECK(destroyed == 1);
        CHECK(box.GetItemCount() == 0);

        auto duplicate = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = duplicate.get();
        CHECK(box.AddOwnedItem(std::move(duplicate)));
        CHECK(!box.AddBorrowedItem(raw));
        CHECK(box.GetItemCount() == 1);
        CHECK(destroyed == 1);
    }

    // Ownership conflict: inserting an owned pointer that is borrowed elsewhere
    // is rejected and the rejected unique_ptr is destroyed; the other borrower's
    // checked observer expires safely.
    {
        int destroyed = 0;
        ui::Box borrower(nullptr, new ui::VLayout());
        ui::Box target(nullptr, new ui::VLayout());
        auto owner = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = owner.get();
        CHECK(borrower.AddBorrowedItem(raw));
        CHECK(!target.AddOwnedItem(std::move(owner)));
        CHECK(destroyed == 1);
        CHECK(target.GetItemCount() == 0);
        borrower.RemoveAllItems();
        CHECK(borrower.GetItemCount() == 0);
    }

    // Borrowed insertion never destroys the child on removal or container
    // destruction and clears the parent link while the child is alive.
    {
        int destroyed = 0;
        auto owner = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = owner.get();
        {
            ui::Box box(nullptr, new ui::VLayout());
            CHECK(box.AddBorrowedItem(raw));
            CHECK(!box.IsItemOwned(raw));
            CHECK(raw->GetParent() == &box);
            CHECK(box.RemoveItem(raw));
            CHECK(destroyed == 0);
            CHECK(raw->GetParent() == nullptr);
            CHECK(box.GetItemCount() == 0);

            CHECK(box.AddBorrowedItemAt(raw, 0));
            CHECK(raw->GetParent() == &box);
            CHECK(box.GetItemCount() == 1);
        }
        CHECK(destroyed == 0);
        CHECK(raw->GetParent() == nullptr);
        owner.reset();
        CHECK(destroyed == 1);
    }

    // Legacy mode: a borrowed child may be destroyed before the borrower (old
    // raw-pointer contract); the borrower teardown must not dereference it.
    {
        int destroyed = 0;
        ui::Box* box = new ui::Box(nullptr, new ui::VLayout());
        box->SetAutoDestroyChild(false);
        FactoryTrackedControl* raw = new FactoryTrackedControl(&destroyed);
        CHECK(box->AddItem(raw));
        delete raw;
        CHECK(destroyed == 1);
        delete box;
    }

    // DetachOwnedItem returns the owner directly, clears parent/membership, and
    // rejects borrowed or absent children without changing them.
    {
        int destroyed = 0;
        FactoryTrackedControl* borrowedRaw = nullptr;
        std::unique_ptr<FactoryTrackedControl> borrowedOwner;
        {
            ui::Box first(nullptr, new ui::VLayout());
            ui::Box second(nullptr, new ui::VLayout());
            auto child = std::make_unique<FactoryTrackedControl>(&destroyed);
            FactoryTrackedControl* raw = child.get();
            borrowedOwner = std::make_unique<FactoryTrackedControl>(&destroyed);
            borrowedRaw = borrowedOwner.get();
            CHECK(first.AddOwnedItem(std::move(child)));
            CHECK(first.AddBorrowedItem(borrowedRaw));
            CHECK(first.DetachOwnedItem(nullptr) == nullptr);
            CHECK(first.DetachOwnedItem(borrowedRaw) == nullptr);
            CHECK(first.GetItemCount() == 2);
            CHECK(borrowedRaw->GetParent() == &first);

            std::unique_ptr<ui::Control> detached = first.DetachOwnedItem(raw);
            REQUIRE(detached.get() == raw);
            CHECK(first.GetItemCount() == 1);
            CHECK(!first.IsItemOwned(raw));
            CHECK(raw->GetParent() == nullptr);
            CHECK(destroyed == 0);
            CHECK(first.DetachOwnedItem(raw) == nullptr);

            CHECK(second.AddOwnedItem(std::move(detached)));
            CHECK(second.IsItemOwned(raw));
            CHECK(raw->GetParent() == &second);

            std::unique_ptr<ui::Control> redetached = second.DetachOwnedItem(raw);
            REQUIRE(redetached.get() == raw);
            second.RemoveAllItems();
            CHECK(destroyed == 0);
            redetached.reset();
            CHECK(destroyed == 1);
            CHECK(first.RemoveItem(borrowedRaw));
            CHECK(borrowedRaw->GetParent() == nullptr);
        }
        borrowedOwner.reset();
        CHECK(destroyed == 2);
    }

    // Legacy ReleaseItem transfers an owned child back to the caller and
    // preserves reattachment without intermediate destruction.
    {
        int destroyed = 0;
        ui::Box first(nullptr, new ui::VLayout());
        ui::Box second(nullptr, new ui::VLayout());
        auto child = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = child.get();
        CHECK(first.AddOwnedItem(std::move(child)));
        ui::Control* released = first.ReleaseItem(raw);
        CHECK(released == raw);
        CHECK(first.GetItemCount() == 0);
        CHECK(raw->GetParent() == nullptr);
        CHECK(destroyed == 0);
        std::unique_ptr<ui::Control> reowned(released);
        CHECK(second.AddOwnedItem(std::move(reowned)));
        CHECK(second.IsItemOwned(raw));
        CHECK(raw->GetParent() == &second);
        second.RemoveAllItems();
        CHECK(destroyed == 1);
    }

    // ReleaseItem on a borrowed child returns the same borrow without taking
    // ownership.
    {
        int destroyed = 0;
        auto ownerChild = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = ownerChild.get();
        ui::Box box(nullptr, new ui::VLayout());
        CHECK(box.AddBorrowedItem(raw));
        CHECK(box.ReleaseItem(raw) == raw);
        CHECK(raw->GetParent() == nullptr);
        CHECK(destroyed == 0);
        ownerChild.reset();
        CHECK(destroyed == 1);
    }

    // ListBox maintains its list-item owner/index bookkeeping for explicit
    // borrowed children without claiming ownership.
    {
        auto item = std::make_unique<ui::ListBoxItemV>(nullptr);
        item->SetName("borrowed-list-item");
        ui::ListBox list(nullptr, new ui::VLayout());
        auto* listItem = dynamic_cast<ui::IListBoxItem*>(item.get());
        REQUIRE(listItem != nullptr);
        CHECK(list.AddBorrowedItem(item.get()));
        CHECK(listItem->GetOwner() == &list);
        CHECK(listItem->GetListBoxIndex() == 0);
        CHECK(!list.IsItemOwned(item.get()));
        CHECK(list.RemoveItem(item.get()));
        CHECK(listItem->GetOwner() == nullptr);
        CHECK(list.GetItemCount() == 0);
        CHECK(item->GetParent() == nullptr);
    }

    // DetachOwnedItem preserves ListBox item bookkeeping for owned list items.
    {
        auto item = std::make_unique<ui::ListBoxItemV>(nullptr);
        item->SetName("owned-list-item");
        ui::ListBox list(nullptr, new ui::VLayout());
        auto* listItem = dynamic_cast<ui::IListBoxItem*>(item.get());
        REQUIRE(listItem != nullptr);
        ui::ListBoxItemV* rawItem = item.get();
        CHECK(list.AddOwnedItem(std::move(item)));
        CHECK(listItem->GetOwner() == &list);
        CHECK(listItem->GetListBoxIndex() == 0);
        std::unique_ptr<ui::Control> detached = list.DetachOwnedItem(rawItem);
        REQUIRE(detached.get() == rawItem);
        CHECK(list.GetItemCount() == 0);
        CHECK(listItem->GetOwner() == nullptr);
        CHECK(rawItem->GetParent() == nullptr);
        CHECK(list.DetachOwnedItem(rawItem) == nullptr);
    }

    // Mixed owned/borrowed bulk removal: each owned child is destroyed once,
    // borrowed children survive and lose their parent link, and reusable pool
    // slots do not duplicate or drop ownership after partial removals.
    {
        int ownedDestroyed = 0;
        auto borrowed = std::make_unique<FactoryTrackedControl>(&ownedDestroyed);
        FactoryTrackedControl* pBorrowed = borrowed.get();
        ui::Box box(nullptr, new ui::VLayout());
        auto c0 = std::make_unique<FactoryTrackedControl>(&ownedDestroyed);
        auto c1 = std::make_unique<FactoryTrackedControl>(&ownedDestroyed);
        auto c2 = std::make_unique<FactoryTrackedControl>(&ownedDestroyed);
        FactoryTrackedControl* p0 = c0.get();
        FactoryTrackedControl* p1 = c1.get();
        FactoryTrackedControl* p2 = c2.get();
        CHECK(box.AddOwnedItem(std::move(c0)));
        CHECK(box.AddBorrowedItem(pBorrowed));
        CHECK(box.AddOwnedItemAt(std::move(c1), 2));
        CHECK(box.AddOwnedItem(std::move(c2)));
        CHECK(box.GetItemCount() == 4);
        CHECK(box.IsItemOwned(p0));
        CHECK(!box.IsItemOwned(pBorrowed));
        CHECK(box.IsItemOwned(p1));
        CHECK(box.IsItemOwned(p2));

        CHECK(box.RemoveItem(p1));
        CHECK(ownedDestroyed == 1);
        CHECK(box.GetItemCount() == 3);
        CHECK(!box.IsItemOwned(p1));

        // Reusing the freed owner slot must keep all remaining children indexed.
        auto c3 = std::make_unique<FactoryTrackedControl>(&ownedDestroyed);
        FactoryTrackedControl* p3 = c3.get();
        CHECK(box.AddOwnedItem(std::move(c3)));
        CHECK(box.IsItemOwned(p0));
        CHECK(box.IsItemOwned(p2));
        CHECK(box.IsItemOwned(p3));
        CHECK(box.GetItemCount() == 4);

        box.RemoveAllItems();
        CHECK(box.GetItemCount() == 0);
        CHECK(ownedDestroyed == 4);
        CHECK(pBorrowed->GetParent() == nullptr);
        CHECK(!box.IsItemOwned(p0));
        CHECK(!box.IsItemOwned(p3));
        borrowed.reset();
        CHECK(ownedDestroyed == 5);
    }

    // Repeated churn exercises tombstones/reuse and preserves exact counts.
    {
        int destroyed = 0;
        ui::Box box(nullptr, new ui::VLayout());
        for (int i = 0; i < 100; ++i) {
            auto child = std::make_unique<FactoryTrackedControl>(&destroyed);
            FactoryTrackedControl* raw = child.get();
            CHECK(box.AddOwnedItem(std::move(child)));
            if ((i % 2) == 0) {
                CHECK(box.RemoveItem(raw));
            }
        }
        const size_t expectedRemaining = 50;
        CHECK(box.GetItemCount() == expectedRemaining);
        CHECK(destroyed == 50);
        box.RemoveAllItems();
        CHECK(box.GetItemCount() == 0);
        CHECK(destroyed == 100);
    }
}

void TestBoxOwnedChildLifecycle()
{
    // Explicitly owned children are always owned even when the legacy
    // auto-destroy flag is disabled.
    {
        int destroyed = 0;
        auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
        box->SetAutoDestroyChild(false);
        auto first = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto second = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto third = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* firstRaw = first.get();
        CHECK(box->AddOwnedItem(std::move(first)));
        CHECK(box->IsItemOwned(firstRaw));
        CHECK(box->RemoveItem(firstRaw));
        CHECK(destroyed == 1);
        CHECK(box->AddOwnedItem(std::move(second)));
        box->RemoveAllItems();
        CHECK(destroyed == 2);
        CHECK(box->AddOwnedItem(std::move(third)));
        box.reset();
        CHECK(destroyed == 3);
    }

    // Borrowed mounting into a second container is rejected without taking
    // ownership or changing either container.
    {
        int destroyed = 0;
        auto owner = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = owner.get();
        ui::Box first(nullptr, new ui::VLayout());
        ui::Box second(nullptr, new ui::VLayout());
        CHECK(first.AddBorrowedItem(raw));
        CHECK(!second.AddBorrowedItem(raw));
        CHECK(first.GetItemCount() == 1);
        CHECK(second.GetItemCount() == 0);
        CHECK(raw->GetParent() == &first);
        CHECK(destroyed == 0);
        first.RemoveAllItems();
        CHECK(raw->GetParent() == nullptr);
        owner.reset();
        CHECK(destroyed == 1);
    }

    // Destroy callbacks see a detached child and a container that no longer
    // exposes the child, including the bulk-removal fast path.
    {
        int destroyed = 0;
        int callbacks = 0;
        auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
        ui::Box* boxRaw = box.get();
        auto first = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* firstRaw = first.get();
        first->AttachDestroy([boxRaw, firstRaw, &callbacks](const ui::EventArgs& args) {
            ++callbacks;
            CHECK(args.GetSender() == firstRaw);
            CHECK(firstRaw->GetParent() == nullptr);
            CHECK(boxRaw->GetItemCount() == 0);
            CHECK(!boxRaw->IsItemOwned(firstRaw));
            return true;
        });
        CHECK(box->AddOwnedItem(std::move(first)));
        CHECK(box->RemoveItem(firstRaw));
        CHECK(callbacks == 1);
        CHECK(destroyed == 1);

        auto second = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto third = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* secondRaw = second.get();
        FactoryTrackedControl* thirdRaw = third.get();
        second->AttachDestroy([boxRaw, secondRaw, &callbacks](const ui::EventArgs&) {
            ++callbacks;
            CHECK(secondRaw->GetParent() == nullptr);
            CHECK(boxRaw->GetItemCount() == 0);
            return true;
        });
        third->AttachDestroy([boxRaw, thirdRaw, &callbacks](const ui::EventArgs&) {
            ++callbacks;
            CHECK(thirdRaw->GetParent() == nullptr);
            CHECK(boxRaw->GetItemCount() == 0);
            return true;
        });
        CHECK(box->AddOwnedItem(std::move(second)));
        CHECK(box->AddOwnedItem(std::move(third)));
        box->RemoveAllItems();
        CHECK(callbacks == 3);
        CHECK(destroyed == 3);
    }

    // ListBox owned items stay explicitly owned under the same semantics and
    // are destroyed exactly once on removal.
    {
        int destroyed = 0;
        ui::ListBox list(nullptr, new ui::VLayout());
        list.SetAutoDestroyChild(false);
        auto item = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* rawItem = item.get();
        CHECK(list.AddOwnedItem(std::move(item)));
        CHECK(list.IsItemOwned(rawItem));
        CHECK(list.RemoveItem(rawItem));
        CHECK(destroyed == 1);
        CHECK(list.GetItemCount() == 0);
    }

    // Mixed owned/borrowed bulk removal uses the general path; callbacks still
    // observe an empty container and children added during a callback survive.
    {
        int destroyed = 0;
        int callbacks = 0;
        auto borrowedOwner = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* borrowedRaw = borrowedOwner.get();
        auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
        ui::Box* boxRaw = box.get();
        auto owned = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto replacement = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* replacementRaw = replacement.get();
        owned->AttachDestroy([boxRaw, &callbacks](const ui::EventArgs&) {
            ++callbacks;
            CHECK(boxRaw->GetItemCount() == 0);
            return true;
        });
        CHECK(box->AddOwnedItem(std::move(owned)));
        CHECK(box->AddBorrowedItem(borrowedRaw));
        box->RemoveAllItems();
        CHECK(callbacks == 1);
        CHECK(destroyed == 1);
        CHECK(borrowedRaw->GetParent() == nullptr);
        CHECK(box->GetItemCount() == 0);

        auto ownedAgain = std::make_unique<FactoryTrackedControl>(&destroyed);
        ownedAgain->AttachDestroy([boxRaw, &replacement, replacementRaw, &callbacks](const ui::EventArgs&) {
            ++callbacks;
            CHECK(boxRaw->GetItemCount() == 0);
            CHECK(boxRaw->AddOwnedItem(std::move(replacement)));
            CHECK(boxRaw->GetItemAt(0) == replacementRaw);
            return true;
        });
        CHECK(box->AddOwnedItem(std::move(ownedAgain)));
        CHECK(box->AddBorrowedItem(borrowedRaw));
        box->RemoveAllItems();
        CHECK(callbacks == 2);
        CHECK(destroyed == 2);
        CHECK(borrowedRaw->GetParent() == nullptr);
        CHECK(box->GetItemCount() == 1);
        CHECK(box->GetItemAt(0) == replacementRaw);
        CHECK(box->IsItemOwned(replacementRaw));
        box.reset();
        CHECK(destroyed == 3);
        borrowedOwner.reset();
        CHECK(destroyed == 4);
    }
}

void TestBorrowedChildInvalidation()
{
    // A borrowed child destroyed before the container is unlinked immediately,
    // so every Box operation only sees live children.
    {
        int destroyed = 0;
        auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
        auto survivorOwner = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto victimOwner = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto ownedOwner = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* survivor = survivorOwner.get();
        FactoryTrackedControl* owned = ownedOwner.get();
        CHECK(box->AddBorrowedItem(survivor));
        CHECK(box->AddBorrowedItem(victimOwner.get()));
        CHECK(box->AddOwnedItem(std::move(ownedOwner)));
        CHECK(box->GetItemCount() == 3);

        victimOwner.reset();
        CHECK(destroyed == 1);
        CHECK(box->GetItemCount() == 2);
        CHECK(box->GetItemAt(0) == survivor);
        CHECK(box->GetItemAt(1) == owned);
        CHECK(box->GetItemAt(2) == nullptr);
        CHECK(box->GetItemIndex(survivor) == 0);
        CHECK(box->GetItemIndex(owned) == 1);
        CHECK(!box->IsItemOwned(survivor));
        CHECK(box->IsItemOwned(owned));

        CHECK(box->SetItemIndex(owned, 0));
        CHECK(box->GetItemAt(0) == owned);
        CHECK(box->GetItemAt(1) == survivor);
        box->SetPos(ui::UiRect(0, 0, 200, 200));
        (void)box->EstimateSize(ui::UiSize(200, 200));
        (void)box->FindSelectable(0);
        ui::ControlFinder finder;
        finder.SetRoot(box.get());
        ui::UiPoint pt(50, 50);
        CHECK(box->FindControl(ui::ControlFinder::FindControlFromPoint, &pt,
                               UIFIND_VISIBLE | UIFIND_HITTEST, pt) != nullptr);
        survivor->SetVisible(false);
        owned->SetVisible(false);
        box->PaintChild(nullptr, ui::UiRect(0, 0, 200, 200));
        box->OnLanguageChanged();
        box->ClearImageCache();

        CHECK(box->RemoveItem(owned));
        CHECK(destroyed == 2);
        CHECK(box->GetItemCount() == 1);
        CHECK(box->GetItemAt(0) == survivor);
        box->RemoveAllItems();
        CHECK(box->GetItemCount() == 0);
        CHECK(destroyed == 2);
        box.reset();
        CHECK(destroyed == 2);
        survivorOwner.reset();
        CHECK(destroyed == 3);
    }

    // A borrowed child survives container teardown and loses its parent link.
    {
        int destroyed = 0;
        auto borrowed = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* raw = borrowed.get();
        {
            auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
            CHECK(box->AddBorrowedItem(raw));
            CHECK(raw->GetParent() == box.get());
        }
        CHECK(destroyed == 0);
        CHECK(raw->GetParent() == nullptr);
        borrowed.reset();
        CHECK(destroyed == 1);
    }

    // ListBox borrowed items are unlinked with index/selection bookkeeping.
    {
        int destroyed = 0;
        auto list = std::make_unique<ui::ListBox>(nullptr, new ui::VLayout());
        auto first = std::make_unique<TrackedListBoxItem>(&destroyed);
        auto second = std::make_unique<TrackedListBoxItem>(&destroyed);
        auto* firstItem = dynamic_cast<ui::IListBoxItem*>(first.get());
        auto* secondItem = dynamic_cast<ui::IListBoxItem*>(second.get());
        REQUIRE(firstItem != nullptr);
        REQUIRE(secondItem != nullptr);
        CHECK(list->AddBorrowedItem(first.get()));
        CHECK(list->AddBorrowedItem(second.get()));
        CHECK(secondItem->GetListBoxIndex() == 1);
        list->SetCurSel(1);

        first.reset();
        CHECK(destroyed == 1);
        CHECK(list->GetItemCount() == 1);
        CHECK(list->GetItemAt(0) == second.get());
        CHECK(secondItem->GetListBoxIndex() == 0);
        CHECK(list->GetCurSel() == 0);
        list->RemoveAllItems();
        CHECK(list->GetItemCount() == 0);
        CHECK(second->GetParent() == nullptr);
        list.reset();
        CHECK(destroyed == 1);
    }
}

void TestReentrantBoxRemovalInsertion()
{
    // A destroy callback may remove another child and insert a replacement
    // while the original removal is still completing.
    {
        int destroyed = 0;
        int callbacks = 0;
        auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
        ui::Box* boxRaw = box.get();
        auto first = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto second = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto third = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* firstRaw = first.get();
        FactoryTrackedControl* secondRaw = second.get();
        FactoryTrackedControl* thirdRaw = third.get();
        FactoryTrackedControl* insertedRaw = nullptr;
        first->AttachDestroy([&](const ui::EventArgs&) {
            ++callbacks;
            CHECK(boxRaw->GetItemIndex(firstRaw) == ui::Box::InvalidIndex);
            CHECK(boxRaw->RemoveItem(secondRaw));
            auto inserted = std::make_unique<FactoryTrackedControl>(&destroyed);
            insertedRaw = inserted.get();
            CHECK(boxRaw->AddOwnedItem(std::move(inserted)));
            CHECK(boxRaw->GetItemCount() == 2);
            return true;
        });
        CHECK(box->AddOwnedItem(std::move(first)));
        CHECK(box->AddOwnedItem(std::move(second)));
        CHECK(box->AddOwnedItem(std::move(third)));
        CHECK(box->RemoveItem(firstRaw));
        CHECK(callbacks == 1);
        CHECK(destroyed == 2);
        CHECK(box->GetItemCount() == 2);
        CHECK(box->GetItemAt(0) == thirdRaw);
        CHECK(box->GetItemAt(1) == insertedRaw);
        CHECK(box->IsItemOwned(thirdRaw));
        CHECK(box->IsItemOwned(insertedRaw));
        box.reset();
        CHECK(destroyed == 4);
    }

    // During bulk removal a callback may destroy an unvisited borrowed sibling
    // and insert a replacement; the container stays consistent.
    {
        int destroyed = 0;
        int callbacks = 0;
        auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
        ui::Box* boxRaw = box.get();
        auto owned = std::make_unique<FactoryTrackedControl>(&destroyed);
        auto borrowed = std::make_unique<FactoryTrackedControl>(&destroyed);
        FactoryTrackedControl* borrowedRaw = borrowed.get();
        owned->AttachDestroy([&](const ui::EventArgs&) {
            ++callbacks;
            CHECK(boxRaw->GetItemCount() == 0);
            borrowed.reset();
            auto replacement = std::make_unique<FactoryTrackedControl>(&destroyed);
            CHECK(boxRaw->AddOwnedItem(std::move(replacement)));
            return true;
        });
        CHECK(box->AddOwnedItem(std::move(owned)));
        CHECK(box->AddBorrowedItem(borrowedRaw));
        box->RemoveAllItems();
        CHECK(callbacks == 1);
        CHECK(destroyed == 2);
        CHECK(box->GetItemCount() == 1);
        FactoryTrackedControl* replacementRaw =
            dynamic_cast<FactoryTrackedControl*>(box->GetItemAt(0));
        REQUIRE(replacementRaw != nullptr);
        CHECK(box->IsItemOwned(replacementRaw));
        box.reset();
        CHECK(destroyed == 3);
    }
}

void TestExplicitOwnershipIgnoresAutoDestroyFlag()
{
    for (const bool autoDestroy : { false, true }) {
        // Explicit Box owners are removed, bulk-removed and destroyed once.
        {
            int destroyed = 0;
            auto box = std::make_unique<ui::Box>(nullptr, new ui::VLayout());
            box->SetAutoDestroyChild(autoDestroy);
            auto first = std::make_unique<FactoryTrackedControl>(&destroyed);
            FactoryTrackedControl* firstRaw = first.get();
            CHECK(box->AddOwnedItem(std::move(first)));
            CHECK(box->IsItemOwned(firstRaw));
            CHECK(box->RemoveItem(firstRaw));
            CHECK(destroyed == 1);

            CHECK(box->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&destroyed)));
            CHECK(box->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&destroyed)));
            box->RemoveAllItems();
            CHECK(destroyed == 3);
            CHECK(box->GetItemCount() == 0);

            CHECK(box->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&destroyed)));
            box.reset();
            CHECK(destroyed == 4);
        }

        // Explicit ListBox owners clear list-item bookkeeping and are destroyed
        // once on removal, bulk removal and container destruction.
        {
            int destroyed = 0;
            int clearedOwners = 0;
            auto list = std::make_unique<ui::ListBox>(nullptr, new ui::VLayout());
            list->SetAutoDestroyChild(autoDestroy);

            auto first = std::make_unique<TrackedListBoxItem>(&destroyed, &clearedOwners);
            TrackedListBoxItem* firstRaw = first.get();
            auto* firstItem = dynamic_cast<ui::IListBoxItem*>(first.get());
            REQUIRE(firstItem != nullptr);
            CHECK(list->AddOwnedItem(std::move(first)));
            CHECK(list->IsItemOwned(firstRaw));
            CHECK(firstItem->GetOwner() == list.get());
            CHECK(firstItem->GetListBoxIndex() == 0);
            CHECK(list->RemoveItem(firstRaw));
            CHECK(destroyed == 1);
            CHECK(clearedOwners == 1);
            CHECK(list->GetItemCount() == 0);

            auto second = std::make_unique<TrackedListBoxItem>(&destroyed, &clearedOwners);
            TrackedListBoxItem* secondRaw = second.get();
            CHECK(list->AddOwnedItem(std::move(second)));
            list->RemoveAllItems();
            CHECK(destroyed == 2);
            CHECK(clearedOwners == 2);
            CHECK(list->GetItemCount() == 0);

            auto third = std::make_unique<TrackedListBoxItem>(&destroyed, &clearedOwners);
            TrackedListBoxItem* thirdRaw = third.get();
            CHECK(list->AddOwnedItem(std::move(third)));
            CHECK(list->IsItemOwned(thirdRaw));
            list.reset();
            CHECK(destroyed == 3);
            CHECK(clearedOwners == 3);
        }
    }
}

void TestTreeViewChildNodeValidation()
{
    int destroyed = 0;
    auto* pTree = new ui::TreeView(nullptr);
    pTree->SetAutoDestroyChild(false);
    ui::TreeNode* pRoot = pTree->GetRootNode();
    REQUIRE(pRoot != nullptr);

    auto* pFirst = new TrackedTreeNode(&destroyed);
    auto* pSecond = new TrackedTreeNode(&destroyed);
    auto* pOrphan = new TrackedTreeNode(&destroyed);
    CHECK(pRoot->AddChildNode(pFirst));
    CHECK(pRoot->AddChildNodeAt(pSecond, pRoot->GetChildNodeCount()));
    CHECK(pTree->IsItemOwned(pFirst));
    CHECK(pTree->IsItemOwned(pSecond));
    CHECK(pTree->GetItemAt(0) == pFirst);
    CHECK(pTree->GetItemAt(1) == pSecond);

    // Invalid or already-owned mounts are rejected before ownership transfer.
    CHECK(!pRoot->AddChildNode(nullptr));
    CHECK(!pRoot->AddChildNode(pRoot));
    CHECK(!pFirst->AddChildNode(pFirst));
    CHECK(!pFirst->AddChildNode(pRoot));
    CHECK(!pFirst->AddChildNode(pSecond));
    CHECK(!pRoot->AddChildNodeAt(pOrphan, 5));
    CHECK(destroyed == 0);
    CHECK(pOrphan->GetTreeView() == nullptr);
    CHECK(pOrphan->GetParentNode() == nullptr);
    CHECK(pOrphan->GetParent() == nullptr);
    CHECK(pTree->GetItemCount() == 2);

    auto* pOtherTree = new ui::TreeView(nullptr);
    auto* pForeign = new TrackedTreeNode(&destroyed);
    CHECK(pOtherTree->GetRootNode()->AddChildNode(pForeign));
    CHECK(!pFirst->AddChildNode(pForeign));
    CHECK(pForeign->GetTreeView() == pOtherTree);
    CHECK(pForeign->GetParentNode() == pOtherTree->GetRootNode());
    CHECK(pFirst->GetChildNodeCount() == 0);
    CHECK(destroyed == 0);

    // Descendants are owned as well; removing the parent removes the subtree.
    CHECK(pFirst->AddChildNode(pOrphan));
    CHECK(pTree->IsItemOwned(pOrphan));
    CHECK(pFirst->GetChildNodeCount() == 1);
    CHECK(pRoot->RemoveChildNode(pFirst));
    CHECK(destroyed == 2);
    CHECK(pRoot->GetChildNodeCount() == 1);
    CHECK(pRoot->GetChildNode(0) == pSecond);
    CHECK(pTree->GetItemCount() == 1);

    CHECK(pRoot->RemoveChildNode(pSecond));
    CHECK(destroyed == 3);
    CHECK(pTree->GetItemCount() == 0);

    delete pTree;
    CHECK(destroyed == 3);
    delete pOtherTree;
    CHECK(destroyed == 4);
}

void TestTreeGridNodeOwnership()
{
    ui::Window window;
    window.SetResourcePath(ui::GlobalManager::Instance().GetResourcePath());
    ui::TreeGrid grid(&window);
    ui::TreeGridColumn column;
    column.nColumnId = 1;
    column.strTitle = "Name";
    column.nWidth = 120;
    grid.AddColumn(column);
    grid.Init();
    REQUIRE(grid.IsInited());

    ui::TreeGridNode* pRoot = grid.GetRootNode();
    REQUIRE(pRoot != nullptr);
    ui::TreeGridNode* pParent = grid.AddNode(nullptr);
    ui::TreeGridNode* pChild = grid.AddNode(pParent);
    ui::TreeGridNode* pGrandchild = grid.AddNode(pChild);
    REQUIRE(pParent != nullptr);
    REQUIRE(pChild != nullptr);
    REQUIRE(pGrandchild != nullptr);
    CHECK(grid.SetNodeExpand(pParent, true));
    CHECK(grid.SetNodeExpand(pChild, true));
    CHECK(grid.SelectNode(pGrandchild, true, false));
    CHECK(grid.IsNodeSelected(pGrandchild));
    CHECK(grid.GetSelectNodeCount() == 1);

    // Invalid insertions are rejected without changing or deleting nodes.
    CHECK(pParent->AddChildNode(nullptr) == nullptr);
    CHECK(pParent->AddChildNode(pParent) == nullptr);
    CHECK(pParent->AddChildNode(pRoot) == nullptr);
    CHECK(pParent->AddChildNode(pChild) == nullptr);
    CHECK(pChild->AddChildNode(pParent) == nullptr);
    CHECK(pParent->GetParentNode() == pRoot);
    CHECK(pChild->GetParentNode() == pParent);
    CHECK(pRoot->GetChildNodeCount() == 1);
    CHECK(pParent->GetChildNodeCount() == 1);

    // A detached parent graph within the same grid is not an attach point.
    auto detachedParent = std::make_unique<ui::TreeGridNode>(&grid);
    auto detachedChild = std::make_unique<ui::TreeGridNode>(&grid);
    CHECK(detachedParent->AddChildNode(detachedChild.get()) == nullptr);
    CHECK(detachedChild->GetParentNode() == nullptr);
    CHECK(detachedParent->GetChildNodeCount() == 0);

    // Cross-tree insertion is rejected and the foreign node stays put.
    ui::TreeGrid other(&window);
    ui::TreeGridNode* pForeign = other.AddNode(nullptr);
    REQUIRE(pForeign != nullptr);
    CHECK(pParent->AddChildNode(pForeign) == nullptr);
    CHECK(pForeign->GetTreeGrid() == &other);
    CHECK(pForeign->GetParentNode() == other.GetRootNode());

    // Moving an existing subtree to another parent in the same tree preserves
    // ownership and updates depths and row bookkeeping.
    CHECK(pRoot->AddChildNode(pChild) != nullptr);
    CHECK(pParent->GetChildNodeCount() == 0);
    CHECK(pParent->GetParentNode() == pRoot);
    CHECK(pChild->GetParentNode() == pRoot);
    CHECK(pGrandchild->GetParentNode() == pChild);
    CHECK(pParent->GetDepth() == 1);
    CHECK(pChild->GetDepth() == 1);
    CHECK(pGrandchild->GetDepth() == 2);
    CHECK(grid.IsNodeSelected(pGrandchild));
    CHECK(grid.SelectNode(pChild, true, false));
    CHECK(grid.GetSelectNodeAt(0) == pChild);
    CHECK(grid.SelectNode(pParent, true, false));
    CHECK(grid.GetSelectNodeAt(0) == pParent);

    // Removing a subtree clears row observers and rebuilds the cached list.
    CHECK(!grid.RemoveNode(pRoot));
    CHECK(grid.RemoveNode(pChild));
    CHECK(grid.SelectNode(pParent, true, false));
    ui::TreeGridNode* pReplacement = grid.AddNode(nullptr);
    REQUIRE(pReplacement != nullptr);
    CHECK(grid.SelectNode(pReplacement, true, false));
    CHECK(grid.GetSelectNodeAt(0) == pReplacement);

    grid.RemoveAllNodes();
    CHECK(pRoot->GetChildNodeCount() == 0);
    ui::TreeGridNode* pNewRootChild = grid.AddNode(nullptr);
    REQUIRE(pNewRootChild != nullptr);
    CHECK(grid.SelectNode(pNewRootChild, true, false));
}

void TestShadowAndWindowRootOwnership()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());

    // Shadow carries the XML root through the shadow container and hands the
    // single owner back on detach without deleting either object.
    {
        int destroyed = 0;
        ui::Shadow shadow(&window);
        auto root = std::make_unique<ui::Box>(&window, new ui::VLayout());
        root->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&destroyed));
        ui::Box* rootRaw = root.get();
        std::unique_ptr<ui::Box> shadowBox = shadow.AttachShadowOwned(std::move(root));
        REQUIRE(shadowBox != nullptr);
        CHECK(shadow.HasShadowBox());
        CHECK(shadow.GetShadowBox() == shadowBox.get());
        CHECK(shadow.GetAttachedXmlRoot() == rootRaw);
        CHECK(shadowBox->GetItemCount() == 1);
        CHECK(shadowBox->GetItemAt(0) == rootRaw);
        CHECK(destroyed == 0);

        std::unique_ptr<ui::Box> detached = shadow.DetachShadowOwned();
        REQUIRE(detached.get() == rootRaw);
        CHECK(!shadow.HasShadowBox());
        CHECK(shadow.GetShadowBox() == nullptr);
        CHECK(shadow.GetAttachedXmlRoot() == nullptr);
        shadowBox.reset();
        CHECK(destroyed == 0);
        detached.reset();
        CHECK(destroyed == 1);
    }

    // WindowRoot replaces and clears roots with exclusive ownership.
    {
        int destroyed = 0;
        ui::WindowRoot root(&window);
        auto first = std::make_unique<ui::Box>(&window, new ui::VLayout());
        first->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&destroyed));
        ui::Box* firstRaw = first.get();
        auto second = std::make_unique<ui::Box>(&window, new ui::VLayout());
        second->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&destroyed));
        ui::Box* secondRaw = second.get();

        CHECK(root.AttachBoxOwned(std::move(first)));
        CHECK(root.GetRoot() == firstRaw);
        CHECK(destroyed == 0);
        CHECK(root.AttachBoxOwned(std::move(second)));
        CHECK(root.GetRoot() == secondRaw);
        CHECK(destroyed == 1);
        CHECK(root.AttachBoxOwned(nullptr));
        CHECK(root.GetRoot() == nullptr);
        CHECK(destroyed == 2);
    }
}

void TestOwnedWindowRootHandoff()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());

    int trackedDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&trackedDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "OwnedRootTracked") {
                return std::make_unique<FactoryTrackedControl>(&trackedDestroyed);
            }
            return nullptr;
        });

    // The owning builder path transfers the detached root directly into a Box
    // owner with no raw release handoff, and WindowRoot takes exclusive ownership.
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window shadow_attached='false'><VBox name='owned_root'>"
            "<OwnedRootTracked name='tracked'/></VBox></Window>"));
        std::unique_ptr<ui::Control> pControl = builder.CreateControlsOwned(&window);
        REQUIRE(pControl != nullptr);
        CHECK(trackedDestroyed == 0);
        std::unique_ptr<ui::Box> pRoot = builder.ToBoxOwned(std::move(pControl));
        REQUIRE(pRoot != nullptr);
        ui::Box* pRootRaw = pRoot.get();
        CHECK(pRootRaw->GetName() == "owned_root");
        CHECK(pRootRaw->GetItemCount() == 1);
        CHECK(trackedDestroyed == 0);

        ui::WindowRoot root(&window);
        ui::ControlFinder finder;
        root.SetControlFinder(&finder);
        CHECK(root.AttachBoxOwned(std::move(pRoot)));
        CHECK(root.GetRoot() == pRootRaw);
        CHECK(root.GetXmlRoot() == pRootRaw);
        CHECK(finder.GetRoot() == pRootRaw);
        CHECK(trackedDestroyed == 0);
        CHECK(root.AttachBoxOwned(nullptr));
        CHECK(root.GetRoot() == nullptr);
        CHECK(finder.GetRoot() == nullptr);
        CHECK(trackedDestroyed == 1);
    }

    // Owning callback factories are adopted without an intermediate raw owner.
    int ownedCallbackDestroyed = 0;
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window><VBox><OwnedCallbackNode/></VBox></Window>"));
        std::unique_ptr<ui::Control> pControl = builder.CreateControlsOwned(
            &window,
            [&ownedCallbackDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
                if (name == "OwnedCallbackNode") {
                    return std::make_unique<FactoryTrackedControl>(&ownedCallbackDestroyed);
                }
                return nullptr;
            });
        std::unique_ptr<ui::Box> pRoot = builder.ToBoxOwned(std::move(pControl));
        REQUIRE(pRoot != nullptr);
        CHECK(ownedCallbackDestroyed == 0);
        pRoot.reset();
        CHECK(ownedCallbackDestroyed == 1);
    }

    // Legacy raw callbacks are still adopted immediately by the owning path.
    int legacyCallbackDestroyed = 0;
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window><VBox><LegacyOwnedNode/></VBox></Window>"));
        std::unique_ptr<ui::Control> pControl = builder.CreateControlsOwned(
            &window,
            [&legacyCallbackDestroyed](const std::string& name) -> ui::Control* {
                if (name == "LegacyOwnedNode") {
                    return new FactoryTrackedControl(&legacyCallbackDestroyed);
                }
                return nullptr;
            });
        std::unique_ptr<ui::Box> pRoot = builder.ToBoxOwned(std::move(pControl));
        REQUIRE(pRoot != nullptr);
        CHECK(legacyCallbackDestroyed == 0);
        pRoot.reset();
        CHECK(legacyCallbackDestroyed == 1);
    }

    // Additional unattached top-level nodes are released by the owned path.
    int siblingDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&siblingDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "OwnedSiblingNode") {
                return std::make_unique<FactoryTrackedControl>(&siblingDestroyed);
            }
            return nullptr;
        });
    {
        ui::WindowBuilder builder;
        REQUIRE(builder.ParseXmlData(
            "<Window><VBox name='first'><OwnedSiblingNode/></VBox>"
            "<VBox name='second'><OwnedSiblingNode/></VBox></Window>"));
        std::unique_ptr<ui::Control> pControl = builder.CreateControlsOwned(&window);
        std::unique_ptr<ui::Box> pRoot = builder.ToBoxOwned(std::move(pControl));
        REQUIRE(pRoot != nullptr);
        CHECK(pRoot->GetName() == "first");
        CHECK(siblingDestroyed == 1);
        pRoot.reset();
        CHECK(siblingDestroyed == 2);
    }

    // Null and non-Box roots are rejected and destroyed exactly once.
    int rejectedDestroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&rejectedDestroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "RejectedOwnedRoot") {
                return std::make_unique<FactoryTrackedControl>(&rejectedDestroyed);
            }
            return nullptr;
        });
    {
        ui::WindowBuilder builder;
        std::unique_ptr<ui::Control> emptyControl;
        CHECK(builder.ToBoxOwned(std::move(emptyControl)) == nullptr);

        REQUIRE(builder.ParseXmlData(
            "<Window><RejectedOwnedRoot name='not_box'/></Window>"));
        std::unique_ptr<ui::Control> pControl = builder.CreateControlsOwned(&window);
        REQUIRE(pControl != nullptr);
        CHECK(dynamic_cast<ui::Box*>(pControl.get()) == nullptr);
        CHECK(builder.ToBoxOwned(std::move(pControl)) == nullptr);
        CHECK(rejectedDestroyed == 1);

        ui::WindowBuilder emptyBuilder;
        REQUIRE(emptyBuilder.ParseXmlData("<Window/>"));
        CHECK(emptyBuilder.CreateControlsOwned(&window) == nullptr);
    }

    // WindowRoot passes the XML root through the shadow container with a single
    // owner and updates the control finder root on each transition.
    int shadowChildDestroyed = 0;
    {
        ui::WindowRoot root(&window);
        ui::ControlFinder finder;
        root.SetControlFinder(&finder);
        root.CreateShadow(true);
        ui::Shadow* pShadow = root.GetShadow();
        REQUIRE(pShadow != nullptr);

        auto xmlRoot = std::make_unique<ui::Box>(&window, new ui::VLayout());
        ui::Box* xmlRootRaw = xmlRoot.get();
        xmlRoot->AddOwnedItem(std::make_unique<FactoryTrackedControl>(&shadowChildDestroyed));

        std::unique_ptr<ui::Box> shadowRoot = root.AttachShadowOwned(std::move(xmlRoot));
        REQUIRE(shadowRoot != nullptr);
        CHECK(shadowRoot.get() != xmlRootRaw);
        CHECK(pShadow->HasShadowBox());
        CHECK(pShadow->GetAttachedXmlRoot() == xmlRootRaw);
        ui::Box* shadowRootRaw = shadowRoot.get();
        CHECK(root.AttachBoxOwned(std::move(shadowRoot)));
        CHECK(root.GetRoot() == shadowRootRaw);
        CHECK(root.GetXmlRoot() == xmlRootRaw);
        CHECK(finder.GetRoot() == shadowRootRaw);
        CHECK(shadowChildDestroyed == 0);
    }
    CHECK(shadowChildDestroyed == 1);
}

void TestXmlBoxLoadOwnership()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    int destroyed = 0;
    global.AddOwnedCreateControlCallback(
        [&destroyed](const std::string& name) -> std::unique_ptr<ui::Control> {
            if (name == "XmlBoxTracked") {
                return std::make_unique<FactoryTrackedControl>(&destroyed);
            }
            return nullptr;
        });

    const std::string unique = std::to_string(
        static_cast<unsigned long long>(std::chrono::steady_clock::now().time_since_epoch().count()));
    const std::filesystem::path xmlPath =
        std::filesystem::temp_directory_path() / ("dui_xmlbox_" + unique + ".xml");
    {
        std::ofstream out(xmlPath, std::ios::binary | std::ios::trunc);
        out << "<Window shadow_attached='false'><VBox name='content'>"
               "<XmlBoxTracked name='tracked'/></VBox></Window>";
    }

    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());
    {
        ui::XmlBox xmlBox(&window);
        xmlBox.SetXmlFilePath(ui::FilePath(xmlPath.string()));
        xmlBox.Init();
        REQUIRE(xmlBox.IsInited());
        REQUIRE(xmlBox.GetLastError().empty());
        REQUIRE(xmlBox.GetItemCount() == 1);
        ui::Box* content = dynamic_cast<ui::Box*>(xmlBox.GetItemAt(0));
        REQUIRE(content != nullptr);
        CHECK(content->GetItemCount() == 1);
        CHECK(destroyed == 0);

        xmlBox.ClearXmlBox();
        CHECK(xmlBox.GetItemCount() == 0);
        CHECK(destroyed == 1);

        CHECK(xmlBox.SetXmlFilePath(ui::FilePath(xmlPath.string())));
        CHECK(xmlBox.GetItemCount() == 1);
        CHECK(destroyed == 1);

        const std::filesystem::path missingPath =
            std::filesystem::temp_directory_path() / ("dui_xmlbox_missing_" + unique + ".xml");
        CHECK(!xmlBox.SetXmlFilePath(ui::FilePath(missingPath.string())));
        CHECK(!xmlBox.GetLastError().empty());
        CHECK(xmlBox.GetItemCount() == 1);
        CHECK(destroyed == 1);

        xmlBox.ClearXmlBox();
        CHECK(destroyed == 2);
    }
    CHECK(destroyed == 2);
    std::error_code ignored;
    std::filesystem::remove(xmlPath, ignored);
}

void TestTreeViewChildNodeOrder()
{
    int destroyed = 0;
    ui::TreeView* pTree = new ui::TreeView(nullptr);
    ui::TreeNode* pRoot = pTree->GetRootNode();
    REQUIRE(pRoot != nullptr);
    auto* pGroup1 = new TrackedTreeNode(&destroyed);
    auto* pGroup2 = new TrackedTreeNode(&destroyed);
    auto* pProp1 = new TrackedTreeNode(&destroyed);
    auto* pProp2 = new TrackedTreeNode(&destroyed);
    auto* pProp3 = new TrackedTreeNode(&destroyed);
    CHECK(pRoot->AddChildNode(pGroup1));
    CHECK(pRoot->AddChildNode(pGroup2));
    CHECK(pGroup1->AddChildNode(pProp1));
    CHECK(pGroup1->AddChildNode(pProp2));
    CHECK(pGroup2->AddChildNode(pProp3));
    REQUIRE(pTree->GetItemCount() == 5);
    CHECK(pTree->IsItemOwned(pGroup1));
    CHECK(pTree->IsItemOwned(pProp1));
    auto checkFlat = [pTree](std::initializer_list<ui::Control*> expected) {
        CHECK(pTree->GetItemCount() == expected.size());
        size_t index = 0;
        for (ui::Control* pExpected : expected) {
            CHECK(pTree->GetItemAt(index) == pExpected);
            ++index;
        }
    };
    checkFlat({ pGroup1, pProp1, pProp2, pGroup2, pProp3 });

    // Reordering groups moves descendant nodes with their parent and never
    // changes ownership or parent links.
    CHECK(pRoot->ReorderChildNodes({ pGroup2, pGroup1 }));
    checkFlat({ pGroup2, pProp3, pGroup1, pProp1, pProp2 });
    CHECK(pRoot->GetChildNode(0) == pGroup2);
    CHECK(pRoot->GetChildNode(1) == pGroup1);
    CHECK(pTree->IsItemOwned(pGroup2));
    CHECK(pTree->IsItemOwned(pProp3));
    CHECK(pProp3->GetParentNode() == pGroup2);
    CHECK(pGroup1->GetParentNode() == pRoot);

    CHECK(pGroup1->ReorderChildNodes({ pProp2, pProp1 }));
    checkFlat({ pGroup2, pProp3, pGroup1, pProp2, pProp1 });
    CHECK(pGroup1->GetChildNode(0) == pProp2);
    CHECK(pGroup1->GetChildNode(1) == pProp1);
    CHECK(destroyed == 0);

    // Invalid permutations are rejected without changing order.
    CHECK(!pGroup1->ReorderChildNodes({ pProp1 }));
    CHECK(!pGroup1->ReorderChildNodes({ pProp1, pProp1 }));
    CHECK(!pGroup1->ReorderChildNodes({ pProp1, nullptr }));
    CHECK(!pGroup1->ReorderChildNodes({ static_cast<ui::TreeNode*>(pProp1),
                                        static_cast<ui::TreeNode*>(pProp3) }));
    checkFlat({ pGroup2, pProp3, pGroup1, pProp2, pProp1 });
    CHECK(destroyed == 0);

    // An ordinary control interleaved in the subtree block is detected and the
    // reorder is refused instead of moving the wrong list items.
    auto* pSeparator = new ui::Control(nullptr);
    CHECK(pTree->InsertControlBeforeNode(pProp1, pSeparator));
    CHECK(!pGroup1->ReorderChildNodes({ pProp1, pProp2 }));
    checkFlat({ pGroup2, pProp3, pGroup1, pProp2, pSeparator, pProp1 });
    CHECK(pTree->RemoveControl(pSeparator));
    checkFlat({ pGroup2, pProp3, pGroup1, pProp2, pProp1 });

    delete pTree;
    CHECK(destroyed == 5);
}

void TestTreeViewOwnershipHardening()
{
    int destroyed = 0;
    auto* pTree = new ui::TreeView(nullptr);
    ui::TreeNode* pRoot = pTree->GetRootNode();
    REQUIRE(pRoot != nullptr);
    auto* pA = new TrackedTreeNode(&destroyed);
    auto* pB = new TrackedTreeNode(&destroyed);
    auto* pChild = new TrackedTreeNode(&destroyed);
    auto* pOrphan = new TrackedTreeNode(&destroyed);
    auto* pFake = new TrackedTreeNode(&destroyed);
    auto* pNew = new TrackedTreeNode(&destroyed);
    REQUIRE(pRoot->AddChildNode(pA));
    REQUIRE(pRoot->AddChildNode(pB));
    REQUIRE(pA->AddChildNode(pChild));
    REQUIRE(pTree->GetItemCount() == 3);

    auto* pOtherTree = new ui::TreeView(nullptr);
    auto* pForeign = new TrackedTreeNode(&destroyed);
    REQUIRE(pOtherTree->GetRootNode()->AddChildNode(pForeign));

    // RemoveTreeNode rejects null, root, detached and cross-tree nodes without
    // touching the other tree.
    CHECK(!pTree->RemoveTreeNode(nullptr));
    CHECK(!pTree->RemoveTreeNode(pRoot));
    CHECK(!pTree->RemoveTreeNode(pForeign));
    CHECK(!pTree->RemoveTreeNode(pOrphan));
    CHECK(pOtherTree->GetRootNode()->GetChildNodeCount() == 1);
    CHECK(pOtherTree->GetItemCount() == 1);
    CHECK(pForeign->GetTreeView() == pOtherTree);
    CHECK(pForeign->GetParentNode() == pOtherTree->GetRootNode());
    CHECK(pTree->GetItemCount() == 3);

    // InsertControlBeforeNode only accepts nodes that belong to this TreeView.
    int controlDestroyed = 0;
    auto* pSeparator = new TrackedControl(&controlDestroyed);
    CHECK(!pTree->InsertControlBeforeNode(nullptr, pSeparator));
    CHECK(!pTree->InsertControlBeforeNode(pRoot, pSeparator));
    CHECK(!pTree->InsertControlBeforeNode(pForeign, pSeparator));
    CHECK(!pTree->InsertControlBeforeNode(pOrphan, pSeparator));
    CHECK(pOtherTree->GetItemCount() == 1);
    CHECK(pTree->GetItemCount() == 3);
    CHECK(pSeparator->GetParent() == nullptr);
    CHECK(pTree->InsertControlBeforeNode(pChild, pSeparator));
    REQUIRE(pTree->GetItemCount() == 4);
    CHECK(pTree->GetItemAt(0) == pA);
    CHECK(pTree->GetItemAt(1) == pSeparator);
    CHECK(pTree->GetItemAt(2) == pChild);
    CHECK(pTree->GetItemAt(3) == pB);
    CHECK(pSeparator->GetParent() == pTree);
    CHECK(!pTree->InsertControlBeforeNode(pB, pSeparator));
    CHECK(pTree->GetItemCount() == 4);
    CHECK(pTree->RemoveControl(pSeparator));
    CHECK(controlDestroyed == 1);
    REQUIRE(pTree->GetItemCount() == 3);
    CHECK(pTree->GetItemAt(0) == pA);
    CHECK(pTree->GetItemAt(1) == pChild);
    CHECK(pTree->GetItemAt(2) == pB);

    // Rejected raw insertions leave the caller's node untouched and alive.
    CHECK(!pRoot->AddChildNodeAt(pOrphan, pRoot->GetChildNodeCount() + 5));
    CHECK(!pRoot->AddChildNodeAt(pForeign, 0));
    CHECK(!pA->AddChildNodeAt(pOrphan, 3));
    CHECK(destroyed == 0);
    CHECK(pOrphan->GetTreeView() == nullptr);
    CHECK(pOrphan->GetParentNode() == nullptr);
    CHECK(pOrphan->GetParent() == nullptr);
    CHECK(pForeign->GetTreeView() == pOtherTree);
    CHECK(pForeign->GetParentNode() == pOtherTree->GetRootNode());
    CHECK(pTree->GetItemCount() == 3);

    // A detached node bound to a TreeView is not a valid mount point.
    pFake->SetTreeView(pTree);
    CHECK(!pFake->AddChildNode(pOrphan));
    CHECK(pOrphan->GetTreeView() == nullptr);
    CHECK(pOrphan->GetParentNode() == nullptr);
    CHECK(pFake->GetChildNodeCount() == 0);

    REQUIRE(pA->AddChildNodeAt(pOrphan, 0));
    REQUIRE(pTree->GetItemCount() == 4);
    CHECK(pTree->GetItemAt(0) == pA);
    CHECK(pTree->GetItemAt(1) == pOrphan);
    CHECK(pTree->GetItemAt(2) == pChild);
    CHECK(!pRoot->AddChildNodeAt(pOrphan, 0));
    CHECK(!pRoot->AddChildNodeAt(pA, 0));
    CHECK(destroyed == 0);

    // Removing a subtree clears the whole logical and flat hierarchy.
    pA->RemoveAllChildNodes();
    CHECK(pA->GetChildNodeCount() == 0);
    CHECK(pTree->GetItemCount() == 2);
    CHECK(pTree->GetItemAt(0) == pA);
    CHECK(pTree->GetItemAt(1) == pB);
    CHECK(destroyed == 2);

    CHECK(pRoot->ReorderChildNodes({ pB, pA }));
    CHECK(pTree->GetItemAt(0) == pB);
    CHECK(pTree->GetItemAt(1) == pA);

    // Reentrant insertion from a destroy callback is rejected.
    bool destroySeen = false;
    bool reentrantAdded = true;
    pA->AttachDestroy([&](const ui::EventArgs&) {
        destroySeen = true;
        reentrantAdded = pA->AddChildNode(pNew);
        return true;
    });
    CHECK(pRoot->RemoveChildNode(pA));
    CHECK(destroySeen);
    CHECK(!reentrantAdded);
    CHECK(pTree->GetItemCount() == 1);
    CHECK(pNew->GetTreeView() == nullptr);
    CHECK(pNew->GetParentNode() == nullptr);
    CHECK(pNew->GetParent() == nullptr);
    delete pNew;
    CHECK(destroyed == 4);

    delete pFake;
    CHECK(destroyed == 5);
    CHECK(pRoot->RemoveChildNode(pB));
    CHECK(destroyed == 6);
    delete pTree;
    delete pOtherTree;
    CHECK(destroyed == 7);
}

void TestTreeGridOwnershipHardening()
{
    ui::Window window;
    window.SetResourcePath(ui::GlobalManager::Instance().GetResourcePath());
    ui::TreeGridColumn column;
    column.nColumnId = 1;
    column.strTitle = "Name";
    column.nWidth = 120;

    {
        ui::TreeGrid grid(&window);
        grid.AddColumn(column);
        grid.Init();
        REQUIRE(grid.IsInited());
        ui::TreeGridNode* pRoot = grid.GetRootNode();
        ui::TreeGridNode* pA = grid.AddNode(nullptr);
        ui::TreeGridNode* pB = grid.AddNode(nullptr);
        ui::TreeGridNode* pA1 = grid.AddNode(pA);
        ui::TreeGridNode* pA2 = grid.AddNode(pA);
        ui::TreeGridNode* pB1 = grid.AddNode(pB);
        REQUIRE((pA != nullptr && pB != nullptr && pA1 != nullptr && pA2 != nullptr && pB1 != nullptr));

        // Wrong-parent and invalid removals are rejected without mutation.
        CHECK(!pB->RemoveChildNode(pA1));
        CHECK(pA1->GetParentNode() == pA);
        CHECK(pA->GetChildNodeCount() == 2);
        CHECK(!grid.RemoveNode(nullptr));
        CHECK(!grid.RemoveNode(pRoot));

        ui::TreeGrid other(&window);
        other.AddColumn(column);
        other.Init();
        ui::TreeGridNode* pForeign = other.AddNode(nullptr);
        REQUIRE(pForeign != nullptr);
        CHECK(!grid.RemoveNode(pForeign));
        CHECK(pForeign->GetParentNode() == other.GetRootNode());
        CHECK(pForeign->AddChildNode(pA) == nullptr);
        CHECK(grid.AddNode(pForeign) == nullptr);
        CHECK(other.GetRootNode()->GetChildNodeCount() == 1);
        auto detached = std::make_unique<ui::TreeGridNode>(&grid);
        CHECK(grid.AddNode(detached.get()) == nullptr);
        CHECK(detached->GetChildNodeCount() == 0);

        // Cycle and duplicate mounts are rejected.
        CHECK(pA1->AddChildNode(pA) == nullptr);
        CHECK(pA->AddChildNode(pA1) == nullptr);
        CHECK(pA->GetChildNodeCount() == 2);
        CHECK(pA1->GetParentNode() == pA);

        // Reparenting updates parent links and keeps depths consistent.
        CHECK(pB->AddChildNode(pA1) == pA1);
        CHECK(pA1->GetParentNode() == pB);
        CHECK(pA1->GetDepth() == 2);
        CHECK(pA->GetChildNodeCount() == 1);
        CHECK(pB->GetChildNodeCount() == 2);

        // Row/selection cache stays consistent after subtree removal.
        CHECK(grid.SetNodeExpand(pA, true));
        CHECK(grid.SetNodeExpand(pB, true));
        CHECK(grid.SelectNode(pB1, true, false));
        CHECK(grid.GetSelectNodeCount() == 1);
        CHECK(grid.GetSelectNodeAt(0) == pB1);
        CHECK(grid.IsNodeSelected(pB1));
        CHECK(grid.RemoveNode(pA));
        CHECK(grid.GetSelectNodeCount() == 1);
        CHECK(grid.GetSelectNodeAt(0) == pB1);
        CHECK(grid.IsNodeSelected(pB1));
        CHECK(grid.RemoveNode(pB1));
        CHECK(grid.GetSelectNodeCount() == 0);

        pB->RemoveAllChildNodes();
        CHECK(pB->GetChildNodeCount() == 0);
        ui::TreeGridNode* pBChild = grid.AddNode(pB);
        REQUIRE(pBChild != nullptr);
        CHECK(grid.SelectNode(pB, true, false));
        CHECK(grid.IsNodeSelected(pB));
        pB->RemoveAllChildNodes();
        CHECK(pB->GetChildNodeCount() == 0);
        CHECK(grid.IsNodeSelected(pB));
        CHECK(grid.GetSelectNodeCount() == 1);
        CHECK(grid.GetSelectNodeAt(0) == pB);

        // Removing checked children refreshes the parent check state.
        grid.SetCheckMode(true);
        grid.SetCheckCascade(true);
        ui::TreeGridNode* pC = grid.AddNode(nullptr);
        ui::TreeGridNode* pC1 = grid.AddNode(pC);
        ui::TreeGridNode* pC2 = grid.AddNode(pC);
        REQUIRE((pC != nullptr && pC1 != nullptr && pC2 != nullptr));
        CHECK(grid.SetNodeChecked(pC, true, false));
        CHECK(grid.GetNodeCheckState(pC) == ui::TreeGridCheck::CheckedAll);
        CHECK(grid.RemoveNode(pC1));
        CHECK(grid.GetNodeCheckState(pC) == ui::TreeGridCheck::CheckedAll);
        CHECK(grid.RemoveNode(pC2));
        CHECK(grid.GetNodeCheckState(pC) == ui::TreeGridCheck::UnCheck);
    }

    // Callback-driven removals during check, expand and selection events.
    {
        ui::TreeGrid grid(&window);
        grid.AddColumn(column);
        grid.Init();
        REQUIRE(grid.IsInited());
        ui::TreeGridNode* pRoot = grid.GetRootNode();
        ui::TreeGridNode* pD = grid.AddNode(nullptr);
        ui::TreeGridNode* pD1 = grid.AddNode(pD);
        ui::TreeGridNode* pD2 = grid.AddNode(pD);
        REQUIRE((pD != nullptr && pD1 != nullptr && pD2 != nullptr));
        grid.SetCheckMode(true);
        grid.SetCheckCascade(true);
        bool childRemoved = false;
        grid.AttachCheckChanged([&](const ui::EventArgs& msg) {
            auto* pValue = static_cast<ui::TreeGridCheckValue*>(msg.pEventData);
            if (!childRemoved && (pValue != nullptr) && (pValue->pNode == pD1)) {
                childRemoved = grid.RemoveNode(pD1);
            }
            return true;
        });
        CHECK(grid.SetNodeChecked(pD, true, true));
        CHECK(childRemoved);
        CHECK(pD->GetChildNodeCount() == 1);
        CHECK(pD2->GetParentNode() == pD);
        CHECK(grid.IsNodeChecked(pD2));

        ui::TreeGridNode* pE = grid.AddNode(nullptr);
        ui::TreeGridNode* pE1 = grid.AddNode(pE);
        REQUIRE((pE != nullptr && pE1 != nullptr));
        bool parentRemoved = false;
        grid.AttachCheckChanged([&](const ui::EventArgs& msg) {
            auto* pValue = static_cast<ui::TreeGridCheckValue*>(msg.pEventData);
            if (!parentRemoved && (pValue != nullptr) && (pValue->pNode == pE)) {
                parentRemoved = grid.RemoveNode(pE);
            }
            return true;
        });
        CHECK(grid.SetNodeChecked(pE, true, true));
        CHECK(parentRemoved);
        CHECK(pRoot->GetChildNodeCount() == 1);

        ui::TreeGridNode* pExpandParent = grid.AddNode(nullptr);
        ui::TreeGridNode* pExpandChild = grid.AddNode(pExpandParent);
        REQUIRE((pExpandParent != nullptr && pExpandChild != nullptr));
        CHECK(!pExpandParent->IsExpand());
        bool expandRemoved = false;
        grid.AttachNodeExpanded([&](const ui::EventArgs& msg) {
            if (!expandRemoved && (msg.pEventData == pExpandParent)) {
                expandRemoved = grid.RemoveNode(pExpandParent);
            }
            return true;
        });
        CHECK(!grid.ExpandNode(pExpandChild));
        CHECK(expandRemoved);
        CHECK(pRoot->GetChildNodeCount() == 1);

        ui::TreeGridNode* pSelected = grid.AddNode(nullptr);
        REQUIRE(pSelected != nullptr);
        bool selectRemoved = false;
        grid.AttachNodeSelect([&](const ui::EventArgs& msg) {
            if (!selectRemoved && (msg.pEventData == pSelected)) {
                selectRemoved = grid.RemoveNode(pSelected);
            }
            return true;
        });
        CHECK(grid.SelectNode(pSelected, true, true));
        CHECK(selectRemoved);
        CHECK(grid.GetSelectNodeCount() == 0);
        CHECK(grid.GetSelectNodeAt(0) == nullptr);
    }
}

void TestTreeStress()
{
    // Deep TreeView chain.
    int destroyed = 0;
    auto* pTree = new ui::TreeView(nullptr);
    ui::TreeNode* pRoot = pTree->GetRootNode();
    const size_t nDeep = 1500;
    std::vector<ui::TreeNode*> chain;
    chain.reserve(nDeep);
    ui::TreeNode* pParent = pRoot;
    for (size_t i = 0; i < nDeep; ++i) {
        auto* pNode = new TrackedTreeNode(&destroyed);
        REQUIRE(pParent->AddChildNode(pNode));
        chain.push_back(pNode);
        pParent = pNode;
    }
    REQUIRE(chain.back()->GetDepth() == nDeep);
    REQUIRE(pRoot->GetDescendantNodeCount() == nDeep);
    REQUIRE(pTree->GetItemCount() == nDeep);
    CHECK(!chain.back()->AddChildNode(chain[0]));
    CHECK(pTree->RemoveTreeNode(chain[700]));
    CHECK(destroyed == 800);
    CHECK(pRoot->GetDescendantNodeCount() == 700);
    CHECK(pTree->GetItemCount() == 700);
    pRoot->RemoveAllChildNodes();
    CHECK(pRoot->GetDescendantNodeCount() == 0);
    CHECK(pTree->GetItemCount() == 0);
    CHECK(destroyed == static_cast<int>(nDeep));
    delete pTree;

    // Wide TreeView siblings with repeated reorder and removal.
    auto* pWideTree = new ui::TreeView(nullptr);
    ui::TreeNode* pWideRoot = pWideTree->GetRootNode();
    const size_t nWide = 2000;
    std::vector<ui::TreeNode*> wide;
    wide.reserve(nWide);
    int wideDestroyed = 0;
    for (size_t i = 0; i < nWide; ++i) {
        auto* pNode = new TrackedTreeNode(&wideDestroyed);
        REQUIRE(pWideRoot->AddChildNode(pNode));
        wide.push_back(pNode);
    }
    REQUIRE(pWideTree->GetItemCount() == nWide);
    std::vector<ui::TreeNode*> reversed;
    reversed.reserve(nWide);
    for (size_t i = nWide; i > 0; --i) {
        reversed.push_back(wide[i - 1]);
    }
    CHECK(pWideRoot->ReorderChildNodes(reversed));
    CHECK(pWideTree->GetItemAt(0) == wide.back());
    CHECK(pWideTree->GetItemAt(nWide - 1) == wide.front());
    CHECK(!pWideRoot->ReorderChildNodes({ wide.front() }));
    for (size_t i = 0; i < nWide; i += 2) {
        REQUIRE(pWideTree->RemoveTreeNode(wide[i]));
    }
    CHECK(wideDestroyed == static_cast<int>(nWide / 2));
    CHECK(pWideRoot->GetChildNodeCount() == nWide / 2);
    size_t flatIndex = 0;
    for (size_t i = 0; i < pWideRoot->GetChildNodeCount(); ++i) {
        ui::TreeNode* pChild = pWideRoot->GetChildNode(i);
        REQUIRE(pChild != nullptr);
        REQUIRE(flatIndex < pWideTree->GetItemCount());
        CHECK(pWideTree->GetItemAt(flatIndex) == pChild);
        CHECK(pChild->GetListBoxIndex() == flatIndex);
        ++flatIndex;
    }
    CHECK(flatIndex == pWideTree->GetItemCount());
    pWideRoot->RemoveAllChildNodes();
    CHECK(pWideTree->GetItemCount() == 0);
    CHECK(wideDestroyed == static_cast<int>(nWide));
    delete pWideTree;

    ui::Window window;
    window.SetResourcePath(ui::GlobalManager::Instance().GetResourcePath());
    ui::TreeGridColumn column;
    column.nColumnId = 1;
    column.strTitle = "Name";
    column.nWidth = 120;

    // Deep and wide TreeGrid topology without row controls.
    {
        ui::TreeGrid grid(&window);
        ui::TreeGridNode* pGridRoot = grid.GetRootNode();
        ui::TreeGridNode* pGridParent = pGridRoot;
        std::vector<ui::TreeGridNode*> deep;
        deep.reserve(nDeep);
        for (size_t i = 0; i < nDeep; ++i) {
            ui::TreeGridNode* pNode = grid.AddNode(pGridParent);
            REQUIRE(pNode != nullptr);
            deep.push_back(pNode);
            pGridParent = pNode;
        }
        REQUIRE(deep.back()->GetDepth() == nDeep);
        REQUIRE(pGridRoot->GetDescendantNodeCount() == nDeep);
        CHECK(deep.back()->AddChildNode(deep[0]) == nullptr);
        REQUIRE(pGridRoot->AddChildNode(deep[500]) != nullptr);
        CHECK(deep[500]->GetDepth() == 1);
        CHECK(deep[501]->GetDepth() == 2);
        CHECK(deep.back()->GetDepth() == nDeep - 500);
        CHECK(grid.RemoveNode(deep[500]));
        CHECK(pGridRoot->GetDescendantNodeCount() == 500);
        CHECK(grid.RemoveNode(deep[0]));
        CHECK(pGridRoot->GetDescendantNodeCount() == 0);

        std::vector<ui::TreeGridNode*> wideNodes;
        wideNodes.reserve(nWide);
        for (size_t i = 0; i < nWide; ++i) {
            ui::TreeGridNode* pNode = grid.AddNode(nullptr);
            REQUIRE(pNode != nullptr);
            wideNodes.push_back(pNode);
        }
        REQUIRE(pGridRoot->GetChildNodeCount() == nWide);
        CHECK(grid.RemoveNode(wideNodes[0]));
        CHECK(pGridRoot->GetChildNodeCount() == nWide - 1);
        CHECK(!wideNodes[1]->RemoveChildNode(wideNodes[2]));
        CHECK(wideNodes[2]->GetParentNode() == pGridRoot);
        grid.RemoveAllNodes();
        CHECK(pGridRoot->GetChildNodeCount() == 0);
    }

    // Initialized TreeGrid row/selection consistency across removals.
    {
        ui::TreeGrid grid(&window);
        grid.AddColumn(column);
        ui::TreeGridNode* pGridRoot = grid.GetRootNode();
        const size_t nParents = 2;
        const size_t nChildren = 40;
        std::vector<ui::TreeGridNode*> parents;
        std::vector<ui::TreeGridNode*> children;
        for (size_t p = 0; p < nParents; ++p) {
            ui::TreeGridNode* pParent = grid.AddNode(nullptr);
            REQUIRE(pParent != nullptr);
            parents.push_back(pParent);
            for (size_t c = 0; c < nChildren; ++c) {
                ui::TreeGridNode* pChild = grid.AddNode(pParent);
                REQUIRE(pChild != nullptr);
                children.push_back(pChild);
            }
        }
        grid.Init();
        REQUIRE(grid.IsInited());
        REQUIRE(pGridRoot->GetDescendantNodeCount() == nParents * (nChildren + 1));
        for (ui::TreeGridNode* pParent : parents) {
            REQUIRE(grid.SetNodeExpand(pParent, true, false));
        }
        ui::TreeGridNode* pKeepSelected = children.back();
        REQUIRE(grid.SelectNode(pKeepSelected, true, false));
        REQUIRE(grid.GetSelectNodeCount() == 1);
        CHECK(grid.RemoveNode(parents[0]));
        CHECK(grid.IsNodeSelected(pKeepSelected));
        CHECK(grid.GetSelectNodeCount() == 1);
        CHECK(grid.GetSelectNodeAt(0) == pKeepSelected);

        for (size_t i = 0; i < 10; ++i) {
            ui::TreeGridNode* pTemporary = grid.AddNode(parents[1]);
            REQUIRE(pTemporary != nullptr);
            CHECK(grid.RemoveNode(pTemporary));
        }
        CHECK(grid.IsNodeSelected(pKeepSelected));
        CHECK(grid.GetSelectNodeCount() == 1);
        CHECK(grid.GetSelectNodeAt(0) == pKeepSelected);
        CHECK(grid.RemoveNode(parents[1]));
        CHECK(grid.GetSelectNodeCount() == 0);
        CHECK(grid.GetSelectNodeAt(0) == nullptr);
        CHECK(pGridRoot->GetChildNodeCount() == 0);
    }
}

void TestPropertyGridSortOwnership()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());

    ui::PropertyGrid grid(&window);
    grid.Init();
    REQUIRE(grid.GetWindow() == &window);
    ui::PropertyGridGroup* pGroup = grid.AddGroup("Group", "");
    REQUIRE(pGroup != nullptr);
    ui::PropertyGridTextProperty* pBeta = grid.AddTextProperty(pGroup, "beta", "2");
    ui::PropertyGridTextProperty* pAlpha = grid.AddTextProperty(pGroup, "alpha", "1");
    ui::PropertyGridTextProperty* pGamma = grid.AddTextProperty(pGroup, "gamma", "3");
    REQUIRE(pBeta != nullptr);
    REQUIRE(pAlpha != nullptr);
    REQUIRE(pGamma != nullptr);
    REQUIRE(pGroup->GetChildNodeCount() == 3);
    CHECK(pGroup->GetChildNode(0) == pBeta);
    CHECK(pGroup->GetChildNode(1) == pAlpha);
    CHECK(pGroup->GetChildNode(2) == pGamma);

    grid.SortProperties(true);
    CHECK(pGroup->GetChildNode(0) == pAlpha);
    CHECK(pGroup->GetChildNode(1) == pBeta);
    CHECK(pGroup->GetChildNode(2) == pGamma);
    CHECK(pGroup->GetChildNodeCount() == 3);

    grid.SortProperties(false);
    CHECK(pGroup->GetChildNode(0) == pGamma);
    CHECK(pGroup->GetChildNode(1) == pBeta);
    CHECK(pGroup->GetChildNode(2) == pAlpha);
    CHECK(pGroup->GetChildNodeCount() == 3);
}

void TestFullscreenBoxOwnership()
{
    int destroyed = 0;
    auto oldRoot = std::make_unique<ui::Box>(nullptr, std::make_unique<ui::VLayout>());
    auto first = std::make_unique<FactoryTrackedControl>(&destroyed);
    FactoryTrackedControl* firstRaw = first.get();
    auto second = std::make_unique<FactoryTrackedControl>(&destroyed);
    FactoryTrackedControl* secondRaw = second.get();
    REQUIRE(oldRoot->AddOwnedItem(std::move(first)));
    oldRoot->AddOwnedItem(std::move(second));

    auto fullscreen = std::make_unique<ui::FullscreenBox>(nullptr);
    CHECK(fullscreen->EnterControlFullscreen(oldRoot.get(), firstRaw, ""));
    CHECK(oldRoot->GetItemCount() == 1);
    CHECK(!oldRoot->IsItemOwned(firstRaw));
    CHECK(oldRoot->IsItemOwned(secondRaw));
    CHECK(fullscreen->GetItemCount() == 1);
    CHECK(fullscreen->IsItemOwned(firstRaw));
    CHECK(fullscreen->GetFullscreenControl() == firstRaw);
    CHECK(firstRaw->GetParent() == fullscreen.get());
    CHECK(fullscreen->GetOldRoot() == oldRoot.get());
    CHECK(destroyed == 0);

    // Switching the fullscreen control restores the previous owner and adopts
    // the next one without destroying either control.
    CHECK(fullscreen->UpdateControlFullscreen(secondRaw, ""));
    CHECK(fullscreen->GetFullscreenControl() == secondRaw);
    CHECK(fullscreen->IsItemOwned(secondRaw));
    CHECK(oldRoot->IsItemOwned(firstRaw));
    CHECK(!oldRoot->IsItemOwned(secondRaw));
    CHECK(firstRaw->GetParent() == oldRoot.get());
    CHECK(secondRaw->GetParent() == fullscreen.get());
    CHECK(destroyed == 0);

    fullscreen->ExitControlFullscreen();
    CHECK(fullscreen->GetItemCount() == 0);
    CHECK(oldRoot->GetItemCount() == 2);
    CHECK(oldRoot->IsItemOwned(firstRaw));
    CHECK(oldRoot->IsItemOwned(secondRaw));
    CHECK(firstRaw->GetParent() == oldRoot.get());
    CHECK(secondRaw->GetParent() == oldRoot.get());
    CHECK(destroyed == 0);

    // A borrowed control cannot silently become owned by fullscreen.
    auto borrowed = std::make_unique<FactoryTrackedControl>(&destroyed);
    FactoryTrackedControl* borrowedRaw = borrowed.get();
    CHECK(oldRoot->AddBorrowedItem(borrowedRaw));
    CHECK(!fullscreen->EnterControlFullscreen(oldRoot.get(), borrowedRaw, ""));
    CHECK(oldRoot->GetItemCount() == 3);
    CHECK(oldRoot->IsItemOwned(borrowedRaw) == false);
    CHECK(oldRoot->IsItemOwned(secondRaw));
    CHECK(destroyed == 0);

    fullscreen.reset();
    oldRoot.reset();
    CHECK(destroyed == 2);
    borrowed.reset();
    CHECK(destroyed == 3);
}

void TestComboButtonOwnership()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());

    {
        ui::ComboButton combo(&window);
        CHECK(combo.GetComboBox() != nullptr);
        CHECK(combo.GetLeftButtonBox() == nullptr);
        CHECK(combo.GetRightButton() == nullptr);

        combo.SetAttribute("left_button_class", "height='28' width='48'");
        combo.SetAttribute("left_button_top_label_class", "text='A'");
        combo.SetAttribute("left_button_bottom_label_class", "text='B'");
        combo.SetAttribute("right_button_class", "height='28' width='20'");
        ui::ButtonVBox* pLeftPending = combo.GetLeftButtonBox();
        ui::Label* pTopPending = combo.GetLabelTop();
        ui::Label* pBottomPending = combo.GetLabelBottom();
        ui::Button* pRightPending = combo.GetRightButton();
        REQUIRE(pLeftPending != nullptr);
        REQUIRE(pTopPending != nullptr);
        REQUIRE(pBottomPending != nullptr);
        REQUIRE(pRightPending != nullptr);

        combo.Init();
        CHECK(combo.IsInited());
        CHECK(combo.GetItemCount() == 1);
        auto* pHBox = dynamic_cast<ui::HBox*>(combo.GetItemAt(0));
        REQUIRE(pHBox != nullptr);
        CHECK(pHBox->GetItemCount() == 2);
        CHECK(combo.GetLeftButtonBox() == pLeftPending);
        CHECK(combo.GetLabelTop() == pTopPending);
        CHECK(combo.GetLabelBottom() == pBottomPending);
        CHECK(combo.GetRightButton() == pRightPending);
        CHECK(pLeftPending->GetItemCount() == 2);
        CHECK(pLeftPending->GetParent() == pHBox);
        CHECK(pTopPending->GetParent() == pLeftPending);
        CHECK(pRightPending->GetParent() == pHBox);
        CHECK(combo.IsItemOwned(pHBox));

        // Clearing a label after init detaches and destroys it exactly once via
        // its owning left button; the checked view becomes null.
        combo.SetAttribute("left_button_top_label_class", "");
        CHECK(combo.GetLabelTop() == nullptr);
        CHECK(pLeftPending->GetItemCount() == 1);
        CHECK(combo.GetLabelBottom() != nullptr);

        // Clearing the left button after init detaches the entire subtree from
        // the internal HBox and destroys its remaining label safely.
        combo.SetAttribute("left_button_class", "");
        CHECK(combo.GetLeftButtonBox() == nullptr);
        CHECK(combo.GetLabelBottom() == nullptr);
        CHECK(pHBox->GetItemCount() == 1);
        CHECK(pHBox->GetItemAt(0) == pRightPending);
        combo.SetAttribute("left_button_class", "");
        CHECK(combo.GetLeftButtonBox() == nullptr);

        // Recreate controls after init: new controls are attached to the live
        // HBox and exposed through the same checked getters.
        combo.SetAttribute("left_button_class", "height='28' width='40'");
        combo.SetAttribute("left_button_top_label_class", "text='C'");
        ui::ButtonVBox* pRecreatedLeft = combo.GetLeftButtonBox();
        REQUIRE(pRecreatedLeft != nullptr);
        CHECK(pRecreatedLeft->GetParent() == pHBox);
        CHECK(pHBox->GetItemCount() == 2);
        ui::Label* pRecreatedLabel = combo.GetLabelTop();
        REQUIRE(pRecreatedLabel != nullptr);
        CHECK(pRecreatedLabel->GetParent() == pRecreatedLeft);
        CHECK(pRecreatedLeft->GetItemCount() == 1);

        combo.SetAttribute("right_button_class", "");
        CHECK(combo.GetRightButton() == nullptr);
        CHECK(pHBox->GetItemCount() == 1);
        CHECK(combo.GetLeftButtonBox() == pRecreatedLeft);
        combo.SetAttribute("right_button_class", "");
        CHECK(combo.GetRightButton() == nullptr);

        combo.SetAttribute("right_button_class", "height='28' width='22'");
        ui::Button* pRecreatedRight = combo.GetRightButton();
        REQUIRE(pRecreatedRight != nullptr);
        CHECK(pRecreatedRight->GetParent() == pHBox);
        CHECK(pHBox->GetItemCount() == 2);
    }

    // Pre-init labels without a left button are owned pending controls and are
    // released by OnInit instead of leaking.
    {
        ui::ComboButton combo(&window);
        combo.SetAttribute("left_button_top_label_class", "text='orphan'");
        CHECK(combo.GetLabelTop() != nullptr);
        combo.Init();
        CHECK(combo.GetLabelTop() == nullptr);
        CHECK(combo.GetItemCount() == 1);
    }
}

void TestControlPreInitOwnership()
{
    ui::GlobalManager& global = ui::GlobalManager::Instance();
    ui::Window window;
    window.SetResourcePath(global.GetResourcePath());

    // Combo owns icon/edit/button controls before OnInit and transfers them into
    // the internal HBox through explicit owned insertion.
    ui::ControlPtr iconHandle;
    ui::ControlPtr editHandle;
    ui::ControlPtr buttonHandle;
    {
        ui::Combo combo(&window);
        combo.SetAttribute("combo_icon_class", "width='16' height='16'");
        combo.SetAttribute("combo_edit_class", "width='100' height='24'");
        combo.SetAttribute("combo_button_class", "width='20' height='24'");
        ui::Control* pIcon = combo.GetIconControl();
        ui::RichEdit* pEdit = combo.GetEditControl();
        ui::Button* pButton = combo.GetButtonContrl();
        REQUIRE(pIcon != nullptr);
        REQUIRE(pEdit != nullptr);
        REQUIRE(pButton != nullptr);
        iconHandle = pIcon;
        editHandle = pEdit;
        buttonHandle = pButton;
        CHECK(pIcon->GetParent() == nullptr);
        CHECK(pEdit->GetParent() == nullptr);
        CHECK(pButton->GetParent() == nullptr);

        combo.Init();
        REQUIRE(combo.IsInited());
        auto* pHBox = dynamic_cast<ui::HBox*>(combo.GetItemAt(0));
        REQUIRE(pHBox != nullptr);
        CHECK(pHBox->GetItemCount() == 3);
        CHECK(combo.GetIconControl() == pIcon);
        CHECK(combo.GetEditControl() == pEdit);
        CHECK(combo.GetButtonContrl() == pButton);
        CHECK(pHBox->IsItemOwned(pIcon));
        CHECK(pHBox->IsItemOwned(pEdit));
        CHECK(pHBox->IsItemOwned(pButton));
        CHECK(pIcon->GetParent() == pHBox);
        CHECK(pEdit->GetParent() == pHBox);
        CHECK(pButton->GetParent() == pHBox);

        // Clearing a control after init destroys it through the owning HBox and
        // expires its checked observer.
        combo.SetAttribute("combo_icon_class", "");
        CHECK(combo.GetIconControl() == nullptr);
        CHECK(iconHandle.expired());
        CHECK(pHBox->GetItemCount() == 2);

        // Recreating a control after init mounts and owns it immediately.
        combo.SetAttribute("combo_icon_class", "width='16' height='16'");
        ui::Control* pRecreatedIcon = combo.GetIconControl();
        REQUIRE(pRecreatedIcon != nullptr);
        ui::ControlPtr recreatedIconHandle(pRecreatedIcon);
        CHECK(!recreatedIconHandle.expired());
        CHECK(iconHandle.get() == nullptr);
        CHECK(pRecreatedIcon->GetParent() == pHBox);
        CHECK(pHBox->IsItemOwned(pRecreatedIcon));
        CHECK(pHBox->GetItemCount() == 3);
    }
    CHECK(iconHandle.expired());
    CHECK(editHandle.expired());
    CHECK(buttonHandle.expired());

    // Destroying a Combo before Init releases its pending controls.
    ui::ControlPtr pendingIconHandle;
    ui::ControlPtr pendingEditHandle;
    ui::ControlPtr pendingButtonHandle;
    {
        ui::Combo combo(&window);
        combo.SetAttribute("combo_icon_class", "width='16' height='16'");
        combo.SetAttribute("combo_edit_class", "width='100' height='24'");
        combo.SetAttribute("combo_button_class", "width='20' height='24'");
        REQUIRE(combo.GetIconControl() != nullptr);
        REQUIRE(combo.GetEditControl() != nullptr);
        REQUIRE(combo.GetButtonContrl() != nullptr);
        pendingIconHandle = combo.GetIconControl();
        pendingEditHandle = combo.GetEditControl();
        pendingButtonHandle = combo.GetButtonContrl();
        CHECK(!pendingIconHandle.expired());
        CHECK(!pendingEditHandle.expired());
        CHECK(!pendingButtonHandle.expired());
    }
    CHECK(pendingIconHandle.expired());
    CHECK(pendingEditHandle.expired());
    CHECK(pendingButtonHandle.expired());

    // ListCtrl pre-init report view ownership and post-init view adoption.
    ui::ControlPtr preInitReportHandle;
    {
        ui::ListCtrl uninitialized(&window);
        ui::ListCtrlReportView* pReportView = uninitialized.GetReportView();
        REQUIRE(pReportView != nullptr);
        CHECK(pReportView->GetParent() == nullptr);
        preInitReportHandle = pReportView;
    }
    CHECK(preInitReportHandle.expired());
    ui::ControlPtr reportHandle;
    ui::ControlPtr iconViewHandle;
    ui::ControlPtr listViewHandle;
    {
        ui::ListCtrl list(&window);
        ui::ListCtrlReportView* pReportView = list.GetReportView();
        REQUIRE(pReportView != nullptr);
        reportHandle = pReportView;
        list.Init();
        REQUIRE(list.IsInited());
        CHECK(list.GetReportView() == pReportView);
        CHECK(list.IsItemOwned(pReportView));
        CHECK(pReportView->GetParent() == &list);

        list.SetListCtrlType(ui::ListCtrlType::Icon);
        ui::ListCtrlIconView* pIconView = list.GetIconView();
        REQUIRE(pIconView != nullptr);
        CHECK(list.IsItemOwned(pIconView));
        CHECK(pIconView->GetParent() == &list);
        iconViewHandle = pIconView;

        list.SetListCtrlType(ui::ListCtrlType::List);
        ui::ListCtrlListView* pListView = list.GetListView();
        REQUIRE(pListView != nullptr);
        CHECK(list.IsItemOwned(pListView));
        CHECK(pListView->GetParent() == &list);
        listViewHandle = pListView;
    }
    CHECK(reportHandle.expired());
    CHECK(iconViewHandle.expired());
    CHECK(listViewHandle.expired());

    // DateTime pre-init and initialized teardown cycles are safe.
    for (int cycle = 0; cycle < 3; ++cycle) {
        ui::DateTime dateTime(&window);
        dateTime.SetAttribute("edit_format", "date_up_down");
        dateTime.Init();
        CHECK(dateTime.IsInited());
    }

    // DirectoryTree owns its FolderStatus entries through the map and removes
    // them together with the node or destructor.
    {
        ui::DirectoryTree tree(&window);
        const ui::FilePath firstPath("/dui_preinit_ownership_dir");
        ui::TreeNode* pFirst = tree.InsertTreeNode(
            nullptr, "folder", false, firstPath, true, false, 0, true);
        REQUIRE(pFirst != nullptr);
        CHECK(tree.FindPathTreeNode(firstPath) == pFirst);
        CHECK(tree.RemoveTreeNode(pFirst));
        CHECK(tree.FindPathTreeNode(firstPath) == nullptr);

        const ui::FilePath secondPath("/dui_preinit_ownership_dir2");
        ui::TreeNode* pSecond = tree.InsertTreeNode(
            nullptr, "folder2", false, secondPath, true, false, 0, true);
        REQUIRE(pSecond != nullptr);
        CHECK(tree.FindPathTreeNode(secondPath) == pSecond);
    }
}

void TestNativeWrapperOwnership()
{
    // pImpl/native wrappers own their implementation through RAII and survive
    // repeated teardown without manual delete paths.
    for (int cycle = 0; cycle < 3; ++cycle) {
        INFO("cycle " << cycle);
        {
            ui::ToolTip tooltip;
            tooltip.ClearMouseTracking();
            tooltip.HideToolTip();
            tooltip.DestroyToolTip();
        }
        {
            ui::CursorManager cursor;
            CHECK(cursor.ShowCursor(true));
            CHECK(cursor.ShowCursor(false));
        }
        {
            ui::ThreadMessage message;
            message.Clear();
            message.Clear();
        }
        {
            ui::RenderFactory_Skia factory;
            CHECK(factory.GetFontMgr() != nullptr);
        }
    }

    // StateImage owns its per-state Image resources via unique_ptr and releases
    // them on clearing or destruction.
    ui::Control control(nullptr);
    ui::DpiManager dpi;
    {
        ui::StateImage stateImage;
        stateImage.SetControl(&control);
        stateImage.SetImageString(ui::kControlStateNormal, "file='missing.png'", dpi);
        CHECK(stateImage.GetStateImage(ui::kControlStateNormal) != nullptr);
        CHECK(!stateImage.GetImageString(ui::kControlStateNormal).empty());
        stateImage.SetImageString(ui::kControlStateNormal, "", dpi);
        CHECK(stateImage.GetStateImage(ui::kControlStateNormal) == nullptr);
        CHECK(stateImage.GetImageString(ui::kControlStateNormal).empty());

        stateImage.SetImageString(ui::kControlStateNormal, "file='missing.png'", dpi);
        stateImage.SetImageString(ui::kControlStateHot, "file='missing.png'", dpi);
        CHECK(stateImage.GetStateImage(ui::kControlStateNormal) != nullptr);
        CHECK(stateImage.GetStateImage(ui::kControlStateHot) != nullptr);
        std::vector<ui::Image*> images;
        stateImage.GetAllImages(images);
        CHECK(images.size() == 2);
    }

    // Controls owning optional per-state images release them through RAII and
    // support repeating set/clear/destruction cycles.
    ui::Window window;
    window.SetResourcePath(ui::GlobalManager::Instance().GetResourcePath());
    for (int cycle = 0; cycle < 3; ++cycle) {
        INFO("image cycle " << cycle);
        {
            ui::Progress progress(&window);
            progress.SetProgressImage("file='missing.png'");
            CHECK(!progress.GetProgressImage().empty());
            progress.ClearImageCache();
            progress.SetProgressImage("");
        }
        {
            ui::CircleProgress circle(&window);
            circle.SetIndicator("file='missing.png'");
            circle.ClearImageCache();
            circle.SetIndicator("");
        }
        {
            ui::ListCtrlHeaderItem item(&window);
            item.SetSortedDownImage("file='missing.png'");
            item.SetSortedUpImage("file='missing.png'");
            item.ClearImageCache();
            item.SetSortedDownImage("");
            item.SetSortedUpImage("");
        }
        {
            ui::RichEdit2 edit(&window);
            edit.SetFocusedImage("file='missing.png'");
            CHECK(!edit.GetFocusedImage().empty());
            edit.ClearImageCache();
            edit.SetFocusedImage("");
        }
        {
            ui::TreeGrid grid(&window);
            ui::TreeGridNode* root = grid.GetRootNode();
            REQUIRE(root != nullptr);
            ui::TreeGridNode* child = grid.AddNode(nullptr);
            REQUIRE(child != nullptr);
            CHECK(grid.RemoveNode(child));
            child = grid.AddNode(root);
            REQUIRE(child != nullptr);
            grid.RemoveAllNodes();
            CHECK(grid.GetRootNode() == root);
        }
        {
            ui::ListCtrl list(&window);
            CHECK(list.GetItemCount() == 0);
        }
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Registration
// ---------------------------------------------------------------------------

namespace {

class GlobalManagerGuard
{
public:
    GlobalManagerGuard()
    {
        const ui::FilePath sourceRoot(DUI_TEST_SOURCE_ROOT_TEXT(DUI_TEST_SOURCE_ROOT));
        ui::LocalFilesResParam resources(ui::FilePathUtil::JoinFilePath(
            sourceRoot, ui::FilePath("resources")));
        m_started = ui::GlobalManager::Instance().Startup(resources);
    }

    ~GlobalManagerGuard()
    {
        if (m_started) {
            ui::GlobalManager::Instance().Shutdown();
        }
    }

    bool m_started = false;
};

} // namespace

TEST_CASE("Event dispatch", "[event-dispatch]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestEventSourceBasics();
    TestEventSourceReturnValue();
    TestEventArgsSender();
    TestEventSourceMutationDuringDispatch();
    TestEventMapHelpers();
}

TEST_CASE("Event dispatch removal", "[event-dispatch-removal]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestEventSourceRemovesPendingCallback();
}

TEST_CASE("Weak references", "[weak-references]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestControlPtrExpiry();
    TestBoxPtrExpiry();
    TestHandleCapturedByCallback();
    TestWeakCallbackFlag();
    TestUiBindCarriesTheOwnerLifetime();
    TestDetachedWeakFlagSkipsDestroyedOwner();
    TestHandleFollowsBoxRemoval();
}

#if !defined(DUI_BUILD_FOR_WIN)
TEST_CASE("Unsupported notification backends report failure", "[notifications]")
{
    CHECK_FALSE(ui::SystemNotification::IsSupported());
    CHECK_FALSE(ui::SystemNotification::RequestPermission());
    CHECK(ui::SystemNotification::Show("Title", "Body") == 0);
    CHECK_FALSE(ui::SystemNotification::Remove(1));
    ui::SystemNotification::RemoveAll();
}
#endif

TEST_CASE("Control tree", "[control-tree]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestBoxLayoutTransfer();
    TestRepeatedViewLayoutChanges<ui::ListCtrlIconView>();
    TestRepeatedViewLayoutChanges<ui::ListCtrlListView>();
    TestBoxItemOrdering();
    TestAutoDestroyChild();
}

TEST_CASE("Control tree detach", "[control-tree-detach]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestDetachedChildHasNoParent();
}

TEST_CASE("Layout engine", "[layout]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestHLayout();
    TestHLayoutStretchAndSpacing();
    TestVLayout();
    TestVLayoutStretchAndAlignment();
    TestGridLayout();
}

TEST_CASE("Hit testing", "[hit-test]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestHitTesting();
}

TEST_CASE("Stress robustness", "[stress]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestLargeVirtualList();
    TestManyControlsAndLongText();
    TestTreeStress();
}

TEST_CASE("Accessible object model", "[accessibility-model]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestAccessibleObjectModel();
}

TEST_CASE("Control factory ownership", "[control-factory-ownership]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestControlFactoryOwnership();
}

TEST_CASE("Borrowed child ownership", "[borrowed-children]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestBorrowedChildOwnership();
    TestBoxOwnedChildLifecycle();
    TestBorrowedChildInvalidation();
    TestReentrantBoxRemovalInsertion();
    TestExplicitOwnershipIgnoresAutoDestroyFlag();
    TestFullscreenBoxOwnership();
    TestTreeViewChildNodeOrder();
    TestTreeViewChildNodeValidation();
    TestTreeViewOwnershipHardening();
    TestTreeGridNodeOwnership();
    TestTreeGridOwnershipHardening();
    TestShadowAndWindowRootOwnership();
    TestXmlBoxLoadOwnership();
    TestPropertyGridSortOwnership();
}

TEST_CASE("ComboButton ownership", "[combo-button-ownership]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestComboButtonOwnership();
}

TEST_CASE("Control pre-init ownership", "[control-preinit-ownership]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestControlPreInitOwnership();
}

TEST_CASE("Native wrapper ownership", "[native-wrapper-ownership]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestNativeWrapperOwnership();
}

TEST_CASE("Window root ownership", "[window-root-ownership]")
{
    GlobalManagerGuard global;
    REQUIRE(global.m_started);
    TestOwnedWindowRootHandoff();
}
