/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

// Disable symbol overrides so that we can use system headers.
#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include "backends/platform/ios7/ios7_touch_controller.h"
#include "backends/platform/ios7/ios7_video.h"

#if TARGET_OS_IOS && defined(__IPHONE_14_0)
@interface TouchController () <UIPointerInteractionDelegate>
@end
#endif

@implementation TouchController {
	UITouch *_touch;
}

@dynamic view;
@dynamic isConnected;

- (id)initWithView:(iPhoneView *)view {
	self = [super initWithView:view];

	_touch = nil;
	// Touches should always be present in iOS view
	[self setIsConnected:YES];

#if TARGET_OS_IOS && defined(__IPHONE_14_0)
	if (@available(iOS 14.0, *)) {
		UIHoverGestureRecognizer *hoverGesture = [[UIHoverGestureRecognizer alloc] initWithTarget:self action:@selector(hover:)];
		[hoverGesture setAllowedTouchTypes:@[ @(UITouchTypeIndirectPointer) ]];
		[hoverGesture setCancelsTouchesInView:NO];
		[view addGestureRecognizer:hoverGesture];
		[hoverGesture release];

		UIPointerInteraction *pointerInteraction = [[UIPointerInteraction alloc] initWithDelegate:self];
		[view addInteraction:pointerInteraction];
		[pointerInteraction release];
	}
#endif

	return self;
}

#if TARGET_OS_IOS && defined(__IPHONE_14_0)
- (UIPointerStyle *)pointerInteraction:(UIPointerInteraction *)interaction styleForRegion:(UIPointerRegion *)region API_AVAILABLE(ios(14.0)) {
	return [UIPointerStyle hiddenPointerStyle];
}

- (void)hover:(UIHoverGestureRecognizer *)recognizer API_AVAILABLE(ios(14.0)) {
	if ([self isPointerLocked])
		return;

	if (recognizer.state == UIGestureRecognizerStateBegan || recognizer.state == UIGestureRecognizerStateChanged) {
		CGPoint p = [recognizer locationInView:[self view]];
		p.x *= [[self view] contentScaleFactor];
		p.y *= [[self view] contentScaleFactor];

		InputEvent type = recognizer.state == UIGestureRecognizerStateBegan ? kInputMouseEntered : kInputMouseMoved;
		[[self view] addEvent:InternalEvent(type, (int)p.x, (int)p.y)];
	}
}

- (BOOL)isPointerLocked API_AVAILABLE(ios(14.0)) {
	return [[[[[self view] window] windowScene] pointerLockState] isLocked];
}
#endif

- (BOOL)handlePointerTouch:(UITouch *)touch {
#if TARGET_OS_IOS && defined(__IPHONE_14_0)
	if (@available(iOS 14.0, *)) {
		if (touch.type == UITouchTypeIndirectPointer) {
			if ([self isPointerLocked])
				return YES;

			// Hover gestures stop while a mouse button is held.
			CGPoint p = [self getLocationInView:touch];
			[[self view] addEvent:InternalEvent(kInputMouseMoved, (int)p.x, (int)p.y)];
			return YES;
		}
	}
#endif
	return NO;
}

- (BOOL)shouldHandleTouch:(UITouch *)touch {
	// In iOS touchpads will trigger UITouchTypeIndirect events
	// However, they will also send mose events. Make sure to
	// block the UITouchTypeIndirect but not in Apple TV OS where
	// they are required as the Apple TV remote sends touh events
	// but no mouse events.
#if TARGET_OS_IOS
	return touch != nil && (touch.type == UITouchTypeDirect || touch.type == UITouchTypePencil);
#else
	return YES;
#endif
}

- (void)touchesBegan:(NSSet *)touches withEvent:(UIEvent *)event {
	_touch = [touches anyObject];

	if ([self handlePointerTouch:_touch])
		return;

	if ([self shouldHandleTouch:_touch]) {
		CGPoint p = [self getLocationInView:_touch];
		[[self view] addEvent:InternalEvent(kInputTouchBegan, p.x, p.y)];
	}
}

- (void)touchesMoved:(NSSet *)touches withEvent:(UIEvent *)event {
	UITouch *t = [touches anyObject];

	if (t != _touch) {
		// We shouldn't end up here but if we do bail out
		return;
	}
	_touch = t;

	if ([self handlePointerTouch:_touch])
		return;

	if ([self shouldHandleTouch:_touch]) {
		CGPoint p = [self getLocationInView:_touch];
		[[self view] addEvent:InternalEvent(kInputTouchMoved, p.x, p.y)];
	}
}

- (void)touchesEnded:(NSSet *)touches withEvent:(UIEvent *)event {
	_touch = nil;
}

- (void)touchesCancelled:(NSSet *)touches withEvent:(UIEvent *)event {
	_touch = nil;
}

@end
