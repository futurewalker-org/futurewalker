// SPDX-License-Identifier: MPL-2.0

#include "Futurewalker.Application.Mac.PlatformWindowMac.hpp"
#include "Futurewalker.Application.Mac.PlatformWindowContextMac.hpp"
#include "Futurewalker.Application.Mac.PlatformRootViewLayerMac.hpp"
#include "Futurewalker.Application.Mac.PlatformInputMethodMac.hpp"
#include "Futurewalker.Application.Mac.PlatformInputEditableMac.hpp"
#include "Futurewalker.Application.Mac.PlatformKeyboardLayoutMac.hpp"
#include "Futurewalker.Application.PlatformFrameEvent.hpp"
#include "Futurewalker.Application.PlatformWindowEvent.hpp"
#include "Futurewalker.Application.PlatformPointerEvent.hpp"
#include "Futurewalker.Application.PlatformKeyEvent.hpp"
#include "Futurewalker.Application.Key.hpp"

#include "Futurewalker.Graphics.GlyphRun.hpp"

#include "Futurewalker.Base.Debug.hpp"

#include "Futurewalker.Core.Mac.PlatformStringFunctionMac.hpp"

#include <bit>
#include <algorithm>
#include <Carbon/Carbon.h>

using namespace FW_NS;

static auto NSTimeIntervalToMonotonicTime(NSTimeInterval const interval) -> MonotonicTime
{
    return MonotonicTime::MakeFromNanoseconds(static_cast<int64_t>(interval * 1'000'000'000));
}

static auto SetPointerMotionEventParameter(NSEvent* event, auto& motionEvent, auto const button) -> void
{
    @autoreleasepool
    {
        auto const pressure = event.pressure;
        auto tangentialPressure = double(0);
        auto tiltX = Degree(0.0);
        auto tiltY = Degree(0.0);
        auto twist = Degree(0.0);
        auto altitude = Degree(90.0);
        auto azimuth = Degree(0.0);

        @try
        {
            auto const subtype = event.subtype;
            if (subtype == NSEventSubtypeTabletProximity || subtype == NSEventSubtypeTabletPoint)
            {
                tangentialPressure = event.tangentialPressure;
                tiltX = event.tilt.x * 90.0;
                tiltY = event.tilt.y * 90.0;
                twist = event.rotation;
                std::tie(altitude, azimuth) = PlatformPointerEvent::ConvertTiltToSpherical(tiltX, tiltY);
            }
        }
        @catch (NSException* e)
        {
            NSLog(@"%@", e);
            FW_DEBUG_ASSERT(false);
        }

        motionEvent->SetTiltX(tiltX);
        motionEvent->SetTiltY(tiltY);
        motionEvent->SetAzimuth(azimuth);
        motionEvent->SetAltitude(altitude);
        motionEvent->SetTwist(twist);
        motionEvent->SetPressure(pressure);
        motionEvent->SetTangentialPressure(tangentialPressure);
        motionEvent->SetButton(button);
    }
}

@interface PlatformWindowContentView : NSView<NSTextInputClient>
@property(assign, nonatomic) void* data;
@property(assign, nonatomic) void (*callbackOnPointer)(void* data, Event<>& event);
@property(assign, nonatomic) void (*callbackOnKey)(void* data, Event<>& event);
@property(strong, nonatomic) NSMutableDictionary<id<NSCopying, NSObject>, NSNumber*>* identifiers;
@property(strong, nonatomic) NSTrackingArea* trackingArea;
@property(assign, nonatomic) Shared<PlatformInputMethodMac> inputMethod;
- (instancetype)initWithFrame:(NSRect)frameRect;
- (BOOL)acceptsFirstResponder;
- (BOOL)acceptsFirstMouse:(NSEvent*)event;
- (void)updateTrackingAreas;
- (void)cursorUpdate:(NSEvent *)event;
- (void)mouseDown:(NSEvent*)event;
- (void)mouseDragged:(NSEvent*)event;
- (void)mouseMoved:(NSEvent*)event;
- (void)mouseUp:(NSEvent*)event;
- (void)mouseEntered:(NSEvent*)event;
- (void)mouseExited:(NSEvent*)event;
- (void)rightMouseDown:(NSEvent *)event;
- (void)rightMouseDragged:(NSEvent *)event;
- (void)rightMouseUp:(NSEvent *)event;
- (void)otherMouseDown:(NSEvent *)event;
- (void)otherMouseDragged:(NSEvent *)event;
- (void)otherMouseUp:(NSEvent *)event;
- (void)scrollWheel:(NSEvent*)event;
- (void)tabletProximity:(NSEvent *)event;
- (void)tabletPoint:(NSEvent *)event;
- (void)touchesBeganWithEvent:(NSEvent*)event;
- (void)touchesMovedWithEvent:(NSEvent*)event;
- (void)touchesEndedWithEvent:(NSEvent*)event;
- (void)touchesCancelledWithEvent:(NSEvent*)event;
- (void)magnifyWithEvent:(NSEvent *)event;
- (void)rotateWithEvent:(NSEvent *)event;
- (void)swipeWithEvent:(NSEvent *)event;
- (void)keyDown:(NSEvent*)event;
- (void)keyUp:(NSEvent*)event;
- (void)flagsChanged:(NSEvent*)event;

- (void)insertText:(id)string replacementRange:(NSRange)replacementRange;
- (void)doCommandBySelector:(SEL)selector;
- (void)setMarkedText:(id)string selectedRange:(NSRange)selectedRange replacementRange:(NSRange)replacementRange;
- (void)unmarkText;
- (NSRange)selectedRange;
- (NSRange)markedRange;
- (BOOL)hasMarkedText;
- (nullable NSAttributedString *)attributedSubstringForProposedRange:(NSRange)range actualRange:(nullable NSRangePointer)actualRange;
- (NSArray<NSAttributedStringKey> *)validAttributesForMarkedText;
- (NSRect)firstRectForCharacterRange:(NSRange)range actualRange:(nullable NSRangePointer)actualRange;
- (NSUInteger)characterIndexForPoint:(NSPoint)point;

@end

@implementation PlatformWindowContentView

- (instancetype)initWithFrame:(NSRect)frameRect
{
    if (self = [super initWithFrame:frameRect])
    {
        // Direct touches means that the touch is directly on the screen, while indirect means that the touch is on a trackpad or similar device.
        [self setAllowedTouchTypes:NSTouchTypeMaskDirect];
        [self setIdentifiers:[NSMutableDictionary new]];
        [self updateTrackingAreas];

        self.inputMethod = PlatformInputMethodMac::Make(self);
    }
    return self;
}

- (NSTextInputContext*)inputContext
{
    if (_inputMethod && _inputMethod->GetEditable())
    {
        return [super inputContext];
    }
    return nil;
}

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent*)event
{
    // Click-through is enabled to match Windows behavior.
    return YES;
}

- (void)updateTrackingAreas
{
    if (_trackingArea)
    {
        [self removeTrackingArea:_trackingArea];
        _trackingArea = nil;
    }
    auto const trackingOptions = (NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved | NSTrackingActiveAlways);
    auto const trackingRect = self.bounds;
    _trackingArea = [[NSTrackingArea alloc] initWithRect:trackingRect options:trackingOptions owner:self userInfo:nil];
    [self addTrackingArea:_trackingArea];
}

- (void)cursorUpdate:(NSEvent *)event
{
    [super cursorUpdate:event];
}

- (unsigned long long)nextIdentifier
{
    static auto identifier = 0ull;
    return ++identifier;
}

- (void)sendPointerEvent:(NSEvent*)event forMotion:(Event<PlatformPointerEvent::Motion>&)motionEvent byTouch:(NSTouch*)touch
{
    @try
    {
        auto const pointerId = PointerId([[_identifiers objectForKey:touch.identity] unsignedLongLongValue]);
        auto const pointerType = (touch.type & NSTouchTypeDirect) ? PointerType::Touch : PointerType::TouchPad; // ??
        auto const locationInView = [touch locationInView:self];
        auto const modifiers = [self modifierFlagsToModifierKeyFlags:event.modifierFlags];

        motionEvent->SetPointerId(pointerId);
        motionEvent->SetPointerType(pointerType);
        motionEvent->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
        motionEvent->SetPrimaryPointer(false); // TODO: Implement primary pointer logic
        motionEvent->SetPosition({locationInView.x, self.bounds.size.height - locationInView.y});
        motionEvent->SetButtons(PointerButtonFlag::Button1);
        motionEvent->SetModifiers(modifiers);

        auto sendingEvent = Event<>(motionEvent);
        _callbackOnPointer(_data, sendingEvent);
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (PointerType)pointingDeviceTypeToPointerType:(NSPointingDeviceType)pointingDeviceType
{
    switch (pointingDeviceType)
    {
        case NSPointingDeviceTypeCursor:
            return PointerType::Mouse;
        case NSPointingDeviceTypeEraser:
            return PointerType::Pen;
        case NSPointingDeviceTypePen:
            return PointerType::Pen;
        case NSPointingDeviceTypeUnknown:
            return PointerType::Other;
    }
    return PointerType::Other;
}

- (Flags<ModifierKeyFlag>)modifierFlagsToModifierKeyFlags:(NSEventModifierFlags)modifierFlags
{
    auto flags = Flags(ModifierKeyFlag::None);
    if (modifierFlags & NSEventModifierFlagShift)
    {
        flags |= ModifierKeyFlag::Shift;
    }
    if (modifierFlags & NSEventModifierFlagControl)
    {
        flags |= ModifierKeyFlag::Control;
    }
    if (modifierFlags & NSEventModifierFlagOption)
    {
        flags |= ModifierKeyFlag::Alt;
    }
    if (modifierFlags & NSEventModifierFlagCommand)
    {
        flags |= ModifierKeyFlag::Meta;
    }
    return flags;
}

- (Flags<PointerButtonFlag>)pressedMouseButtonsToButtonState
{
    auto buttonState = Flags(PointerButtonFlag::None);
    if (NSEvent.pressedMouseButtons & (1 << 0))
    {
        buttonState |= PointerButtonFlag::Button1;
    }
    if (NSEvent.pressedMouseButtons & (1 << 1))
    {
        buttonState |= PointerButtonFlag::Button2;
    }
    if (NSEvent.pressedMouseButtons & (1 << 2))
    {
        buttonState |= PointerButtonFlag::Button3;
    }
    if (NSEvent.pressedMouseButtons & (1 << 3))
    {
        buttonState |= PointerButtonFlag::ButtonX1;
    }
    if (NSEvent.pressedMouseButtons & (1 << 4))
    {
        buttonState |= PointerButtonFlag::ButtonX2;
    }
    return buttonState;
}

- (PointerId)mousePointerIdentifier
{
    static auto const mousePointerIdentifier = [self nextIdentifier];
    return PointerId(mousePointerIdentifier);
}

- (void)sendPointerEvent:(NSEvent*)event forMotion:(Event<PlatformPointerEvent::Motion>&)motionEvent
{
    @try 
    {
        auto const locationInView = [self convertPoint:event.locationInWindow fromView:nil];
        auto const buttons = [self pressedMouseButtonsToButtonState];
        auto const modifiers = [self modifierFlagsToModifierKeyFlags:event.modifierFlags];

        auto subtype = NSEventSubtypeMouseEvent;
        if (!motionEvent.Is<PlatformPointerEvent::Motion::Enter>() && !motionEvent.Is<PlatformPointerEvent::Motion::Leave>())
        {
            subtype = event.subtype;
        }

        auto pointerType = PointerType::Mouse;
        auto pointerIdentifier = PointerId([self mousePointerIdentifier]);
        if (subtype == NSEventSubtypeTabletProximity || subtype == NSEventSubtypeTabletPoint)
        {
            pointerType = [self pointingDeviceTypeToPointerType:event.pointingDeviceType];
            pointerIdentifier = event.pointingDeviceID;
        }

        motionEvent->SetPointerId(pointerIdentifier);
        motionEvent->SetPointerType(pointerType);
        motionEvent->SetPrimaryPointer(true);
        motionEvent->SetPosition({locationInView.x,  self.bounds.size.height- locationInView.y});
        motionEvent->SetButtons(buttons);
        motionEvent->SetModifiers(modifiers);
        motionEvent->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));

        auto sendingEvent = Event<>(motionEvent);
        _callbackOnPointer(_data, sendingEvent);
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)mouseDown:(NSEvent*)event
{
    @try
    {
        try
        {
            auto downEvent = Event<PlatformPointerEvent::Motion::Down>();
            SetPointerMotionEventParameter(event, downEvent, PointerButton::Button1);
            auto motionEvent = Event<PlatformPointerEvent::Motion>(downEvent);
            [self sendPointerEvent:event forMotion:motionEvent];
        }
        catch (...)
        {
            NSLog(@"Exception in mouseDown event handling");
            FW_DEBUG_ASSERT(false);
        }
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)mouseDragged:(NSEvent*)event
{
    @try
    {
        auto moveEvent = Event<PlatformPointerEvent::Motion::Move>();
        SetPointerMotionEventParameter(event, moveEvent, PointerButton::Button1);
        auto motionEvent = Event<PlatformPointerEvent::Motion>(moveEvent);
        [self sendPointerEvent:event forMotion:motionEvent];
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)mouseMoved:(NSEvent*)event
{
    @try
    {
        auto moveEvent = Event<PlatformPointerEvent::Motion::Move>();
        SetPointerMotionEventParameter(event, moveEvent, PointerButton::Unknown);
        auto motionEvent = Event<PlatformPointerEvent::Motion>(moveEvent);
        [self sendPointerEvent:event forMotion:motionEvent];
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)mouseUp:(NSEvent*)event
{
    @try
    {
        auto upEvent = Event<PlatformPointerEvent::Motion::Up>();
        SetPointerMotionEventParameter(event, upEvent, PointerButton::Button1);
        auto motionEvent = Event<PlatformPointerEvent::Motion>(upEvent);
        [self sendPointerEvent:event forMotion:motionEvent];
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)mouseEntered:(NSEvent*)event
{
    @try
    {
        auto motionEvent = Event<PlatformPointerEvent::Motion>(Event<PlatformPointerEvent::Motion::Enter>());
        [self sendPointerEvent:event forMotion:motionEvent];
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)mouseExited:(NSEvent*)event
{
    @try
    {
        auto motionEvent = Event<PlatformPointerEvent::Motion>(Event<PlatformPointerEvent::Motion::Leave>());
        [self sendPointerEvent:event forMotion:motionEvent];
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)rightMouseDown:(NSEvent*)event
{
    auto downEvent = Event<PlatformPointerEvent::Motion::Down>();
    SetPointerMotionEventParameter(event, downEvent, PointerButton::Button2);
    auto motionEvent = Event<PlatformPointerEvent::Motion>(downEvent);
    [self sendPointerEvent:event forMotion:motionEvent];
}

- (void)rightMouseDragged:(NSEvent*)event
{
    auto moveEvent = Event<PlatformPointerEvent::Motion::Move>();
    SetPointerMotionEventParameter(event, moveEvent, PointerButton::Button2);
    auto motionEvent = Event<PlatformPointerEvent::Motion>(moveEvent);
    [self sendPointerEvent:event forMotion:motionEvent];
}

- (void)rightMouseUp:(NSEvent*)event
{
    auto upEvent = Event<PlatformPointerEvent::Motion::Up>();
    SetPointerMotionEventParameter(event, upEvent, PointerButton::Button2);
    auto motionEvent = Event<PlatformPointerEvent::Motion>(upEvent);
    [self sendPointerEvent:event forMotion:motionEvent];
}

- (PointerButton)mouseOtherButtonFromEvent:(NSEvent*)event
{
    @try
    {
        if (event.buttonNumber == 2)
        {
            return PointerButton::Button3;
        }
        else if (event.buttonNumber == 3)
        {
            return PointerButton::ButtonX1;
        }
        else if (event.buttonNumber == 4)
        {
            return PointerButton::ButtonX2;
        }
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
    return PointerButton::Unknown;
}

- (void)otherMouseDown:(NSEvent*)event
{
    auto downEvent = Event<PlatformPointerEvent::Motion::Down>();
    SetPointerMotionEventParameter(event, downEvent, [self mouseOtherButtonFromEvent:event]);
    auto motionEvent = Event<PlatformPointerEvent::Motion>(downEvent);
    [self sendPointerEvent:event forMotion:motionEvent];
}

- (void)otherMouseDragged:(NSEvent*)event
{
    auto moveEvent = Event<PlatformPointerEvent::Motion::Move>();
    SetPointerMotionEventParameter(event, moveEvent, [self mouseOtherButtonFromEvent:event]);
    auto motionEvent = Event<PlatformPointerEvent::Motion>(moveEvent);
    [self sendPointerEvent:event forMotion:motionEvent];
}

- (void)otherMouseUp:(NSEvent*)event
{
    auto moveEvent = Event<PlatformPointerEvent::Motion::Up>();
    SetPointerMotionEventParameter(event, moveEvent, [self mouseOtherButtonFromEvent:event]);
    auto motionEvent = Event<PlatformPointerEvent::Motion>(moveEvent);
    [self sendPointerEvent:event forMotion:motionEvent];
}

- (void)scrollWheel:(NSEvent*)event
{
    auto const phase = event.phase;
    auto const momentumPhase = event.momentumPhase;
    auto const locationInView = [self convertPoint:event.locationInWindow fromView:nil];
    auto const buttons = [self pressedMouseButtonsToButtonState];
    auto const modifiers = [self modifierFlagsToModifierKeyFlags:event.modifierFlags];

    if (phase == NSEventPhaseNone && momentumPhase == NSEventPhaseNone)
    {
        @try
        {
            // Mouse scroll wheel event.
            auto wheelEventParameter = Event<PlatformPointerEvent::Action::Scroll>();
            wheelEventParameter->SetPointerId([self mousePointerIdentifier]);
            wheelEventParameter->SetPointerType(PointerType::Mouse);
            wheelEventParameter->SetPrimaryPointer(true);
            wheelEventParameter->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
            wheelEventParameter->SetPosition({locationInView.x, self.bounds.size.height - locationInView.y});
            wheelEventParameter->SetButtons(buttons);
            wheelEventParameter->SetModifiers(modifiers);
            wheelEventParameter->SetDeltaX(event.scrollingDeltaX);
            wheelEventParameter->SetDeltaY(event.scrollingDeltaY);
            wheelEventParameter->SetPrecision(event.hasPreciseScrollingDeltas ? PointerScrollPrecision::Precise : PointerScrollPrecision::Coarse);

            auto wheelEvent = Event<>(wheelEventParameter);
            _callbackOnPointer(_data, wheelEvent);
        }
        @catch (NSException* e)
        {
            NSLog(@"%@", e);
            FW_DEBUG_ASSERT(false);
        }
    }
    else if (
      phase == NSEventPhaseBegan || phase == NSEventPhaseChanged || phase == NSEventPhaseEnded || phase == NSEventPhaseCancelled || (phase == NSEventPhaseNone && momentumPhase != NSEventPhaseNone))
    {
        auto actionPhase = PointerActionPhase::None;
        if (phase == NSEventPhaseBegan)
        {
            actionPhase = PointerActionPhase::Begin;
        }
        else if (phase == NSEventPhaseChanged)
        {
            actionPhase = PointerActionPhase::Update;
        }
        else if (phase == NSEventPhaseEnded)
        {
            if (momentumPhase == NSEventPhaseNone || momentumPhase == NSEventPhaseEnded)
            {
                actionPhase = PointerActionPhase::End;
            }
            else
            {
                actionPhase = PointerActionPhase::Update;
            }
        }
        else if (phase == NSEventPhaseCancelled)
        {
            actionPhase = PointerActionPhase::Cancel;
        }
        else if (phase == NSEventPhaseNone)
        {
            if (momentumPhase == NSEventPhaseChanged)
            {
                actionPhase = PointerActionPhase::Update;
            }
            else if (momentumPhase == NSEventPhaseEnded)
            {
                actionPhase = PointerActionPhase::End;
            }
            else if (momentumPhase == NSEventPhaseCancelled)
            {
                actionPhase = PointerActionPhase::Cancel;
            }
        }

        @try
        {
            auto scrollEventParameter = Event<PlatformPointerEvent::Action::Swipe>();
            scrollEventParameter->SetPointerId([self mousePointerIdentifier]);
            scrollEventParameter->SetPointerType(PointerType::TouchPad);
            scrollEventParameter->SetPrimaryPointer(true);
            scrollEventParameter->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
            scrollEventParameter->SetPosition({locationInView.x, self.bounds.size.height - locationInView.y});
            scrollEventParameter->SetButtons(buttons);
            scrollEventParameter->SetModifiers(modifiers);
            scrollEventParameter->SetPhase(actionPhase);
            scrollEventParameter->SetDeltaX(event.scrollingDeltaX);
            scrollEventParameter->SetDeltaY(event.scrollingDeltaY);
            scrollEventParameter->SetInertial(momentumPhase != NSEventPhaseNone);

            auto scrollEvent = Event<>(scrollEventParameter);
            _callbackOnPointer(_data, scrollEvent);
        }
        @catch (NSException* e)
        {
            NSLog(@"%@", e);
            FW_DEBUG_ASSERT(false);
        }
    }
}

- (void)sendPointerEventForTablet:(NSEvent*)event
{
    // TODO:
}

- (void)tabletProximity:(NSEvent*)event
{
    [self sendPointerEventForTablet:event];
}

- (void)tabletPoint:(NSEvent*)event
{
    [self sendPointerEventForTablet:event];
}

- (void)touchesBeganWithEvent:(NSEvent*)event
{
    auto touches = [event touchesMatchingPhase:NSTouchPhaseBegan inView:self];

    for (NSTouch* touch in touches)
    {
        if ([_identifiers objectForKey:touch.identity] == nil)
        {
            [_identifiers setObject:[NSNumber numberWithUnsignedLongLong:[self nextIdentifier]] forKey:touch.identity];
        }
        auto downEvent = Event<PlatformPointerEvent::Motion::Down>();
        downEvent->SetButton(PointerButton::Button1);
        downEvent->SetAltitude(90);
        downEvent->SetPressure(1.0);
        auto motionEvent = Event<PlatformPointerEvent::Motion>(downEvent);
        [self sendPointerEvent:event forMotion:motionEvent byTouch:touch];
    }
}

- (void)touchesMovedWithEvent:(NSEvent*)event
{
    auto touches = [event touchesMatchingPhase:NSTouchPhaseMoved inView:self];

    for (NSTouch* touch in touches)
    {
        if ([_identifiers objectForKey:touch.identity])
        {
            auto moveEvent = Event<PlatformPointerEvent::Motion::Move>();
            moveEvent->SetAltitude(90);
            moveEvent->SetPressure(1);
            moveEvent->SetButton(PointerButton::Button1);
            auto motionEvent = Event<PlatformPointerEvent::Motion>(moveEvent);
            [self sendPointerEvent:event forMotion:motionEvent byTouch:touch];
        }
    }
}

- (void)touchesEndedWithEvent:(NSEvent*)event
{
    auto touches = [event touchesMatchingPhase:NSTouchPhaseEnded inView:self];

    for (NSTouch* touch in touches)
    {
        if ([_identifiers objectForKey:touch.identity])
        {
            [_identifiers removeObjectForKey:touch.identity];
            auto upEvent = Event<PlatformPointerEvent::Motion::Up>();
            upEvent->SetAltitude(90);
            upEvent->SetButton(PointerButton::Button1);
            auto motionEvent = Event<PlatformPointerEvent::Motion>(upEvent);
            [self sendPointerEvent:event forMotion:motionEvent byTouch:touch];
        }
    }
}

- (void)touchesCancelledWithEvent:(NSEvent*)event
{
    auto touches = [event touchesMatchingPhase:NSTouchPhaseCancelled inView:self];

    for (NSTouch* touch in touches)
    {
        if ([_identifiers objectForKey:touch.identity])
        {
            [_identifiers removeObjectForKey:touch.identity];
            auto motionEvent = Event<PlatformPointerEvent::Motion>(Event<PlatformPointerEvent::Motion::Cancel>());
            [self sendPointerEvent:event forMotion:motionEvent byTouch:touch];
        }
    }
}

- (PointerActionPhase)actionPhaseFromEvent:(NSEvent*)event
{
    switch (event.phase)
    {
        case NSEventPhaseBegan:
            return PointerActionPhase::Begin;
        case NSEventPhaseChanged:
            return PointerActionPhase::Update;
        case NSEventPhaseEnded:
            return PointerActionPhase::End;
        case NSEventPhaseCancelled:
            return PointerActionPhase::Cancel;
    }
    return PointerActionPhase::None;
}

- (void)sendPointerEvent:(NSEvent*)event forAction:(Event<PlatformPointerEvent::Action>&)actionEvent
{
    @try
    {
        auto const locationInView = [self convertPoint:event.locationInWindow fromView:nil];

        actionEvent->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
        actionEvent->SetPointerType(PointerType::TouchPad);
        actionEvent->SetPointerId([self mousePointerIdentifier]);
        actionEvent->SetPrimaryPointer(true);
        actionEvent->SetPosition({locationInView.x, self.bounds.size.height - locationInView.y});

        auto sendingEvent = Event<>(actionEvent);
        _callbackOnPointer(_data, sendingEvent);
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)magnifyWithEvent:(NSEvent*)event
{
    auto magnifyEventParameter = Event<PlatformPointerEvent::Action::Magnify>();
    magnifyEventParameter->SetScale(event.magnification);
    magnifyEventParameter->SetPhase([self actionPhaseFromEvent:event]);
    auto actionEvent = Event<PlatformPointerEvent::Action>(magnifyEventParameter);
    [self sendPointerEvent:event forAction:actionEvent];
}

- (void)rotateWithEvent:(NSEvent*)event
{
    auto actionEventParameter = Event<PlatformPointerEvent::Action::Rotate>();
    actionEventParameter->SetRotation(event.rotation);
    actionEventParameter->SetPhase([self actionPhaseFromEvent:event]);
    auto actionEvent = Event<PlatformPointerEvent::Action>(actionEventParameter);
    [self sendPointerEvent:event forAction:actionEvent];
}

- (void)swipeWithEvent:(NSEvent*)event
{
    auto actionEventParameter = Event<PlatformPointerEvent::Action::Swipe>();
    actionEventParameter->SetDeltaX(-event.deltaX);
    actionEventParameter->SetDeltaY(-event.deltaY);
    actionEventParameter->SetPhase([self actionPhaseFromEvent:event]);
    auto actionEvent = Event<PlatformPointerEvent::Action>(actionEventParameter);
    [self sendPointerEvent:event forAction:actionEvent];
}

- (void)keyDown:(NSEvent*)event
{
    @try
    {
        auto const composingBefore = [self hasMarkedText];
        [[self inputContext] handleEvent:event];
        auto const composingAfter = [self hasMarkedText];

        auto keyEventParameter = Event<PlatformKeyEvent::Down>();
        keyEventParameter->SetKey(PlatformKeyboardLayoutMac::MapControlCharsToNamedKey(event.characters));
        keyEventParameter->SetUnmodifiedKey(PlatformKeyboardLayoutMac::MapControlCharsToNamedKey([event charactersByApplyingModifiers:0]));
        keyEventParameter->SetText(PlatformStringFunctionMac::ConvertNSStringToString(event.characters));
        keyEventParameter->SetModifiers([self modifierFlagsToModifierKeyFlags:event.modifierFlags]);
        keyEventParameter->SetRepeat(event.isARepeat);
        keyEventParameter->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
        keyEventParameter->SetComposing(composingBefore || composingAfter);
        auto keyEvent = Event<>(keyEventParameter);
        _callbackOnKey(_data, keyEvent);

        if (_inputMethod)
        {
            if (auto const editable = _inputMethod->GetEditable())
            {
                editable->CompositionUpdate();

                if (!composingAfter)
                {
                    editable->CompositionState(false);
                }
            }
        }
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)keyUp:(NSEvent*)event
{
    @try
    {
        auto keyEventParameter = Event<PlatformKeyEvent::Up>();
        keyEventParameter->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
        keyEventParameter->SetKey(PlatformKeyboardLayoutMac::MapControlCharsToNamedKey(event.characters));
        keyEventParameter->SetUnmodifiedKey(PlatformKeyboardLayoutMac::MapControlCharsToNamedKey([event charactersByApplyingModifiers:0]));
        keyEventParameter->SetComposing([self hasMarkedText]);
        auto keyEvent = Event<>(keyEventParameter);
        _callbackOnKey(_data, keyEvent);
    }
    @catch (NSException* e)
    {
        NSLog(@"%@", e);
        FW_DEBUG_ASSERT(false);
    }
}

- (void)flagsChanged:(NSEvent*)event
{
    auto const modifierFlags = [event modifierFlags];
    auto const keyCode = [event keyCode];

    auto keyDown = False;
    auto key = String();
    if (keyCode == kVK_Command || keyCode == kVK_RightCommand)
    {
        key = Key::Meta;
        keyDown = (modifierFlags & NSEventModifierFlagCommand) != 0;
    }
    else if (keyCode == kVK_Control || keyCode == kVK_RightControl)
    {
        key = Key::Control;
        keyDown = (modifierFlags & NSEventModifierFlagControl) != 0;
    }
    else if (keyCode == kVK_Option || keyCode == kVK_RightOption)
    {
        key = Key::Alt;
        keyDown = (modifierFlags & NSEventModifierFlagOption) != 0;
    }
    else if (keyCode == kVK_Shift || keyCode == kVK_RightShift)
    {
        key = Key::Shift;
        keyDown = (modifierFlags & NSEventModifierFlagShift) != 0;
    }
    else
    {
        return;
    }

    if (keyDown)
    {
        auto keyEventParameter = Event<PlatformKeyEvent::Down>();
        keyEventParameter->SetKey(key);
        keyEventParameter->SetUnmodifiedKey(key);
        keyEventParameter->SetModifiers([self modifierFlagsToModifierKeyFlags:modifierFlags]);
        keyEventParameter->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
        auto keyEvent = Event<>(keyEventParameter);
        _callbackOnKey(_data, keyEvent);
    }
    else
    {
        auto keyEventParameter = Event<PlatformKeyEvent::Up>();
        keyEventParameter->SetTimestamp(NSTimeIntervalToMonotonicTime(event.timestamp));
        keyEventParameter->SetKey(key);
        keyEventParameter->SetUnmodifiedKey(key);
        auto keyEvent = Event<>(keyEventParameter);
        _callbackOnKey(_data, keyEvent);
    }
}

- (void)insertText:(id)string replacementRange:(NSRange)replacementRange
{
    if (_inputMethod)
    {
        [_inputMethod->GetTextInputClient() insertText:string replacementRange:replacementRange];
    }
}

- (void)doCommandBySelector:(SEL)selector
{
    if (_inputMethod)
    {
        [_inputMethod->GetTextInputClient() doCommandBySelector:selector];
    }
}

- (void)setMarkedText:(id)string selectedRange:(NSRange)selectedRange replacementRange:(NSRange)replacementRange
{
    if (_inputMethod)
    {
        [_inputMethod->GetTextInputClient() setMarkedText:string selectedRange:selectedRange replacementRange:replacementRange];
    }
}

- (void)unmarkText
{
    if (_inputMethod)
    {
        [_inputMethod->GetTextInputClient() unmarkText];
    }
}

- (NSRange)selectedRange
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() selectedRange];
    }
    return NSMakeRange(NSNotFound, 0);
}

- (NSRange)markedRange
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() markedRange];
    }
    return NSMakeRange(NSNotFound, 0);
}

- (BOOL)hasMarkedText
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() hasMarkedText];
    }
    return NO;
}

- (nullable NSAttributedString*)attributedSubstringForProposedRange:(NSRange)range actualRange:(nullable NSRangePointer)actualRange
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() attributedSubstringForProposedRange:range actualRange:actualRange];
    }
    return nil;
}

- (NSArray<NSAttributedStringKey>*)validAttributesForMarkedText
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() validAttributesForMarkedText];
    }
    return @[];
}

- (NSRect)firstRectForCharacterRange:(NSRange)range actualRange:(nullable NSRangePointer)actualRange
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() firstRectForCharacterRange:range actualRange:actualRange];
    }
    return NSZeroRect;
}

- (NSUInteger)characterIndexForPoint:(NSPoint)point
{
    if (_inputMethod)
    {
        return [_inputMethod->GetTextInputClient() characterIndexForPoint:point];
    }
    return NSNotFound;
}
@end

@interface PlatformCustomWindow : NSWindow 
@end

@implementation PlatformCustomWindow
- (BOOL)canBecomeKeyWindow
{
    return YES;
}
@end

@interface PlatformWindowDelegate : NSObject <NSWindowDelegate>
@property(assign, nonatomic) void* data;
@property(assign, nonatomic) void (*callbackOnResize)(void* data);
@property(assign, nonatomic) void (*callbackOnMove)(void* data);
@property(assign, nonatomic) void (*callbackOnScreenChange)(void* data);
@property(assign, nonatomic) void (*callbackOnScreenProfileChange)(void* data);
@property(assign, nonatomic) void (*callbackOnBackingPropertyChange)(void* data);
@property(assign, nonatomic) void (*callbackOnBecomeKey)(void* data);
@property(assign, nonatomic) void (*callbackOnResignKey)(void* data);
@property(assign, nonatomic) BOOL (*callbackOnShouldClose)(void* data);
@property(assign, nonatomic) void (*callbackOnFrameUpdate)(void* data, CADisplayLink* displayLink);
@property(assign, nonatomic) BOOL (*callbackOnWillClose)(void* data);
@property(strong, nonatomic) NSWindow* window;
@property(strong, nonatomic) CADisplayLink* displayLink;
@property(assign, nonatomic) NSRect restoredFrame;
@property(assign, nonatomic) NSRect zoomedRect;
- (instancetype)initWithOptions:(PlatformWindowOptions const&)options;
- (void)setContentView:(NSView*)contentView;
- (void)windowDidResize:(NSNotification*)notification;
- (void)windowDidMove:(NSNotification*)notification;
- (void)windowDidChangeScreen:(NSNotification*)notification;
- (void)windowDidChangeScreenProfile:(NSNotification*)notification;
- (void)windowDidChangeBackingProperties:(NSNotification*)notification;
- (void)windowDidBecomeKey:(NSNotification*)notification;
- (void)windowDidResignKey:(NSNotification*)notification;
- (BOOL)windowShouldClose:(NSWindow*)sender;
- (BOOL)windowShouldZoom:(NSWindow *)window toFrame:(NSRect)newFrame;
- (void)windowWillClose:(NSNotification*)notification;
- (void)windowWillMiniaturize:(NSNotification *)notification;
- (NSRect)windowWillUseStandardFrame:(NSWindow *)window defaultFrame:(NSRect)newFrame;
- (void)requestFrame;
- (void)displayLinkDidUpdate:(CADisplayLink*)sender;
- (void)destroyWindow;
@end

@implementation PlatformWindowDelegate

- (NSWindowStyleMask)getStyleMaskFrom:(PlatformWindowOptions const&)options
{
    auto style = NSWindowStyleMask(0);

    style |= NSWindowStyleMaskFullSizeContentView;

    if (options.closable)
    {
        style |= NSWindowStyleMaskClosable;
    }

    if (options.resizable)
    {
        style |= NSWindowStyleMaskResizable;
    }

    if (options.minimizable)
    {
        style |= NSWindowStyleMaskMiniaturizable;
    }

    if (!options.hasFrame)
    {
        style |= NSWindowStyleMaskBorderless;
    }

    if (options.hasTitleBar)
    {
        style |= NSWindowStyleMaskTitled;
    }
    return style;
}

- (instancetype)initWithOptions:(PlatformWindowOptions const&)options
{
    self = [super init];

    if (self)
    {
        auto const style = [self getStyleMaskFrom:options];
        _window = [[PlatformCustomWindow alloc] initWithContentRect:NSMakeRect(0, 0, 500, 500) styleMask:style backing:NSBackingStoreBuffered defer:YES];
        [_window setReleasedWhenClosed:NO];
        [_window setTitlebarAppearsTransparent:YES];
        [_window setLevel:NSNormalWindowLevel];

        if (!options.hasFrame)
        {
            [_window setHasShadow:NO];
        }

        if (options.backgroundStyle == WindowBackgroundStyle::System)
        {
            [_window setBackgroundColor:nil];
        }
        else if (options.backgroundStyle == WindowBackgroundStyle::Transparent)
        {
            [_window setBackgroundColor:[NSColor colorWithRed:0 green:0 blue:0 alpha:0]];
        }

        _displayLink = [_window displayLinkWithTarget:self selector:@selector(displayLinkDidUpdate:)];
        [_displayLink setPaused:YES];
        [_displayLink addToRunLoop:[NSRunLoop currentRunLoop] forMode:NSRunLoopCommonModes];

        [_window setDelegate:self];
    }
    return self;
}

- (void)setContentView:(NSView*)contentView
{
    [contentView setAutoresizingMask:(NSViewWidthSizable | NSViewHeightSizable)];
    [_window setContentView:contentView];
}

- (void)windowDidResize:(NSNotification*)notification
{
    if (_data && _callbackOnResize)
    {
        _callbackOnResize(_data);
    }
}

- (void)windowDidMove:(NSNotification*)notification
{
    if (_data && _callbackOnMove)
    {
        _callbackOnMove(_data);
    }
}

- (void)windowDidChangeScreen:(NSNotification*)notification
{
    if (_data && _callbackOnScreenChange)
    {
        _callbackOnScreenChange(_data);
    }
}

- (void)windowDidChangeScreenProfile:(NSNotification*)notification
{
    if (_data && _callbackOnScreenProfileChange)
    {
        _callbackOnScreenProfileChange(_data);
    }
}

- (void)windowDidChangeBackingProperties:(NSNotification*)notification
{
    if (_data && _callbackOnBackingPropertyChange)
    {
        _callbackOnBackingPropertyChange(_data);
    }
}

- (void)windowDidBecomeKey:(NSNotification*)notification
{
    FW_DEBUG_LOG_INFO("windowDidBecomeKey: wn={} akw={} level={}", self.window.windowNumber, NSApp.keyWindow.windowNumber, self.window.level);
    if (_data && _callbackOnBecomeKey)
    {
        _callbackOnBecomeKey(_data);
    }
}

- (void)windowDidResignKey:(NSNotification*)notification
{
    FW_DEBUG_LOG_INFO("windowDidResignKey: wn={} akw={} level={}", self.window.windowNumber, NSApp.keyWindow.windowNumber, self.window.level);
    if (_window && _data && _callbackOnResignKey)
    {
        _callbackOnResignKey(_data);
    }
}

- (BOOL)windowShouldClose:(NSWindow*)sender
{
    if (_data && _callbackOnShouldClose)
    {
        return _callbackOnShouldClose(_data);
    }
    return YES;
}

- (BOOL)windowShouldZoom:(NSWindow*)window toFrame:(NSRect)newFrame
{
    if (NSEqualRects(newFrame, _zoomedRect))
    {
        _restoredFrame = [self.window frame];
    }
    return YES;
}

- (void)windowWillClose:(NSNotification*)notification
{
    if (_data && _callbackOnWillClose)
    {
        _callbackOnWillClose(_data);
    }
}

- (void)windowWillMiniaturize:(NSNotification*)notification
{
    _restoredFrame = [self.window frame];
}

- (NSRect)windowWillUseStandardFrame:(NSWindow*)window defaultFrame:(NSRect)newFrame
{
    _zoomedRect = newFrame;
    return newFrame;
}

- (void)requestFrame
{
    [_displayLink setPaused:NO];
}

- (void)displayLinkDidUpdate:(CADisplayLink*)sender
{
    [sender setPaused:YES];
    if (_data && _callbackOnFrameUpdate)
    {
        _callbackOnFrameUpdate(_data, sender);
    }
}

- (void)destroyWindow
{
    if (_window)
    {
        [_displayLink invalidate];
        _displayLink = nil;
        [_window orderOut:nil];
        _window = nil;
    }
}

@end

namespace FW_DETAIL_NS
{
auto PlatformWindowMac::Make(
  Shared<PlatformWindowContextMac> const& context,
  Shared<PlatformViewLayerVisualContextMac> const& visualContext,
  PlatformWindowOptions const& options,
  Delegate const& delegate) -> Shared<PlatformWindowMac>
{
    return PlatformWindow::MakeDerived<PlatformWindowMac>(context, visualContext, options, delegate);
}

PlatformWindowMac::PlatformWindowMac(
  PassKey<PlatformWindow> key,
  Shared<PlatformWindowContextMac> const& context,
  Shared<PlatformViewLayerVisualContextMac> const& visualContext,
  PlatformWindowOptions const& options,
  Delegate const& delegate)
  : PlatformWindow(key, delegate)
  , _context {context}
  , _visualContext {visualContext}
  , _options {options}
  , _sizeConstraints {BoxConstraints::MakeUnconstrained()}
{
}

PlatformWindowMac::~PlatformWindowMac()
{
    if (_windowContentView)
    {
        _windowContentView.data = nullptr;
        _windowContentView.callbackOnPointer = nullptr;
        _windowContentView.callbackOnKey = nullptr;
    }

    if (_windowDelegate)
    {
        _windowDelegate.data = nullptr;
        _windowDelegate.callbackOnResize = nullptr;
        _windowDelegate.callbackOnMove = nullptr;
        _windowDelegate.callbackOnScreenChange = nullptr;
        _windowDelegate.callbackOnScreenProfileChange = nullptr;
        _windowDelegate.callbackOnBackingPropertyChange = nullptr;
        _windowDelegate.callbackOnBecomeKey = nullptr;
        _windowDelegate.callbackOnResignKey = nullptr;
        _windowDelegate.callbackOnShouldClose = nullptr;
        _windowDelegate.callbackOnFrameUpdate = nullptr;
        _windowDelegate.callbackOnWillClose = nullptr;
    }

    if (!IsClosed())
    {
        Close();
    }
}

auto PlatformWindowMac::IsVisible() -> Bool
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                return _windowDelegate.window.isVisible;
            }
        }
        return false;
    }
}

auto PlatformWindowMac::SetVisible(Bool const visible) -> void
{
    @autoreleasepool
    {
        if (IsClosed())
        {
            return;
        }

        if (_windowDelegate.window)
        {
            if (visible != Bool(_windowDelegate.window.isVisible))
            {
                if (visible)
                {
                    if (CanMakeVisible())
                    {
                        [_windowDelegate.window makeKeyAndOrderFront:nil];

                        if (_context)
                        {
                            _context->UpdateWindowLevel();
                        }
                    }
                }
                else
                {
                    [_windowDelegate.window orderOut:nil];
                }
            }
        }
    }
}

auto PlatformWindowMac::IsActive() -> Bool
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                return [_windowDelegate.window isKeyWindow];
            }
        }
        return false;
    }
}

auto PlatformWindowMac::SetActive() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window makeKeyAndOrderFront:nil];
            }
        }
    }
}

auto PlatformWindowMac::IsFocused() -> Bool
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                return [_windowDelegate.window isKeyWindow];
            }
        }
        return false;
    }
}

auto PlatformWindowMac::SetFocus() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                return [_windowDelegate.window makeKeyWindow];
            }
        }
    }
}

auto PlatformWindowMac::GetFrameRect() -> Rect<Vp>
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                return NativeToVpRect(_windowDelegate.window.frame);
            }
        }
        return {};
    }
}

auto PlatformWindowMac::SetFrameRect(Rect<Vp> const& rect) -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window setFrame:VpToNativeRect(rect) display:NO];
            }
        }
    }
}

auto PlatformWindowMac::CapturePointer(PointerId const id) -> void
{
    (void)id;
}

auto PlatformWindowMac::ReleasePointer(PointerId const id) -> void
{
    (void)id;
}

auto PlatformWindowMac::GetRestoredFrameRect() -> Rect<Vp>
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            auto const window = _windowDelegate.window;
            if (window.isZoomed)
            {
                return NativeToVpRect([_windowDelegate restoredFrame]);
            }
            else
            {
                return GetFrameRect();
            }
        }
        return {};
    }
}

auto PlatformWindowMac::SetRestoredFrameRect(Rect<Vp> const& rect) -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                if (_windowDelegate.window.isZoomed)
                {
                    // TODO: Currently not supported.
                }
                else
                {
                    SetFrameRect(rect);
                }
            }
        }
    }
}

auto PlatformWindowMac::GetAreaBounds(WindowArea const windowArea) -> std::vector<Rect<Dp>>
{
    @autoreleasepool
    {
        if (IsClosed())
        {
            return {};
        }

        if (_windowDelegate.window)
        {
            if (windowArea == WindowArea::TitleBar)
            {
                auto getButtonFrame = [&](NSWindowButton buttonType) -> Rect<Vp> {
                    if (auto const button = [_windowDelegate.window standardWindowButton:buttonType])
                    {
                        auto const frame = [button convertRect:button.bounds toView:nil];
                        return Rect<Vp>::Make(Point<Vp>(frame.origin.x, _windowDelegate.window.frame.size.height - (frame.origin.y + frame.size.height)), Size<Vp>(frame.size.width, frame.size.height));
                    }
                    return Rect<Vp>();
                };
                return {
                  UnitFunction::ConvertVpToDp(getButtonFrame(NSWindowCloseButton), GetDisplayScale()),
                  UnitFunction::ConvertVpToDp(getButtonFrame(NSWindowMiniaturizeButton), GetDisplayScale()),
                  UnitFunction::ConvertVpToDp(getButtonFrame(NSWindowZoomButton), GetDisplayScale()),
                };
            }
        }
    }
    return {};
}

auto PlatformWindowMac::GetAreaInsets(WindowArea const area) -> EdgeInsets
{
    @autoreleasepool
    {
        if (IsClosed())
        {
            return {};
        }

        auto const window = _windowDelegate.window;
        if (window)
        {
            if (area == WindowArea::Frame)
            {
                auto const frame = window.frame;
                auto const contentRect = [NSWindow contentRectForFrameRect:frame styleMask:window.styleMask];
                return EdgeInsets(
                  contentRect.origin.x - frame.origin.x,
                  contentRect.origin.y + contentRect.size.height - frame.origin.y - frame.size.height,
                  contentRect.origin.x + contentRect.size.width - frame.origin.x - frame.size.width,
                  contentRect.origin.y - frame.origin.y);
            }
            else if (area == WindowArea::TitleBar)
            {
                auto titleBarHeight = Dp(0);
                if (window.styleMask & NSWindowStyleMaskTitled)
                {
                    titleBarHeight = Dp(window.frame.size.height - (window.contentLayoutRect.origin.y + window.contentLayoutRect.size.height));
                }
                return EdgeInsets(0, titleBarHeight, 0, 0);
            }
        }
        return {};
    }
}

auto PlatformWindowMac::GetDisplayScale() -> DisplayScale
{
    return 1.0;
}

auto PlatformWindowMac::GetBackingScale() -> BackingScale
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                return _windowDelegate.window.backingScaleFactor;
            }
        }
        return 1.0;
    }
}

auto PlatformWindowMac::GetSizeConstraints() -> BoxConstraints
{
    return _sizeConstraints;
}

auto PlatformWindowMac::SetSizeConstraints(BoxConstraints const& constraints) -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            _sizeConstraints = constraints;

            if (_windowDelegate.window)
            {
                auto const minSize = constraints.GetMinSize();
                auto const maxSize = constraints.GetMaxSize();
                [_windowDelegate.window setMinSize:NSMakeSize(static_cast<CGFloat>(minSize.width), static_cast<CGFloat>(minSize.height))];
                [_windowDelegate.window setMaxSize:NSMakeSize(static_cast<CGFloat>(maxSize.width), static_cast<CGFloat>(maxSize.height))];
            }
        }
    }
}

auto PlatformWindowMac::GetTitle() -> String
{
    return _title;
}

auto PlatformWindowMac::SetTitle(String const& title) -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                auto const nsTitle = PlatformStringFunctionMac::ConvertStringToNSString(title);
                [_windowDelegate.window setTitle:nsTitle];
            }
        }
    }
}

auto PlatformWindowMac::Minimize() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window miniaturize:nil];
            }
        }
    }
}

auto PlatformWindowMac::Maximize() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window setIsZoomed:YES];
            }
        }
    }
}

auto PlatformWindowMac::Restore() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window setIsZoomed:NO];
            }
        }
    }
}

auto PlatformWindowMac::IsClosed() -> Bool
{
    @autoreleasepool
    {
        if (_windowDelegate.window)
        {
            return _closed;
        }
        return true;
    }
}

auto PlatformWindowMac::RequestClose() -> Async<Bool>
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window performClose:nil];
            }
            co_return true;
        }
        co_return false;
    }
}

auto PlatformWindowMac::Close() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            if (_windowDelegate.window)
            {
                [_windowDelegate.window close];
            }
        }
    }
}

auto PlatformWindowMac::RequestFrame() -> void
{
    @autoreleasepool
    {
        if (!IsClosed())
        {
            [_windowDelegate requestFrame];
        }
    }
}

auto PlatformWindowMac::GetFrameTime() -> MonotonicTime
{
    return _currentFrameTime;
}

auto PlatformWindowMac::GetViewLayer() -> Shared<PlatformViewLayer>
{
    return _rootViewLayer;
}

auto PlatformWindowMac::GetInputMethod() -> Shared<PlatformInputMethod>
{
    @autoreleasepool
    {
        return [_windowContentView inputMethod];
    }
}

auto PlatformWindowMac::SetBackgroundColor(RGBColor const& color) -> void
{
    @autoreleasepool
    {
        if (IsClosed())
        {
            return;
        }

        if (_options.backgroundStyle == WindowBackgroundStyle::Solid)
        {
            [_windowDelegate.window setBackgroundColor:[NSColor colorWithRed:static_cast<CGFloat>(color.GetRed().GetValue())
                                                                       green:static_cast<CGFloat>(color.GetGreen().GetValue())
                                                                        blue:static_cast<CGFloat>(color.GetBlue().GetValue())
                                                                       alpha:1.0]];
        }
    }
}

auto PlatformWindowMac::GetNativeHandle() -> NSWindow*
{
    @autoreleasepool
    {
        return _windowDelegate.window;
    }
}

auto PlatformWindowMac::IsOwned() const -> Bool
{
    return _options.owner != nullptr;
}

auto PlatformWindowMac::IsOwnerOf(PlatformWindowMac const& window) const -> Bool
{
    auto owner = window.GetOwner();
    while (owner)
    {
        if (owner.GetPointer() == GetSelf().GetPointer())
        {
            return true;
        }
        owner = owner->GetOwner();
    }
    return false;
}

auto PlatformWindowMac::GetOwner() -> Shared<PlatformWindowMac>
{
    return _options.owner.TryAs<PlatformWindowMac>();
}

auto PlatformWindowMac::GetOwner() const -> Shared<PlatformWindowMac const>
{
    return _options.owner.TryAs<PlatformWindowMac>();
}

auto PlatformWindowMac::GetRootOwner() -> Shared<PlatformWindowMac>
{
    auto owner = GetOwner();
    if (owner)
    {
        return owner->GetRootOwner();
    }
    return GetSelf();
}

auto PlatformWindowMac::GetOwnedWindows() -> std::vector<Weak<PlatformWindowMac>> const&
{
    return _ownedWindows;
}

auto PlatformWindowMac::RemoveOwnedWindow(Shared<PlatformWindowMac> const& window) -> void
{
    auto it = std::find_if(_ownedWindows.begin(), _ownedWindows.end(), [&](auto const& owned) { return owned.Lock() == window; });
    if (it != _ownedWindows.end())
    {
        _ownedWindows.erase(it);
    }
}

///
/// @brief Moves this window to the front of its owner's owned windows.
///
/// @note This function does not change the actual z-order of the windows on the screen; it only updates the internal owned windows list.
///
auto PlatformWindowMac::OrderFront() -> void
{
    if (auto owner = GetOwner())
    {
        auto const self = GetSelf();
        auto& ownedWindows = owner->_ownedWindows;
        auto it = std::find_if(ownedWindows.begin(), ownedWindows.end(), [&](auto const& owned) { return owned.Lock() == self; });
        if (it != ownedWindows.end())
        {
            std::rotate(it, it + 1, ownedWindows.end());
        }
    }
}

#define FW_MAKE_CALLBACK(func)                                    \
    [](void* data) {                                              \
        auto const _this = static_cast<PlatformWindowMac*>(data); \
        return _this->func();                                     \
    }

#define FW_MAKE_CALLBACK_WITH_EVENT(func)                         \
    [](void* data, Event<>& event) {                              \
        auto const _this = static_cast<PlatformWindowMac*>(data); \
        return _this->func(event);                                \
    }

#define FW_MAKE_CALLBACK_WITH_DISPLAY_LINK(func)                  \
    [](void* data, CADisplayLink* displayLink) {                  \
        auto const _this = static_cast<PlatformWindowMac*>(data); \
        return _this->func(displayLink);                          \
    }

auto PlatformWindowMac::Initialize() -> void
{
    @autoreleasepool
    {
        if (auto owner = GetOwner())
        {
            owner->_ownedWindows.push_back(GetSelf());
        }

        _windowContentView = [[PlatformWindowContentView alloc] initWithFrame:NSMakeRect(0, 0, 1, 1)];
        _windowDelegate = [[PlatformWindowDelegate alloc] initWithOptions:_options];

        [_windowDelegate setContentView:_windowContentView];

        [_windowContentView setData:this];
        [_windowContentView setCallbackOnPointer:FW_MAKE_CALLBACK_WITH_EVENT(CallbackOnPointer)];
        [_windowContentView setCallbackOnKey:FW_MAKE_CALLBACK_WITH_EVENT(CallbackOnKey)];

        [_windowDelegate setData:this];
        [_windowDelegate setCallbackOnResize:FW_MAKE_CALLBACK(CallbackOnResize)];
        [_windowDelegate setCallbackOnMove:FW_MAKE_CALLBACK(CallbackOnMove)];
        [_windowDelegate setCallbackOnScreenChange:FW_MAKE_CALLBACK(CallbackOnScreenChange)];
        [_windowDelegate setCallbackOnScreenProfileChange:FW_MAKE_CALLBACK(CallbackOnScreenProfileChange)];
        [_windowDelegate setCallbackOnBackingPropertyChange:FW_MAKE_CALLBACK(CallbackOnBackingPropertyChange)];
        [_windowDelegate setCallbackOnBecomeKey:FW_MAKE_CALLBACK(CallbackOnBecomeKey)];
        [_windowDelegate setCallbackOnResignKey:FW_MAKE_CALLBACK(CallbackOnResignKey)];
        [_windowDelegate setCallbackOnShouldClose:FW_MAKE_CALLBACK(CallbackOnShouldClose)];
        [_windowDelegate setCallbackOnWillClose:FW_MAKE_CALLBACK(CallbackOnWillClose)];
        [_windowDelegate setCallbackOnFrameUpdate:FW_MAKE_CALLBACK_WITH_DISPLAY_LINK(CallbackOnFrameUpdate)];

        _rootViewLayer = PlatformRootViewLayerMac::Make(_visualContext, _windowDelegate.window);
        _rootViewLayer->SetBackingScale(GetBackingScale());
        _currentFrameTime = NSTimeIntervalToMonotonicTime(_windowDelegate.displayLink.targetTimestamp);
    }
}

auto PlatformWindowMac::CallbackOnPointer(Event<>& event) -> void
{
    SendPointerEvent(event);
}

auto PlatformWindowMac::CallbackOnKey(Event<>& event) -> void
{
    SendKeyEvent(event);
}

auto PlatformWindowMac::CallbackOnResize() -> void
{
    {
        auto event = Event<>(Event<PlatformWindowEvent::SizeChanged>());
        SendWindowEvent(event);
    }
    {
        auto event = Event<>(Event<PlatformWindowEvent::AreaChanged>());
        SendWindowEvent(event);
    }
    Frame(_windowDelegate.displayLink.targetTimestamp);
}

auto PlatformWindowMac::CallbackOnMove() -> void
{
    auto event = Event<>(Event<PlatformWindowEvent::PositionChanged>());
    SendWindowEvent(event);
}

auto PlatformWindowMac::CallbackOnScreenChange() -> void
{
}

auto PlatformWindowMac::CallbackOnScreenProfileChange() -> void
{
}

auto PlatformWindowMac::CallbackOnBackingPropertyChange() -> void
{
    if (_rootViewLayer)
    {
        _rootViewLayer->SetBackingScale(GetBackingScale());
        RequestFrame();
    }
    auto event = Event<>(Event<PlatformWindowEvent::BackingScaleChanged>());
    SendWindowEvent(event);
}

auto PlatformWindowMac::CallbackOnBecomeKey() -> void
{
    NotifyContextBecomeKey();
    auto event = Event<>(Event<PlatformWindowEvent::FocusedChanged>());
    SendWindowEvent(event);
}

auto PlatformWindowMac::CallbackOnResignKey() -> void
{
    NotifyContextResignKey();
    auto event = Event<>(Event<PlatformWindowEvent::FocusedChanged>());
    SendWindowEvent(event);
    DestroyPopupChainOnResignKey();
}

auto PlatformWindowMac::CallbackOnShouldClose() -> BOOL
{
    auto event = Event<>(Event<PlatformWindowEvent::CloseRequested>());
    auto shouldClose = true;
    if (SendWindowEvent(event))
    {
        if (event.Is<PlatformWindowEvent::CloseRequested>())
        {
            if (event.As<PlatformWindowEvent::CloseRequested>()->IsCancelled())
            {
                shouldClose = false;
            }
        }
    }
    return shouldClose;
}

auto PlatformWindowMac::CallbackOnWillClose() -> BOOL
{
    if (!_closed)
    {
        _closed = true;

        CloseOwnedWindowsRecursive();

        @autoreleasepool
        {
            if (_windowDelegate.window.isKeyWindow)
            {
                if (auto owner = GetOwner())
                {
                    if (!owner->IsClosed())
                    {
                        owner->SetActive();
                    }
                }
            }
            [_windowDelegate destroyWindow];
        }

        // TODO
        //if (const auto owner = GetOwner())
        //{
        //    owner->RemoveOwnedWindow(GetSelf());
        //}

        auto event = Event<>(Event<PlatformWindowEvent::Closed>());
        SendWindowEvent(event);
    }
    return YES;
}

auto PlatformWindowMac::CallbackOnFrameUpdate(CADisplayLink* displayLink) -> void
{
    @autoreleasepool
    {
        Frame(displayLink.targetTimestamp);
    }
}

auto PlatformWindowMac::Render() -> void
{
    if (_rootViewLayer)
    {
        _rootViewLayer->Render();
    }
}

auto PlatformWindowMac::Frame(NSTimeInterval targetTimestamp) -> void
{
    _currentFrameTime = NSTimeIntervalToMonotonicTime(targetTimestamp);
    auto tickEvent = Event<PlatformFrameEvent::Tick>();
    tickEvent->SetTargetTimestamp(_currentFrameTime);
    auto event = Event<>(std::move(tickEvent));
    SendFrameEvent(event);
    Render();
}

auto PlatformWindowMac::NotifyContextBecomeKey() -> void
{
    if (_context)
    {
        _context->SetWindowActive(GetSelf(), true);
    }
}

auto PlatformWindowMac::NotifyContextResignKey() -> void
{
    if (_context)
    {
        _context->SetWindowActive(GetSelf(), false);
    }
}

auto PlatformWindowMac::CanMakeVisible() -> Bool
{
    if (_windowDelegate.window)
    {
        if (auto const owner = GetOwner())
        {
            return owner->IsVisible();
        }
        return true;
    }
    return false;
}

auto PlatformWindowMac::DestroyPopupChainOnResignKey() -> void
{
    if (_options.behavior == WindowBehavior::Popup)
    {
        auto destroy = True;
        auto ownerKeyWindow = Pointer<PlatformWindowMac>(nullptr);
        if (auto const nativeKeyWindow = NSApplication.sharedApplication.keyWindow)
        {
            if ([nativeKeyWindow.delegate isKindOfClass:[PlatformWindowDelegate class]])
            {
                auto const nativeKeyWindowDelegate = (PlatformWindowDelegate*)nativeKeyWindow.delegate;
                if (auto const keyWindow = (PlatformWindowMac*)nativeKeyWindowDelegate.data)
                {
                    if (keyWindow->IsOwnerOf(*this))
                    {
                        if (keyWindow->_options.behavior != WindowBehavior::Popup || !_options.allowActiveOwnerPopup)
                        {
                            ownerKeyWindow = keyWindow;
                        }
                        else
                        {
                            destroy = false;
                        }
                    }
                    else if (IsOwnerOf(*keyWindow))
                    {
                        destroy = false;
                    }
                }
            }
        }

        if (destroy)
        {
            Close();

            auto owner = GetOwner();
            while (owner)
            {
                if (owner->_options.behavior != WindowBehavior::Popup)
                {
                    break;
                }
                if (owner.GetPointer() == ownerKeyWindow)
                {
                    break;
                }
                owner->Close();
                owner = owner->GetOwner();
            }
        }
    }
}

auto PlatformWindowMac::CloseOwnedWindowsRecursive() -> void
{
    for (auto const& weakWindow : _ownedWindows)
    {
        if (auto const window = weakWindow.Lock())
        {
            window->CloseOwnedWindowsRecursive();
        }
    }
    Close();
}

auto PlatformWindowMac::NativeToVpRect(NSRect const& rect) -> Rect<Vp>
{
    auto const mainScreen = [NSScreen mainScreen];
    auto const mainScreenFrame = mainScreen.frame;
    auto const origin = rect.origin;
    auto const size = rect.size;
    return Rect<Vp>::Make(Point<Vp>(origin.x, mainScreenFrame.size.height - (origin.y + size.height)), Size<Vp>(size.width, size.height));
}

auto PlatformWindowMac::VpToNativeRect(Rect<Vp> const& rect) -> NSRect
{
    auto const mainScreen = [NSScreen mainScreen];
    auto const mainScreenFrame = mainScreen.frame;
    auto const position = rect.GetPosition();
    auto const size = rect.GetSize();
    auto const x = static_cast<CGFloat>(position.x);
    auto const y = static_cast<CGFloat>(position.y);
    auto const w = static_cast<CGFloat>(size.width);
    auto const h = static_cast<CGFloat>(size.height);
    return NSMakeRect(x, mainScreenFrame.size.height - (y + h), w, h);
}
}
