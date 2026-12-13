// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Application.TapGestureView.hpp"
#include "Futurewalker.Application.TapGestureViewEvent.hpp"
#include "Futurewalker.Application.TapGestureRecognizer.hpp"
#include "Futurewalker.Application.TapGestureEvent.hpp"
#include "Futurewalker.Application.GestureRecognizerView.hpp"

namespace FW_DETAIL_NS
{
auto TapGestureView::Make() -> Shared<TapGestureView>
{
    return View::MakeDerived<TapGestureView>();
}

auto TapGestureView::MakeWithContent(const Shared<View>& contentView) -> Shared<TapGestureView>
{
    auto view = Make();
    view->SetContent(contentView);
    return view;
}

TapGestureView::TapGestureView(PassKey<View> key)
  : View(key)
{
}

auto TapGestureView::GetContent() -> Shared<View>
{
    if (_gestureRecognizerView)
    {
        return _gestureRecognizerView->GetContent();
    }
    return {};
}

auto TapGestureView::SetContent(const Shared<View>& view) -> void
{
    if (_gestureRecognizerView)
    {
        _gestureRecognizerView->SetContent(view);
    }
}

auto TapGestureView::SetAllowedButtons(Flags<PointerButtonFlag> const buttons) -> void
{
    if (_gestureRecognizer)
    {
        _gestureRecognizer->SetAllowedButtons(buttons);
    }
}

auto TapGestureView::SetAllowedActions(Flags<TapGestureActionFlag> const actions) -> void
{
    if (_gestureRecognizer)
    {
        _gestureRecognizer->SetAllowedActions(actions);
    }
}

auto TapGestureView::Initialize() -> void
{
    _gestureRecognizer = Shared<TapGestureRecognizer>::Make();
    _gestureRecognizerView = GestureRecognizerView::Make();
    _gestureRecognizerView->SetGestureRecognizer(_gestureRecognizer);
    AddChildBack(_gestureRecognizerView);

    EventReceiver::Connect(*_gestureRecognizer, *this, &TapGestureView::ReceiveEvent);
}

auto TapGestureView::ReceiveEvent(Event<>& event) -> Bool
{
    if (event.Is<TapGestureEvent>())
    {
        if (event.Is<TapGestureEvent::Begin>())
        {
            auto viewEvent = Event<>(Event<TapGestureViewEvent::Begin>());
            SendEvent(viewEvent);
        }
        else if (event.Is<TapGestureEvent::Cancel>())
        {
            auto viewEvent = Event<>(Event<TapGestureViewEvent::Cancel>());
            SendEvent(viewEvent);
        }
        else if (event.Is<TapGestureEvent::Tap>())
        {
            auto viewEvent = Event<>(Event<TapGestureViewEvent::Tap>());
            SendEvent(viewEvent);
        }
    }
    return false;
}
}
